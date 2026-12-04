// What every mod does unless it says otherwise: its ini read through mINI, its files checked against its list.

#include "mod.h"
#include <overlay.h>
#include <platform/sha256.h>
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

namespace ug2 { namespace mods {

namespace
{

const size_t HashBytes = 512 * 1024;

bool sameHash(const std::string& path, const std::string& wanted)
{
    FILE* in = fopen(path.c_str(), "rb");
    uint8_t* block = static_cast<uint8_t*>(malloc(HashBytes));
    pf::Sha256 hash;
    size_t n = 0;
    while (in && block && (n = fread(block, 1, HashBytes, in)) > 0)
        hash.update(block, n);
    const bool read = in && block && !ferror(in);
    if (in)
        fclose(in);
    free(block);
    return read && hash.hex() == wanted;
}

bool folderExists(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

}

std::string Archive::fileName() const
{
    if (!name.empty())
        return name;
    const size_t slash = url.rfind('/');
    return slash == std::string::npos ? url : url.substr(slash + 1);
}

uint64_t Download::archiveBytes() const
{
    uint64_t total = 0;
    for (const Archive& archive : archives)
        total += archive.bytes;
    return total;
}

uint64_t Download::installedBytes() const
{
    uint64_t total = 0;
    for (const Archive& archive : archives)
        for (const FileLocation& file : archive.files)
            total += file.bytes;
    return total;
}

size_t Download::fileCount() const
{
    size_t count = 0;
    for (const Archive& archive : archives)
        count += archive.files.size();
    return count;
}

bool Mod::downloadable() const
{
    if (download.archives.empty())
        return false;
    for (const Archive& archive : download.archives)
        if (archive.url.empty() || archive.files.empty())
            return false;
    return true;
}

std::string Mod::installedPath(const std::string& gameFolder, const FileLocation& file) const
{
    return install == Install::ModFolder ? gameFolder + "/" + download.unpackTo + "/" + file.to
                                         : overlay::path(gameFolder, file.to);
}

Status Mod::status(const std::string& gameFolder, Check check) const
{
    if (install == Install::ModFolder && !folderExists(gameFolder + "/" + download.unpackTo))
        return Status::Missing;
    bool missing = false, there = false, damaged = false;
    for (const Archive& archive : download.archives)
        for (const FileLocation& file : archive.files)
        {
            struct stat info;
            const bool found = stat(installedPath(gameFolder, file).c_str(), &info) == 0 && S_ISREG(info.st_mode);
            (found ? there : missing) = true;
            damaged = damaged || (found && uint64_t(info.st_size) != file.bytes);
            if (there && missing)
                return Status::Incomplete;
        }
    if (missing)
        return Status::Missing;
    for (const Archive& archive : download.archives)
        for (const FileLocation& file : archive.files)
            damaged = damaged || (check == Check::Full && !file.sha256.empty() &&
                                  !sameHash(installedPath(gameFolder, file), file.sha256));
    return damaged ? Status::Damaged : Status::Ready;
}

pf::TextFile Mod::settingsFile(const std::string& gameFolder) const
{
    std::string text;
    return pf::readTextFile(pathIn(gameFolder, iniPath).c_str(), &text);
}

State Mod::read(const Feature& feature, const std::string& gameFolder) const
{
    State s;
    std::string text, value;
    const modreq::Setting& setting = def(feature);
    const std::string file = pathIn(gameFolder, iniPath);
    const pf::TextFile kind = pf::readTextFile(file.c_str(), &text);
    s.iniFound = kind != pf::TextFile::Missing;
    s.unreadable = kind == pf::TextFile::Unreadable;
    s.keyFound = kind == pf::TextFile::Readable && ini::get(file, setting.section, setting.key, &value);
    // ExtraOptions 5.1.0.1340 every key: deviation (user decision): missing is vanilla, not the code default
    s.value = s.keyFound ? modreq::parse(setting, value) : 0;
    s.on = s.keyFound && s.value != 0;
    return s;
}

std::string Mod::notice(const Feature&, const std::string&) const
{
    return std::string();
}

bool Mod::met(const Feature& feature, const std::string& gameFolder, const Values&) const
{
    return def(feature).requirementsMet(gameFolder);
}

bool Mod::ready(const std::string&, const Values&, std::string* error) const
{
    *error = "The files for this mod cannot be installed by this build.";
    return false;
}

bool Mod::changed(const std::string&, const Values&) const
{
    return false;
}

uint64_t Mod::buildBytes(const std::string&, const Values&) const
{
    return 0;
}

bool Mod::build(const std::string&, const Values&, const Report&, const std::atomic<bool>&, std::string* error) const
{
    *error = "This mod cannot be installed by this build.";
    return false;
}

}}
