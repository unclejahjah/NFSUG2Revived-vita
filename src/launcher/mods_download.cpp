// A mod's files from its archives, written next to their final place (the Vita cannot create deep files), and
// the mods' Save builds; failures restore the game folder.

#include "mods_download.h"
#include "mods_edit.h"
#include "../mods/mod.h"
#include "net.h"
#include "unpack.h"
#include <overlay_folder.h>
#include <platform/log.h>
#include <platform/sha256.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#ifdef __vita__
#include <psp2/io/devctl.h>
#include <psp2/kernel/threadmgr.h>
#else
#include <sys/statvfs.h>
#include <thread>
#endif

namespace ug2 { namespace launcher {

namespace
{

using Phase = cfgui::ModFiles::Phase;

const int Attempts = 4;                 // a dropped connection resumes with Range this many times in all
const size_t HashBytes = 512 * 1024;
const uint64_t Megabyte = 1000000;

bool fileSize(const std::string& path, uint64_t* bytes)
{
    struct stat info;
    if (stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode))
        return false;
    *bytes = uint64_t(info.st_size);
    return true;
}

std::string wholeMegabytes(uint64_t bytes)
{
    return std::to_string((bytes + Megabyte - 1) / Megabyte) + " MB";
}

bool matchFrom(const std::string& url, size_t u, const std::string& pattern, size_t p)
{
    if (p == pattern.size())
        return u == url.size();
    const char c = pattern[p];
    if (c != '#' && c != '*')
        return u < url.size() && url[u] == c && matchFrom(url, u + 1, pattern, p + 1);
    size_t end = u;
    while (end < url.size() && (c == '#' ? url[end] >= '0' && url[end] <= '9' : !strchr("/\"'<> \t\r\n?#", url[end])))
        ++end;
    for (; end > u; --end)
        if (matchFrom(url, end, pattern, p + 1))
            return true;
    return false;
}

// The first zip without a problem, or null.
const PlayerZip* usable(const std::vector<std::unique_ptr<PlayerZip>>& zips)
{
    for (const std::unique_ptr<PlayerZip>& zip : zips)
        if (zip->problem().empty())
            return zip.get();
    return nullptr;
}

// Inside the player's mods/downloads, or a folder above it.
bool touchesPlayerFolder(const std::string& relative)
{
    const std::string own = std::string(overlay::ModsFolder) + "/" + overlay::DownloadsFolder + "/", path = relative + "/";
    return strncasecmp(own.c_str(), path.c_str(), std::min(own.size(), path.size())) == 0;
}

bool lowerHex(const std::string& text)
{
    return text.size() == 64 && std::all_of(text.begin(), text.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

}

int folderDepth(const std::string& folder)
{
    const size_t colon = folder.find(':');
    const std::string path = colon == std::string::npos ? folder : folder.substr(colon + 1);
    int depth = 0;
    for (size_t start = 0; start < path.size();)
    {
        size_t end = path.find('/', start);
        if (end == std::string::npos)
            end = path.size();
        depth += end > start;
        start = end + 1;
    }
    return depth;
}

bool linkMatches(const std::string& url, const std::string& pattern)
{
    return matchFrom(url, 0, pattern, 0);
}

std::string pageLink(const std::string& page, const std::string& pattern)
{
    for (size_t at = page.find("href="); at != std::string::npos; at = page.find("href=", at + 5))
    {
        const char quote = at + 5 < page.size() ? page[at + 5] : 0;
        if (quote != '"' && quote != '\'')
            continue;
        const size_t end = page.find(quote, at + 6);
        if (end == std::string::npos)
            break;
        std::string link = page.substr(at + 6, end - at - 6);
        for (size_t amp = link.find("&amp;"); amp != std::string::npos; amp = link.find("&amp;", amp + 1))
            link.erase(amp + 1, 4);
        if (linkMatches(link, pattern))
            return link;
    }
    return std::string();
}

bool freeSpace(const std::string& folder, uint64_t* bytes)
{
#ifdef __vita__
    const size_t colon = folder.find(':');
    if (colon == std::string::npos)
        return false;
    SceIoDevInfo info = {};
    if (sceIoDevctl(folder.substr(0, colon + 1).c_str(), 0x3001, nullptr, 0, &info, sizeof(info)) < 0)
        return false;
    *bytes = uint64_t(info.free_size);
    return true;
#else
    struct statvfs info;
    if (statvfs(folder.c_str(), &info) != 0)
        return false;
    *bytes = uint64_t(info.f_bavail) * info.f_frsize;
    return true;
#endif
}

struct ModDownloads::Job
{
    std::string gameFolder;
    std::string caFile;
    bool plainHttp = false;
    std::string name;
    const modreq::Setting* setting = nullptr;
    mods::Download download;
    int maxDepth = 0;                   // folder levels below the game folder
    std::vector<std::vector<std::unique_ptr<PlayerZip>>> found;     // by archive, shown name first
    std::vector<const PlayerZip*> zips;     // by archive, one of found; null: fetched
    std::atomic<const PlayerZip*> source{ nullptr };    // the zip being read, for progress
    std::function<bool(const std::string&, std::string*)> fault;
    std::vector<PlayerZip> rejected;        // zips that are not the expected file

    std::atomic<bool> abort{ false };
    std::atomic<int> phase{ int(Phase::Download) };
    std::atomic<int> current{ 0 };      // the archive being fetched or unpacked
    std::atomic<uint64_t> downloaded{ 0 };  // over all archives
    std::atomic<uint64_t> unpacked{ 0 };
    std::atomic<int> installed{ 0 };
    std::string error;                  // set before phase becomes Failed
    std::string detail;                 // for the log

    std::vector<std::string> archives;  // one download file of ours per archive
    std::vector<std::string> folders;   // made by the job, outermost first
    std::vector<std::string> parts;
    std::vector<std::string> placed;
    std::vector<std::string> backups;   // files the install replaced, kept as name.old until it ends
    const mods::Mod* builder = nullptr; // Install::ModFolder's mod
    bool applying = false;              // Save's build, no download
    ModDownloads::Values values;
    std::atomic<int> installPermille{ 0 };
    std::mutex stepLock;
    std::string step;                   // the build's text, under stepLock

#ifdef __vita__
    SceUID thread = -1;
    Job* self = this;

    static int entry(SceSize, void* argument)
    {
        (*static_cast<Job* const*>(argument))->run();
        return 0;
    }
#else
    std::thread thread;
#endif

    bool fail(const std::string& message, const std::string& why = std::string())
    {
        if (!abort.load())
        {
            error = message;
            detail = why.empty() ? message : message + " (" + why + ")";
        }
        return false;
    }

    bool reach(const std::string& name)
    {
        std::string why;
        if (fault && !fault(name, &why))
            return fail(why);
        return !abort.load();
    }

    bool fromZips() const
    {
        return std::all_of(zips.begin(), zips.end(), [](const PlayerZip* z) { return z != nullptr; });
    }

    std::string unpackRoot() const { return gameFolder + "/" + download.unpackTo; }
    std::string target(const mods::FileLocation& file) const
    {
        return (builder ? unpackRoot() : gameFolder) + "/" + file.to;
    }

    bool check()
    {
        if (download.archives.empty() || (builder && !unpack::safeName(download.unpackTo)))
            return fail("The mod's download is not set up correctly.");
        if (builder && touchesPlayerFolder(download.unpackTo))
            return fail("The mod's download is not set up correctly.", download.unpackTo);
        for (size_t i = 0; i < download.archives.size(); ++i)
        {
            const mods::Archive& a = download.archives[i];
            if (a.bytes == 0 || !lowerHex(a.sha256) || !allowed(a.url))
                return fail("The mod's download is not set up correctly.", a.url);
            for (size_t j = 0; j < i; ++j)
                if (download.archives[j].sha256 == a.sha256)
                    return fail("The mod's download is not set up correctly.", "the same archive twice");
            for (const mods::FileLocation& file : a.files)
            {
                if (!unpack::safeName(file.from))
                    return fail("Unsafe archive path: " + file.from);
                if (!unpack::safeName(file.to))
                    return fail("Unsafe install path: " + file.to);
                if (touchesPlayerFolder(builder ? download.unpackTo + "/" + file.to : file.to))
                    return fail("Unsafe install path: " + file.to);
                if (folderDepth(builder ? download.unpackTo + "/" + file.to : file.to) - 1 > maxDepth)
                    return fail("Install path too deep for the Vita: " + file.to);
            }
        }
        return true;
    }

    bool hashMatches(const std::string& path, const std::string& wanted, bool* readError)
    {
        *readError = true;
        FILE* in = fopen(path.c_str(), "rb");
        char* block = static_cast<char*>(malloc(HashBytes));
        if (!in || !block)
        {
            if (in)
                fclose(in);
            free(block);
            return false;
        }
        pf::Sha256 hash;
        size_t n;
        while (!abort.load() && (n = fread(block, 1, HashBytes, in)) > 0)
            hash.update(reinterpret_cast<const uint8_t*>(block), n);
        *readError = ferror(in) != 0;
        fclose(in);
        free(block);
        return !abort.load() && !*readError && hash.hex() == wanted;
    }

    bool allowed(const std::string& url) const
    {
        return url.compare(0, 8, "https://") == 0 || (plainHttp && url.compare(0, 7, "http://") == 0);
    }

    bool resolve(const mods::Archive& a, std::string* url)
    {
        *url = a.url;
        if (a.link.empty())
            return true;
        std::string page, why;
        const net::Result result = net::fetch(a.url, MaxPageBytes, &abort, &page, &why);
        if (result == net::Result::Cancelled || abort.load())
            return false;
        if (result != net::Result::Ok)
            return fail("The download page could not be loaded.", a.fileName() + ": " + why);
        *url = pageLink(page, a.link);
        if (url->empty() || !allowed(*url))
            return fail(NoPageLink, a.fileName() + ": no href matches " + a.link);
        pf::logInfo("mods: %s links to %s", a.url.c_str(), url->c_str());
        return true;
    }

    bool fetchOne(size_t index, uint64_t before, bool* netStarted)
    {
        const mods::Archive& a = download.archives[index];
        const std::string file = a.fileName();
        const std::string& path = archives[index];
        source = nullptr;
        current = int(index);
        uint64_t have = 0;
        if (fileSize(path, &have) && have > a.bytes)
        {
            remove(path.c_str());
            have = 0;
        }
        downloaded = before + have;
        if (have < a.bytes)
        {
            std::string why;
            if (!*netStarted)
            {
                if (!net::start(caFile.empty() ? nullptr : caFile.c_str(), plainHttp, &why))
                    return fail("No network connection.", why);
                *netStarted = true;
            }
            std::string url;
            if (!resolve(a, &url))
                return false;
            net::Result result = net::Result::Failed;
            for (int attempt = 0; attempt < Attempts && !abort.load(); ++attempt)
            {
                const uint64_t start = have;
                result = net::download(url, path, &have, a.bytes, &abort, before, &downloaded, &why);
                if (result != net::Result::Failed || have <= start)
                    break;
            }
            if (result == net::Result::Cancelled || abort.load())
                return false;
            if (result != net::Result::Ok)
                return fail("The download failed.", file + ": " + why);
        }
        if (have != a.bytes)
            return fail("The download has the wrong size.", file + ": " + std::to_string(have) + " bytes");
        bool readError = false;
        if (!hashMatches(path, a.sha256, &readError))
        {
            if (abort.load())
                return false;
            if (readError)
                return fail("Cannot read the download.", file);
            return fail("The download is damaged (SHA-256 mismatch).", file);
        }
        return true;
    }

    bool checkZips()
    {
        for (size_t i = 0; i < zips.size(); ++i)
        {
            if (!zips[i])
                continue;
            const PlayerZip* good = nullptr;
            current = int(i);
            const uint64_t before = downloaded.load();
            bool changed = false;
            for (const std::unique_ptr<PlayerZip>& zip : found[i])
            {
                if (good || !zip->problem().empty())
                    continue;
                downloaded = before;
                source = zip.get();
                if (!reach("check " + zip->name()))
                    return false;
                std::string problem;
                if (zip->verify(abort, &downloaded, &problem))
                {
                    good = zip.get();
                    continue;
                }
                if (abort.load())
                    return false;
                changed = changed || problem == PlayerZip::Changed;
                zip->reject(problem);
                if (problem != PlayerZip::Changed)
                    rejected.push_back(*zip);
                pf::logInfo("mods: %s %s", shownZip(*zip).c_str(), problem.c_str());
            }
            if (!good)
                return fail(shownZip(*found[i][0]) + " " + found[i][0]->problem() +
                            (changed ? "" : " Switch the mod on again to download it."));
            zips[i] = good;
        }
        return reach("checked");
    }

    static std::string shownZip(const PlayerZip& zip)
    {
        return zip.name() + " in " + overlay::ModsFolder + "/" + overlay::DownloadsFolder;
    }

    bool fetch()
    {
        for (const mods::Archive& a : download.archives)
        {
            archives.push_back(builder ? unpackRoot() + "-" + a.sha256.substr(0, 16)
                                       : gameFolder + "/mod-" + a.sha256.substr(0, 16));
            archives.back() += ".download";
            if (builder && !zips[archives.size() - 1])
                makeFolders(archives.back());
        }
        if (fromZips())
            return true;
        phase = int(Phase::Download);
        bool netStarted = false;
        bool ok = true;
        uint64_t before = downloaded.load();
        for (size_t i = 0; ok && i < download.archives.size(); ++i)
        {
            if (zips[i])
                continue;
            ok = fetchOne(i, before, &netStarted);
            before += download.archives[i].bytes;
        }
        if (netStarted)
            net::stop();
        return ok;
    }

    void makeFolders(const std::string& path)
    {
        for (size_t at = path.find('/', gameFolder.size() + 1); at != std::string::npos; at = path.find('/', at + 1))
        {
            const std::string folder = path.substr(0, at);
            if (mkdir(folder.c_str(), 0777) == 0)
                folders.push_back(folder);
        }
    }

    bool unpackFiles()
    {
        phase = int(Phase::Unpack);
        for (size_t i = 0; i < download.archives.size(); ++i)
        {
            source = zips[i];
            current = int(i);
            std::vector<unpack::Entry> entries;
            for (const mods::FileLocation& file : download.archives[i].files)
            {
                makeFolders(target(file));
                parts.push_back(target(file) + (builder ? "" : ".part"));
                entries.push_back(unpack::Entry{ file.from, parts.back(), file.bytes,
                                                 zips[i] ? file.sha256 : std::string() });
            }
            std::string why;
            if (!reach("unpack " + download.archives[i].fileName()))
                return false;
            if (zips[i] && !zips[i]->extract(entries, abort, &unpacked, &why))
                return fail(shownZip(*zips[i]) + " " + (zips[i]->changed() ? PlayerZip::Changed : "failed to unpack: " + why));
            if (!zips[i] && !unpack::extract(archives[i], entries, abort, &unpacked, &why))
                return fail(why, download.archives[i].fileName());
            if (abort.load())
                return false;
        }
        return reach("unpacked");
    }

    bool install()
    {
        phase = int(Phase::Install);
        if (!reach("install"))
            return false;
        for (const mods::Archive& a : download.archives)
            for (const mods::FileLocation& file : a.files)
            {
                if (abort.load())
                    return false;
                const std::string path = target(file);
                uint64_t bytes = 0;
                if (fileSize(path, &bytes))
                {
                    const std::string old = path + ".old";
                    remove(old.c_str());
                    if (rename(path.c_str(), old.c_str()) != 0)
                        return fail("Cannot replace " + file.to);
                    backups.push_back(path);
                }
                if (rename((path + ".part").c_str(), path.c_str()) != 0)
                    return fail("Cannot install " + file.to);
                placed.push_back(path);
                if (!fileSize(path, &bytes) || bytes != file.bytes)
                    return fail("Wrong size after installing " + file.to);
                ++installed;
                if (!reach("installed " + file.to))
                    return false;
            }
        if (setting && !setting->requirementsMet(gameFolder))
            return fail("The installed files do not meet the mod's requirements.");
        return !abort.load();
    }

    void report(float f, const std::string& text)
    {
        installPermille = int(std::min(1.0f, std::max(0.0f, f)) * 1000.0f);
        std::lock_guard<std::mutex> guard(stepLock);
        step = text;
    }

    bool keep()
    {
        phase = int(Phase::Install);
        if (!reach("install"))
            return false;
        report(1.0f, "Download complete");
        if (fromZips())
            report(1.0f, "Files ready");
        return reach("installed");
    }

    void runApply()
    {
        phase = int(Phase::Install);
        std::string why;
        const ModDownloads::Report progress = [this](float f, const std::string& text) { report(f, text); };
        if (builder->build(gameFolder, values, progress, abort, &why))
            phase = int(Phase::Done);
        else if (abort.load())
            phase = int(Phase::Cancelled);
        else
        {
            fail(why.empty() ? "The mod could not be installed." : why);
            phase = int(Phase::Failed);
        }
    }

    void removeArchives()
    {
        for (const std::string& path : archives)
            remove(path.c_str());
    }

    void undo()
    {
        for (const std::string& part : parts)
            remove(part.c_str());
        for (auto it = placed.rbegin(); it != placed.rend(); ++it)
            remove(it->c_str());
        for (const std::string& path : backups)
            rename((path + ".old").c_str(), path.c_str());
        removeArchives();
        for (auto it = folders.rbegin(); it != folders.rend(); ++it)
            rmdir(it->c_str());
    }

    void run()
    {
        if (applying)
            return runApply();
        const bool valid = check();
        const bool ok = valid && checkZips() && fetch() && unpackFiles() && (builder ? keep() : install());
        if (ok)
        {
            for (const std::string& path : backups)
                remove((path + ".old").c_str());
            removeArchives();
            phase = int(Phase::Done);
            return;
        }
        if (builder && valid)
            overlay::removeTree(unpackRoot());
        undo();
        if (abort.load())
            phase = int(Phase::Cancelled);
        else
        {
            if (error.empty())
                fail("The files could not be installed.");
            phase = int(Phase::Failed);
        }
    }
};

ModDownloads::ModDownloads(const Options& options)
    :   m_options(options)
{
}

ModDownloads::~ModDownloads()
{
    if (m_job)
    {
        cancel();
        finish();
    }
}

// The feature's mod, or its stand-in.
const mods::Mod& ModDownloads::builder(int id) const
{
    const mods::SourceId source = mods::get(mods::Id(id)).source;
    const mods::Mod* standIn = m_options.builder ? m_options.builder(source) : nullptr;
    return standIn ? *standIn : mods::source(source);
}

bool ModDownloads::requirementsMet(int id)
{
    return builder(id).met(mods::get(mods::Id(id)), m_options.gameFolder, m_values);
}

std::string ModDownloads::savedValue(int id)
{
    for (const cfgui::ModView& view : mods::views(m_options.gameFolder))
        if (view.id == id)
            return view.kind == cfgui::ModKind::Bool ? (view.enabled ? "1" : "0") : view.value;
    return std::string();
}

ModDownloads::Zips ModDownloads::findZips(int id) const
{
    const mods::Download& download = mods::source(mods::get(mods::Id(id)).source).download;
    Zips zips;
    for (size_t i = 0; i < download.archives.size(); ++i)
    {
        zips.push_back(PlayerZip::find(m_options.gameFolder, download, i));
        for (const std::unique_ptr<PlayerZip>& zip : zips.back())
            for (const PlayerZip& old : m_rejected)
                if (zip->same(old))
                    zip->reject(old.problem());
    }
    return zips;
}

cfgui::ModFiles::Offer ModDownloads::offer(int id)
{
    Offer offer;
    const mods::Download& download = mods::source(mods::get(mods::Id(id)).source).download;
    m_zips = findZips(id);
    m_offered = id;
    offer.folder = PlayerZip::shownFolder(m_options.gameFolder);
    offer.space = download.spaceNeeded();
    std::string found, missing;
    bool accepted = true;
    for (size_t i = 0; i < m_zips.size(); ++i)
    {
        const PlayerZip* zip = usable(m_zips[i]);
        std::string& names = zip ? found : missing;
        names += (names.empty() ? "" : " and ") + (zip ? zip->name() : download.archives[i].fileName());
        accepted = accepted && PlayerZip::accepts(download.archives[i]);
        offer.space -= zip ? download.archives[i].bytes : 0;
        if (!zip && !m_zips[i].empty() && offer.problem.empty())
            offer.problem = m_zips[i][0]->name() + " in " + offer.folder + " " + m_zips[i][0]->problem();
    }
    offer.fromZip = missing.empty() && !found.empty();
    offer.zip = !accepted ? std::string() : offer.fromZip ? found : missing;
    return offer;
}

bool ModDownloads::start(int id, std::string* error)
{
    const mods::Feature& feature = mods::get(mods::Id(id));
    const mods::Mod& source = mods::source(feature.source);
    if (m_job || !source.downloadable())
    {
        *error = "The files for this mod cannot be downloaded.";
        return false;
    }
    const mods::Mod* build = source.install == mods::Install::ModFolder ? &builder(id) : nullptr;
    if (m_options.lock)
        m_options.lock->take();
    if (build && !build->ready(m_options.gameFolder, m_values, error))
    {
        pf::logError("mods: %s: %s", source.mod, error->c_str());
        if (m_options.lock)
            m_options.lock->release();
        return false;
    }
    Zips zips = m_offered == id ? std::move(m_zips) : findZips(id);
    m_offered = -1;
    uint64_t needed = source.download.spaceNeeded();
    for (size_t i = 0; i < zips.size(); ++i)
        needed -= usable(zips[i]) ? source.download.archives[i].bytes : 0;
    uint64_t free = 0;
    if (m_options.freeSpace && m_options.freeSpace(m_options.gameFolder, &free) && free < needed)
    {
        *error = "Not enough free space: " + wholeMegabytes(needed) + " needed, " + std::to_string(free / Megabyte) +
                 " MB free.";
        pf::logError("mods: %s: %s", source.mod, error->c_str());
        if (m_options.lock)
            m_options.lock->release();
        return false;
    }
    m_job = new Job;
    m_job->gameFolder = m_options.gameFolder;
    m_job->caFile = m_options.caFile;
    m_job->plainHttp = m_options.plainHttp;
    m_job->name = source.mod;
    m_job->setting = &mods::def(feature);
    m_job->download = source.download;
    m_job->builder = build;
    m_job->values = m_values;
    m_job->maxDepth = m_options.maxFolderDepth - folderDepth(m_options.gameFolder);
    m_job->found = std::move(zips);
    for (const auto& candidates : m_job->found)
        m_job->zips.push_back(usable(candidates));
    m_job->fault = m_options.fault;
    for (size_t i = 0; i < m_job->zips.size(); ++i)
    {
        const mods::Archive& a = source.download.archives[i];
        if (m_job->zips[i] && !m_job->source.load())
            m_job->source = m_job->zips[i];
        if (m_job->zips[i])
            m_job->phase = int(Phase::Check);
        pf::logInfo("mods: %s the files for %s from %s%s (%llu bytes)", m_job->zips[i] ? "unpacking" : "fetching", source.mod,
                    m_job->zips[i] ? "the player's " : "",
                    m_job->zips[i] ? m_job->zips[i]->name().c_str() : a.url.c_str(), (unsigned long long)a.bytes);
    }
    return launch(m_job, error);
}

int ModDownloads::saveJob()
{
    for (int id = 0; id < mods::Count; ++id)
    {
        const mods::Mod& mod = builder(id);
        if (mod.install == mods::Install::ModFolder && mod.changed(m_options.gameFolder, m_values))
            return id;
    }
    return -1;
}

bool ModDownloads::startSave(int id, std::string* error)
{
    const mods::Feature& feature = mods::get(mods::Id(id));
    const mods::Mod& source = mods::source(feature.source);
    const mods::Mod& build = builder(id);
    if (m_job || build.install != mods::Install::ModFolder)
    {
        *error = "This mod cannot be installed by this build.";
        return false;
    }
    if (m_options.lock)
        m_options.lock->take();
    const uint64_t needed = build.buildBytes(m_options.gameFolder, m_values);
    uint64_t free = 0;
    if (needed && m_options.freeSpace && m_options.freeSpace(m_options.gameFolder, &free) && free < needed)
    {
        *error = "Not enough free space: " + wholeMegabytes(needed) + " needed, " + std::to_string(free / Megabyte) +
                 " MB free.";
        pf::logError("mods: %s: %s", source.mod, error->c_str());
        if (m_options.lock)
            m_options.lock->release();
        return false;
    }
    m_job = new Job;
    m_job->gameFolder = m_options.gameFolder;
    m_job->name = source.mod;
    m_job->setting = &mods::def(feature);
    m_job->download = source.download;
    m_job->builder = &build;
    m_job->applying = true;
    m_job->values = m_values;
    pf::logInfo("mods: installing %s", source.mod);
    return launch(m_job, error);
}

bool ModDownloads::launch(Job* job, std::string* error)
{
    m_shown = 0.0f;
#ifdef __vita__
    job->thread = sceKernelCreateThread("mods_download", Job::entry, 0x10000100, 512 * 1024, 0, 0, nullptr);
    if (job->thread < 0 || sceKernelStartThread(job->thread, sizeof(Job*), &job->self) < 0)
    {
        pf::logError("mods: the download thread did not start (0x%08x)", unsigned(job->thread));
        if (job->thread >= 0)
            sceKernelDeleteThread(job->thread);
        delete job;
        m_job = nullptr;
        if (m_options.lock)
            m_options.lock->release();
        *error = "The download could not be started.";
        return false;
    }
#else
    (void)error;
    job->thread = std::thread([job] { job->run(); });
#endif
    return true;
}

cfgui::ModFiles::Progress ModDownloads::progress()
{
    Progress p;
    if (!m_job)
        return p;
    const Job& job = *m_job;
    p.phase = Phase(job.phase.load());
    p.total = job.download.archiveBytes();
    p.downloaded = std::min(job.downloaded.load(), p.total);
    const size_t current = size_t(job.current.load());
    if (current < job.download.archives.size())
    {
        const PlayerZip* zip = job.source.load();
        p.file = zip ? zip->name() : job.download.archives[current].fileName();
    }
    const uint64_t unpackBytes = job.download.installedBytes();
    const size_t files = job.download.fileCount();
    const float unpackShare = job.builder ? 0.2f : 0.4f;
    float fraction = 0.0f;
    switch (p.phase)
    {
    case Phase::Check:
    case Phase::Download:
        fraction = p.total ? 0.5f * float(double(p.downloaded) / double(p.total)) : 0.0f;
        break;
    case Phase::Unpack:
        fraction = 0.5f + (unpackBytes ? unpackShare * float(double(std::min(job.unpacked.load(), unpackBytes)) /
                                                             double(unpackBytes)) : 0.0f);
        break;
    case Phase::Install:
        if (job.builder)
        {
            fraction = (job.applying ? 0.0f : 0.7f) + (job.applying ? 1.0f : 0.3f) *
                       float(job.installPermille.load()) / 1000.0f;
            std::lock_guard<std::mutex> guard(m_job->stepLock);
            p.step = job.step;
        }
        else
            fraction = 0.9f + (files ? 0.1f * float(job.installed.load()) / float(files) : 0.0f);
        break;
    case Phase::Done:
        fraction = 1.0f;
        if (job.builder)
        {
            std::lock_guard<std::mutex> guard(m_job->stepLock);
            p.step = job.step;
        }
        break;
    case Phase::Failed:
        p.error = job.error;
        fraction = m_shown;
        break;
    case Phase::Cancelled:
        fraction = m_shown;
        break;
    }
    m_shown = std::max(m_shown, std::min(1.0f, fraction));
    p.fraction = m_shown;
    return p;
}

void ModDownloads::cancel()
{
    if (m_job)
        m_job->abort = true;
}

void ModDownloads::finish()
{
    if (!m_job)
        return;
#ifdef __vita__
    sceKernelWaitThreadEnd(m_job->thread, nullptr, nullptr);
    sceKernelDeleteThread(m_job->thread);
#else
    m_job->thread.join();
#endif
    const Phase phase = Phase(m_job->phase.load());
    const char* what = m_job->applying ? "installing" : m_job->fromZips() ? "unpacking the files for" : "fetching the files for";
    if (phase == Phase::Done && m_job->applying)
        pf::logInfo("mods: %s is installed as chosen", m_job->name.c_str());
    else if (phase == Phase::Done)
        pf::logInfo("mods: the files for %s are installed", m_job->name.c_str());
    else if (phase == Phase::Cancelled)
        pf::logInfo("mods: %s %s was cancelled", what, m_job->name.c_str());
    else
        pf::logError("mods: %s %s failed: %s", what, m_job->name.c_str(), m_job->detail.c_str());
    m_rejected.insert(m_rejected.end(), m_job->rejected.begin(), m_job->rejected.end());
    delete m_job;
    m_job = nullptr;
    if (m_options.lock)
        m_options.lock->release();
}

}}
