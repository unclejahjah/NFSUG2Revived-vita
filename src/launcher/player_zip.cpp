// The player's own zips: lookup by name and size, the hash check and unpacking, all read-only.

#include "player_zip.h"
#include <overlay_folder.h>
#include <platform/sha256.h>
#include <cstdio>
#include <cstdlib>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

namespace ug2 { namespace launcher {

namespace
{

const size_t HashBytes = 512 * 1024;
const uint64_t LinkZipBytes = 64 * 1024;    // larger zips are not searched for links
const uint64_t Megabyte = 1000000;

bool fileOf(const std::string& path, uint64_t* bytes, int64_t* modified, int64_t* created)
{
    struct stat info;
    if (stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode))
        return false;
    *bytes = uint64_t(info.st_size);
    *modified = int64_t(info.st_mtime);
    *created = int64_t(info.st_ctime);
    return true;
}

}

const char* const PlayerZip::Changed = "was removed or changed while it was in use.";
const char* const PlayerZip::Unreadable = "could not be read.";

bool PlayerZip::accepts(const mods::Archive& archive)
{
    for (const mods::FileLocation& file : archive.files)
        if (file.sha256.size() != 64)
            return false;
    const std::string name = archive.fileName();
    return name.size() > 4 && strcasecmp(name.c_str() + name.size() - 4, ".zip") == 0;
}

std::string PlayerZip::shownFolder(const std::string& gameFolder)
{
    return gameFolder + "/" + overlay::ModsFolder + "/" + overlay::DownloadsFolder + "/";
}

std::unique_ptr<PlayerZip> PlayerZip::named(const std::string& folder, const std::string& wanted)
{
    std::unique_ptr<PlayerZip> zip;
    DIR* dir = opendir(folder.substr(0, folder.size() - 1).c_str());
    if (!dir)
        return nullptr;
    while (dirent* entry = readdir(dir))
    {
        const std::string name = entry->d_name;
        uint64_t bytes = 0;
        int64_t modified = 0, created = 0;
        if (strcasecmp(name.c_str(), wanted.c_str()) != 0 || (zip && name != wanted && zip->m_name < name) ||
            (zip && zip->m_name == wanted) || !fileOf(folder + name, &bytes, &modified, &created))
            continue;
        zip.reset(new PlayerZip);
        zip->m_path = folder + name;
        zip->m_name = name;
        zip->m_bytes = bytes;
        zip->m_modified = modified;
        zip->m_created = created;
    }
    closedir(dir);
    return zip;
}

std::vector<std::unique_ptr<PlayerZip>> PlayerZip::find(const std::string& gameFolder, const mods::Download& download,
                                                        size_t archive)
{
    const mods::Archive& a = download.archives[archive];
    std::vector<std::unique_ptr<PlayerZip>> zips;
    if (!accepts(a))
        return zips;
    for (const std::string& wanted : { a.fileName(), a.otherName })
    {
        std::unique_ptr<PlayerZip> zip = wanted.empty() ? nullptr : named(shownFolder(gameFolder), wanted);
        if (!zip)
            continue;
        zip->m_sha256 = a.sha256;
        zip->m_mismatch = "is not " + (download.version.empty() ? "the expected file" : "version " + download.version) +
                          " (SHA-256 mismatch).";
        if (zip->m_bytes != a.bytes && zip->m_bytes <= LinkZipBytes && unpack::onlyLinks(zip->m_path))
            zip->m_problem = "holds only a link. Get the full zip (" + std::to_string((a.bytes + Megabyte / 2) / Megabyte) +
                             " MB) from " +
                             (download.from.empty() ? "the internet" : download.from.substr(0, download.from.find(','))) + ".";
        else if (zip->m_bytes != a.bytes)
            zip->m_problem = "is " + std::to_string(zip->m_bytes) + " bytes and must be " + std::to_string(a.bytes) + ".";
        zips.push_back(std::move(zip));
    }
    return zips;
}

bool PlayerZip::same(const PlayerZip& other) const
{
    return m_path == other.m_path && m_bytes == other.m_bytes && m_modified == other.m_modified &&
           m_created == other.m_created;
}

bool PlayerZip::changed() const
{
    uint64_t bytes = 0;
    int64_t modified = 0, created = 0;
    return !fileOf(m_path, &bytes, &modified, &created) || bytes != m_bytes || modified != m_modified ||
           created != m_created;
}

bool PlayerZip::verify(const std::atomic<bool>& abort, std::atomic<uint64_t>* done, std::string* problem) const
{
    if (changed())
    {
        *problem = Changed;
        return false;
    }
    FILE* in = fopen(m_path.c_str(), "rb");
    char* block = static_cast<char*>(malloc(HashBytes));
    pf::Sha256 hash;
    size_t n = 0;
    while (in && block && !abort.load() && (n = fread(block, 1, HashBytes, in)) > 0)
    {
        hash.update(reinterpret_cast<const uint8_t*>(block), n);
        *done += n;
    }
    const bool read = in && block && !ferror(in);
    if (in)
        fclose(in);
    free(block);
    if (abort.load())
        return false;
    if (changed())
        *problem = Changed;
    else if (!read)
        *problem = Unreadable;
    else if (hash.hex() != m_sha256)
        *problem = m_mismatch;
    else
        return true;
    return false;
}

bool PlayerZip::extract(const std::vector<unpack::Entry>& entries, const std::atomic<bool>& abort,
                        std::atomic<uint64_t>* done, std::string* error) const
{
    return unpack::extract(m_path, entries, abort, done, error);
}

}}
