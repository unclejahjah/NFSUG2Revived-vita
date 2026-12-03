// Bayview's Best 2.0.1 install: pinned checks, the Endscript run staged in mods/bayview.installing, settings, stamp and
// the overlay swap; any failure leaves the game folder as it was.

#include "bayview_install.h"
#include "bayview.h"
#include "mods_edit.h"
#include "../unlimiter/unlimiter.h"
#include "binary/endscript.h"
#include "binary/lz.h"
#include <overlay.h>
#include <platform/log.h>
#include <platform/sha256.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <map>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>

namespace ug2 { namespace bayview {

namespace
{

const size_t Block = 512 * 1024;
const char* const UnlimiterIni = "scripts/NFSU2UnlimiterSettings.ini";
// Binary 2.8.3 Launch Files: deviation: not loaded or saved (closed BEST encoder; the mod changes nothing in it)
const char* const Skipped = "CARS\\IS300\\TEXTURES.BIN";

struct CarQuestion
{
    const char* description;    // MODCARS/Menu.end's checkbox
    Car car;
};
const char* const GlobalB = "GLOBAL/GlobalB.lzc";
const uint32_t CarTypeInfosChunk = 0x34600, CarTypeInfoBytes = 0x890, StockCarTypes = 46;

const CarQuestion Questions[] = {
    { "Install Lexus GS300?", Gs300 },
    { "Install Honda Civic Si (EG6)?", CivicEg },
    { "Install Infiniti FX45?", Fx45 },
    { "Install Chevrolet Corvette (C5)?", CorvetteC5 },
};

std::string lower(std::string s)
{
    for (char& c : s)
        if (c >= 'A' && c <= 'Z')
            c = char(c + 32);
    return s;
}

bool isFile(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

bool isFolder(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

bool readFile(const std::string& path, bin::Bytes* out, std::string* error)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f)
    {
        *error = "cannot open " + path;
        return false;
    }
    out->clear();
    std::unique_ptr<uint8_t[]> buf(new uint8_t[Block]);
    size_t n;
    while ((n = fread(buf.get(), 1, Block, f)) > 0)
        out->insert(out->end(), buf.get(), buf.get() + n);
    const bool bad = ferror(f) != 0;
    fclose(f);
    if (bad)
        *error = "cannot read " + path;
    return !bad;
}

bool writeFile(const std::string& path, const bin::Bytes& bytes)
{
    FILE* f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    const bool written = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    return fclose(f) == 0 && written;
}

overlay::Cars chosenCars(const Options& options)
{
    overlay::Cars cars;
    for (int c = 0; c < CarCount; ++c)
        if (options.cars[c])
            cars.insert(carKey(Car(c)));
    return cars;
}

// No mod folder but this one is on.
bool otherOff(const std::string& gameFolder, std::string* error)
{
    std::vector<std::string> on;
    overlay::conflict(gameFolder, &on);
    for (const std::string& name : on)
        if (name != Name)
        {
            *error = "Another mod folder is switched on (mods/" + name +
                     "); switch it off before installing Bayview's Best.";
            return false;
        }
    return true;
}

bool makeFolders(const std::string& root, const std::string& relative)
{
    for (size_t at = relative.find('/'); at != std::string::npos; at = relative.find('/', at + 1))
    {
        const std::string folder = root + "/" + relative.substr(0, at);
        if (mkdir(folder.c_str(), 0777) != 0 && errno != EEXIST)
            return false;
    }
    return true;
}

// An unpacked GlobalB's CarTypeInfo array and record count.
const uint8_t* carTypes(const bin::Bytes& file, uint32_t* count)
{
    for (size_t at = 0; at + 16 <= file.size();)
    {
        uint32_t id, size;
        memcpy(&id, &file[at], 4);
        memcpy(&size, &file[at + 4], 4);
        if (size > file.size() - at - 8)
            return nullptr;
        if (id == CarTypeInfosChunk)
        {
            *count = size < 8 ? 0 : (size - 8) / CarTypeInfoBytes;
            return &file[at + 16];
        }
        at += 8 + size;
    }
    return nullptr;
}

// Binary's GlobalB with the stock car types' own records.
bool keepStockCars(BaseFiles& base, bin::Bytes* data, std::string* error)
{
    bin::Bytes packed, stock;
    if (!base.read(GlobalB, &packed, error))
        return false;
    if (!bin::packed(packed.data(), packed.size()))
        stock = packed;
    else if (!bin::unpack(packed.data(), packed.size(), &stock))
    {
        *error = "cannot unpack the stock GlobalB";
        return false;
    }
    uint32_t stockCount = 0, count = 0;
    const uint8_t* from = carTypes(stock, &stockCount);
    uint8_t* to = const_cast<uint8_t*>(carTypes(*data, &count));
    if (!from || !to || stockCount != StockCarTypes || count < StockCarTypes)
    {
        *error = "GlobalB's car types are not the stock 46 and the added cars";
        return false;
    }
    for (uint32_t car = 0; car < StockCarTypes; ++car)
        if (memcmp(from + car * CarTypeInfoBytes, to + car * CarTypeInfoBytes, 0x20) != 0)
        {
            *error = "GlobalB's stock car types are not in the stock order";
            return false;
        }
    // Bayview's Best 2.0.1: deviation (user decision, 30 Nov 2026): the stock car types keep the game's bytes, not Binary's TOP_ENGINE / 3 and TOP_TURBO / 10 rewrite
    memcpy(to, from, StockCarTypes * CarTypeInfoBytes);
    return true;
}

const PinnedFile* pinned(const std::vector<PinnedFile>& table, const std::string& path)
{
    const std::string key = lower(path);
    for (const PinnedFile& f : table)
        if (lower(f.path) == key)
            return &f;
    return nullptr;
}

class Install;

// The Endscript's files: the checked mod files, the base, and the staging folder it writes.
class Stage : public bin::end::Host
{
public:
    Stage(Install& install) : m_install(install) {}
    bool readMod(const std::string& path, bin::Bytes* out, std::string* error) override;
    bool modExists(const std::string& path) override;
    bool readGame(const std::string& path, bin::Bytes* out, std::string* error) override;
    bool gameExists(const std::string& path) override;
    bool writeGame(const std::string& path, const bin::Bytes& data, std::string* error) override;
    bool copyToGame(const std::string& modPath, const std::string& gamePath, std::string* error) override;
    void log(const std::string& line) override { pf::logInfo("bayview: %s", line.c_str()); }

    bool write(const std::string& path, const bin::Bytes& data, std::string* error);
    std::vector<overlay::StampEntry> files;     // in first-write order

private:
    const PinnedFile* modFile(const std::string& path) const;
    std::string place(const std::string& path, std::string* error);
    Install& m_install;
    std::map<std::string, size_t> m_written;    // lower-case path to its files index
};

class Install
{
public:
    Install(const Options& o) : options(o), staging(overlay::stagingFolder(o.gameFolder, Name)), stage(*this)
    {
        base = o.base;
        if (!base)
        {
            own.reset(new GameFolder(o.gameFolder));
            base = own.get();
        }
    }

    bool run(std::string* error);
    bool ready(std::string* error);
    bool step(const std::string& what, std::string* error)
    {
        if (options.abort && options.abort->load())
        {
            *error = "Cancelled.";
            return false;
        }
        return !options.fault || options.fault(what, error);
    }
    void progress(float f, const std::string& text)
    {
        if (options.progress)
            options.progress(f, text);
    }

    const Options& options;
    std::string staging;
    BaseFiles* base = nullptr;
    std::unique_ptr<GameFolder> own;
    Stage stage;

private:
    bool dropDamaged(const std::string& path)
    {
        if (options.removeDamaged)
            remove(path.c_str());
        return false;
    }
    bool checkMod(std::string* error);
    bool checkBase(std::string* error);
    bool script(std::string* error);
    bool settings(std::string* error);
    bool cars(std::string* error);
    void rollback();
    std::string carsFile() const { return overlay::modFolder(options.gameFolder, Name) + overlay::CarsSuffix; }
    bool m_madeMods = false;
    bool m_wroteCars = false, m_hadCars = false;
    bin::Bytes m_carsBefore;
};

const PinnedFile* Stage::modFile(const std::string& path) const
{
    const PinnedFile* f = pinned(modFiles(), path);
    return f && (f->car < 0 || m_install.options.cars[f->car]) ? f : nullptr;
}

bool Stage::readMod(const std::string& path, bin::Bytes* out, std::string* error)
{
    const PinnedFile* f = modFile(path);
    if (!f)
    {
        *error = "the endscript reads " + path + ", which is not a checked file of the mod";
        return false;
    }
    return readFile(m_install.options.modRoot + "/" + f->path, out, error);
}

bool Stage::modExists(const std::string& path)
{
    const PinnedFile* f = modFile(path);
    return f && isFile(m_install.options.modRoot + "/" + f->path);
}

bool Stage::readGame(const std::string& path, bin::Bytes* out, std::string* error)
{
    auto it = m_written.find(lower(path));
    if (it != m_written.end())
        return readFile(m_install.staging + "/" + files[it->second].path, out, error);
    if (!pinned(baseFiles(), path))
    {
        *error = "the endscript reads the game file " + path + ", which is not a checked stock file";
        return false;
    }
    return m_install.base->read(path, out, error);
}

bool Stage::gameExists(const std::string& path)
{
    return m_written.count(lower(path)) || m_install.base->exists(path);
}

std::string Stage::place(const std::string& path, std::string* error)
{
    auto it = m_written.find(lower(path));
    const std::string stored = it != m_written.end() ? files[it->second].path
                                                     : storedCase(m_install.staging, m_install.base->stored(path));
    if (!m_install.step("write " + stored, error))
        return std::string();
    if (!makeFolders(m_install.staging, stored))
    {
        *error = "cannot make the folders of " + stored;
        return std::string();
    }
    return stored;
}

bool Stage::write(const std::string& path, const bin::Bytes& data, std::string* error)
{
    const std::string stored = place(path, error);
    if (stored.empty())
        return false;
    const std::string full = m_install.staging + "/" + stored;
    FILE* f = fopen(full.c_str(), "wb");
    bool ok = f && fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = f && fclose(f) == 0 && ok;
    if (!ok)
    {
        *error = "cannot write " + stored;
        return false;
    }
    auto it = m_written.find(lower(path));
    if (it == m_written.end())
    {
        m_written[lower(path)] = files.size();
        files.push_back({ stored, data.size() });
    }
    else
        files[it->second].size = data.size();
    return true;
}

bool Stage::writeGame(const std::string& path, const bin::Bytes& data, std::string* error)
{
    std::string key = lower(path);
    for (char& c : key)
        if (c == '\\')
            c = '/';
    if (key != lower(GlobalB) || !m_install.options.stockCarTypes)
        return write(path, data, error);
    bin::Bytes kept = data;
    return keepStockCars(*m_install.base, &kept, error) && write(path, kept, error);
}

bool Stage::copyToGame(const std::string& modPath, const std::string& gamePath, std::string* error)
{
    const PinnedFile* from = modFile(modPath);
    if (!from)
    {
        *error = "the endscript copies " + modPath + ", which is not a checked file of the mod";
        return false;
    }
    const std::string stored = place(gamePath, error);
    if (stored.empty())
        return false;
    FILE* in = fopen((m_install.options.modRoot + "/" + from->path).c_str(), "rb");
    FILE* out = in ? fopen((m_install.staging + "/" + stored).c_str(), "wb") : nullptr;
    std::unique_ptr<uint8_t[]> buf(new uint8_t[Block]);
    uint64_t total = 0;
    bool ok = in && out;
    size_t n;
    while (ok && (n = fread(buf.get(), 1, Block, in)) > 0)
    {
        ok = fwrite(buf.get(), 1, n, out) == n;
        total += n;
    }
    ok = ok && !ferror(in);
    if (in)
        fclose(in);
    if (out)
        ok = fclose(out) == 0 && ok;
    if (!ok)
    {
        *error = "cannot copy " + std::string(from->path) + " to " + stored;
        return false;
    }
    auto it = m_written.find(lower(gamePath));
    if (it == m_written.end())
    {
        m_written[lower(gamePath)] = files.size();
        files.push_back({ stored, total });
    }
    else
        files[it->second].size = total;
    return true;
}

bool Install::checkMod(std::string* error)
{
    uint64_t total = 0, done = 0;
    for (const PinnedFile& f : modFiles())
        if (f.car < 0 || options.cars[f.car])
            total += f.size;
    std::unique_ptr<uint8_t[]> buf(new uint8_t[Block]);
    for (const PinnedFile& f : modFiles())
    {
        if (f.car >= 0 && !options.cars[f.car])
            continue;
        if (!step(std::string("mod ") + f.path, error))
            return false;
        progress(0.1f + 0.2f * float(double(done) / double(total ? total : 1)), "Checking the mod's files");
        const std::string path = options.modRoot + "/" + f.path;
        struct stat info;
        if (stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode))
        {
            *error = std::string("The mod's file ") + f.path + " is missing.";
            return false;
        }
        if (uint64_t(info.st_size) != f.size)
        {
            *error = std::string("The mod's file ") + f.path + " is not the one of Bayview's Best 2.0.1 (size).";
            return dropDamaged(path);
        }
        FILE* in = fopen(path.c_str(), "rb");
        if (!in)
        {
            *error = std::string("The mod's file ") + f.path + " cannot be read.";
            return false;
        }
        pf::Sha256 hash;
        size_t n;
        while ((n = fread(buf.get(), 1, Block, in)) > 0)
        {
            hash.update(buf.get(), n);
            done += n;
        }
        const bool bad = ferror(in) != 0;
        fclose(in);
        if (bad)
        {
            *error = std::string("The mod's file ") + f.path + " cannot be read.";
            return false;
        }
        if (hash.hex() != f.sha256)
        {
            *error = std::string("The mod's file ") + f.path + " is not the one of Bayview's Best 2.0.1 (SHA-256).";
            return dropDamaged(path);
        }
    }
    return true;
}

bool Install::checkBase(std::string* error)
{
    const std::vector<PinnedFile>& table = baseFiles();
    for (size_t i = 0; i < table.size(); ++i)
    {
        const PinnedFile& f = table[i];
        if (!step(std::string("base ") + f.path, error))
            return false;
        progress(0.1f * float(i) / float(table.size()), "Checking the game's files");
        bin::Bytes data;
        std::string why;
        if (!base->exists(f.path) || !base->read(f.path, &data, &why))
        {
            *error = std::string("The game file ") + f.path + " is missing or unreadable.";
            return false;
        }
        if (data.size() != f.size || pf::sha256Hex(data.data(), data.size()) != f.sha256)
        {
            *error = std::string("The game file ") + f.path +
                     " is not the stock US 1.2 one; Bayview's Best installs only on unmodified files.";
            return false;
        }
    }
    return true;
}

bool Install::script(std::string* error)
{
    bin::Keys own;
    if (!options.keys)
        for (const char* s : listKeys())
            own.hash(s);
    bin::end::Options run;
    run.keys = options.keys ? options.keys : &own;
    run.skip = { Skipped };
    run.combobox = [](const std::string&, const std::vector<std::string>& choices) {
        for (size_t i = 0; i < choices.size(); ++i)
            if (choices[i] == "Install Cars")
                return int(i);
        return -1;
    };
    run.checkbox = [this](const std::string& description) {
        for (const CarQuestion& q : Questions)
            if (description == q.description)
                return options.cars[q.car] ? 1 : 0;
        return -1;
    };
    run.check = [this](const std::string& what, std::string* why) { return step(what, why); };
    run.progress = [this](float f, const std::string& text) {
        const bool file = text.compare(0, 8, "Loading ") == 0 || text.compare(0, 7, "Saving ") == 0;
        progress(0.3f + 0.6f * f, file ? text : std::string("Running the mod's install scripts"));
    };
    std::string why;
    if (!bin::end::run(stage, LaunchFile, run, &why))
    {
        *error = "The install failed: " + why;
        return false;
    }
    return true;
}

bool Install::cars(std::string* error)
{
    if (!step("cars", error))
        return false;
    m_hadCars = isFile(carsFile());
    if (m_hadCars && !readFile(carsFile(), &m_carsBefore, error))
        return false;
    m_wroteCars = overlay::writeCars(overlay::modFolder(options.gameFolder, Name), chosenCars(options));
    if (!m_wroteCars)
        *error = "Cannot write " + carsFile() + ".";
    return m_wroteCars;
}

bool Install::settings(std::string* error)
{
    // NFSU2 Unlimiter 3.1.1.1337 every key: user decision: its shipped value (Extra Customization on, as on the PC)
    std::vector<mods::ini::Line> lines;
    for (const mods::IniKey& k : mods::source(mods::Unlimiter).keys)
    {
        // NFSU2 Unlimiter 3.1.1.1337 [Fixes] DisappearingWheelsFix: deviation (user, 30 Nov): 0, no open-wheel cars
        const bool wheels = !strcmp(k.section, unlimiter::FixesSection) &&
                            !strcmp(k.key, unlimiter::DisappearingWheelsFixKey);
        lines.push_back({ k.section, k.key, wheels ? "0" : k.def, nullptr });
    }
    const std::string stored = storedCase(staging, base->stored(UnlimiterIni));
    if (!step("write " + stored, error) || !makeFolders(staging, stored) ||
        !mods::ini::set(staging + "/" + stored, lines))
    {
        if (error->empty())
            *error = "cannot write " + stored;
        return false;
    }
    struct stat info;
    if (stat((staging + "/" + stored).c_str(), &info) != 0)
    {
        *error = "cannot write " + stored;
        return false;
    }
    stage.files.push_back({ stored, uint64_t(info.st_size) });
    return true;
}

bool Install::ready(std::string* error)
{
    if (!otherOff(options.gameFolder, error))
        return false;
    bool any = false;
    for (bool c : options.cars)
        any = any || c;
    if (!any)
    {
        *error = "No car of Bayview's Best is chosen.";
        return false;
    }
    return step("conflict", error) && checkBase(error);
}

void Install::rollback()
{
    overlay::removeTree(staging);
    overlay::repair(options.gameFolder, Name);
    if (m_wroteCars && !m_hadCars)
        remove(carsFile().c_str());
    else if (m_wroteCars && !writeFile(carsFile(), m_carsBefore))
        pf::logError("bayview: cannot put %s back", carsFile().c_str());
    if (m_madeMods)
        rmdir((options.gameFolder + "/" + overlay::ModsFolder).c_str());
}

bool Install::run(std::string* error)
{
    const std::string game = options.gameFolder;
    if (!ready(error) || !checkMod(error))
        return false;
    if (isFolder(staging) || isFolder(overlay::oldFolder(game, Name)))
        overlay::repair(game, Name);
    const std::string mods = game + "/" + overlay::ModsFolder;
    if (!isFolder(mods))
    {
        if (mkdir(mods.c_str(), 0777) != 0)
        {
            *error = "Cannot make the folder " + mods + ".";
            return false;
        }
        m_madeMods = true;
    }
    bool ok = step("staging", error);
    if (ok && (overlay::removeTree(staging), mkdir(staging.c_str(), 0777) != 0))
    {
        *error = "Cannot make the folder " + staging + ".";
        ok = false;
    }
    ok = ok && script(error) && settings(error) && cars(error);
    if (ok)
    {
        progress(0.95f, "Finishing");
        overlay::Stamp stamp;
        stamp.name = Name;
        stamp.version = Version;
        stamp.revision = modreq::carSetRevision(Name);
        stamp.zip = options.zipSha256.empty() ? "-" : options.zipSha256;
        stamp.files = stage.files;
        ok = step("stamp", error);
        if (ok && !overlay::writeStamp(staging, stamp))
        {
            *error = std::string("Cannot write ") + overlay::StampFile + ".";
            ok = false;
        }
    }
    std::string why;
    ok = ok && step("swap", error);
    if (ok && !overlay::swapIn(game, Name, &why))
    {
        *error = "The install could not be swapped in: " + why;
        ok = false;
    }
    if (!ok)
    {
        if (error->empty())
            *error = "The install failed.";
        rollback();
        return false;
    }
    remove((overlay::modFolder(game, Name) + "/" + overlay::SwitchFile).c_str());
    overlay::start(game);
    progress(1.0f, "Installed");
    return true;
}

}

const char* carKey(Car car)
{
    static const char* const Keys[CarCount] = { "GS300", "CIVICEG", "INFIFX45", "CORVETTEC5" };
    return unsigned(car) < unsigned(CarCount) ? Keys[car] : "";
}

std::string storedCase(const std::string& folder, const std::string& relative)
{
    std::string out, at = folder;
    size_t start = 0;
    bool found = true;
    while (start <= relative.size())
    {
        size_t end = relative.find('/', start);
        if (end == std::string::npos)
            end = relative.size();
        std::string part = relative.substr(start, end - start);
        if (found)
        {
            found = false;
            if (DIR* dir = opendir(at.c_str()))
            {
                std::string match;
                while (dirent* e = readdir(dir))
                {
                    if (part == e->d_name)
                    {
                        match = part;
                        break;
                    }
                    if (match.empty() && lower(part) == lower(e->d_name))
                        match = e->d_name;
                }
                closedir(dir);
                if (!match.empty())
                {
                    part = match;
                    found = true;
                }
            }
            at += "/" + part;
        }
        out += (out.empty() ? "" : "/") + part;
        start = end + 1;
    }
    return out;
}

bool GameFolder::exists(const std::string& path)
{
    return isFile(m_folder + "/" + stored(path));
}

bool GameFolder::read(const std::string& path, bin::Bytes* out, std::string* error)
{
    return readFile(m_folder + "/" + stored(path), out, error);
}

std::string GameFolder::stored(const std::string& path)
{
    return storedCase(m_folder, path);
}

bool install(const Options& options, std::string* error)
{
    error->clear();
    Install job(options);
    const bool ok = job.run(error);
    if (ok)
        pf::logInfo("bayview: Bayview's Best %s installed in mods/%s (%u files)", Version, Name,
                    unsigned(job.stage.files.size()));
    else
        pf::logError("bayview: the install failed: %s", error->c_str());
    return ok;
}

bool ready(const Options& options, std::string* error)
{
    error->clear();
    Install job(options);
    return job.ready(error);
}

bool installed(const std::string& gameFolder, bool cars[CarCount])
{
    const int bits = mods::bayviewInstalled(gameFolder);
    for (int c = 0; c < CarCount; ++c)
        cars[c] = (bits >> c) & 1;
    return bits != 0;
}

bool update(const Options& options, std::string* error)
{
    error->clear();
    int bits = 0;
    for (int c = 0; c < CarCount; ++c)
        bits |= options.cars[c] ? 1 << c : 0;
    const bool any = bits != 0;
    if (any && bits != mods::bayviewInstalled(options.gameFolder))
        return install(options, error);
    if ((any && !otherOff(options.gameFolder, error)) || (options.fault && !options.fault("cars", error)) ||
        !overlay::writeCars(overlay::modFolder(options.gameFolder, Name), chosenCars(options)))
    {
        if (error->empty())
            *error = "The chosen cars could not be saved in mods/bayview.ini.";
        pf::logError("bayview: %s", error->c_str());
        return false;
    }
    overlay::start(options.gameFolder);
    if (options.progress)
        options.progress(1.0f, "Saved");
    return true;
}

}}

#ifdef NFSU_MOD_DOWNLOAD
namespace ug2 { namespace mods {

namespace
{

bayview::Options chosen(const std::string& gameFolder, const Values& values)
{
    bayview::Options o;
    o.gameFolder = gameFolder;
    const int bits = bayviewChosen(gameFolder, values);
    for (int c = 0; c < bayview::CarCount; ++c)
        o.cars[c] = (bits >> c) & 1;
    return o;
}

}

bool BayviewPack::ready(const std::string& gameFolder, const Values& values, std::string* error) const
{
    return bayview::ready(chosen(gameFolder, values), error);
}

bool BayviewPack::build(const std::string& gameFolder, const Values& values, const Report& progress,
                        const std::atomic<bool>& abort, std::string* error) const
{
    bayview::Options o = chosen(gameFolder, values);
    o.modRoot = gameFolder + "/" + BayviewData;
    o.zipSha256 = download.archives[0].sha256;
    o.progress = progress;
    o.abort = &abort;
    o.removeDamaged = true;
    const int cars = bayviewChosen(gameFolder, values);
    const bool rebuild = cars != 0 && cars != bayviewInstalled(gameFolder);
    if (rebuild && !bayviewData(gameFolder))
    {
        *error = "The pack's files in mods/bayview.data are missing; switch a car on again to download them.";
        return false;
    }
    if (bayview::update(o, error))
        return true;
    if (rebuild && !bayviewData(gameFolder))
        *error += " The pack's files are downloaded again when a car is switched on.";
    return false;
}

}}
#endif
