// The overlay's process state: which mod folder is on, and its index of served files from the stamp.

#include "overlay.h"

#include <platform/log.h>
#include <cstring>
#include <mutex>
#include <set>
#include <strings.h>
#include <sys/stat.h>

namespace ug2 { namespace overlay {

namespace
{

Status s_status;
std::string s_game;
std::string s_root;                                     // the mod folder, when on
std::map<std::string, std::string> s_index;             // lower-case relative path: path in the mod folder
std::mutex s_logMutex;
std::set<std::string> s_logged;

std::string normalise(const std::string& relative)
{
    std::string out;
    out.reserve(relative.size());
    for (char c : relative)
    {
        c = c >= 'A' && c <= 'Z' ? char(c + 32) : c == '\\' ? '/' : c;
        if (c == '/' && (out.empty() || out.back() == '/'))
            continue;
        out += c;
    }
    return out;
}

bool endsWith(const std::string& text, const char* suffix)
{
    const size_t n = strlen(suffix);
    return text.size() >= n && text.compare(text.size() - n, n, suffix) == 0;
}

// Saves, registry, cfg and logs never come from a mod.
bool served(const std::string& key)
{
    const std::string first = key.substr(0, key.find('/'));
    if (first == "save" || first == "savegames")
        return false;
    if (key.find('/') == std::string::npos)
        return !portFile(key) && key != "registry.txt" && !endsWith(key, ".cfg") && !endsWith(key, ".log");
    return true;
}

std::string joinNames(const std::vector<std::string>& names)
{
    std::string text;
    for (size_t i = 0; i < names.size(); ++i)
        text += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    return text;
}

void reset()
{
    s_status = Status();
    s_root.clear();
    s_index.clear();
}

}

void start(const std::string& gameFolder)
{
    reset();
    s_game = gameFolder;
    std::vector<std::string> on;
    if (conflict(gameFolder, &on))
    {
        pf::logError("overlay: %s are %s on; only one mod folder can be on, using none", joinNames(on).c_str(),
                     on.size() == 2 ? "both" : "all");
        return;
    }
    for (const std::string& name : names(gameFolder))
    {
        const Status s = status(gameFolder, name);
        if (!s.usable())
        {
            if (s.carsBad)
                pf::logError("overlay: %s off: %s", name.c_str(), s.reason.c_str());
            else
                pf::logInfo("overlay: %s off: %s", name.c_str(), s.reason.c_str());
            continue;
        }
        s_status = s;
        s_root = modFolder(gameFolder, name);
        for (const StampEntry& entry : s.stamp.files)
        {
            const std::string key = normalise(entry.path);
            if (served(key))
                s_index[key] = entry.path;
        }
        pf::logInfo("overlay: %s %s on: %u files from %s/%s", name.c_str(), s.stamp.version.c_str(),
                    unsigned(s_index.size()), ModsFolder, name.c_str());
    }
}

bool active()
{
    return !s_root.empty();
}

const Status& current()
{
    return s_status;
}

std::map<std::string, std::string> hostFiles()
{
    std::map<std::string, std::string> files;
    for (const auto& entry : s_index)
        files[entry.first] = s_root + "/" + entry.second;
    return files;
}

std::string path(const std::string& gameFolder, const std::string& relative)
{
    if (active() && gameFolder == s_game)
    {
        const auto found = s_index.find(normalise(relative));
        if (found != s_index.end())
        {
            std::lock_guard<std::mutex> lock(s_logMutex);
            if (s_logged.insert(found->first).second)
                pf::logInfo("overlay: %s read from %s", found->second.c_str(), s_root.c_str());
            return s_root + "/" + found->second;
        }
    }
    return gameFolder + "/" + relative;
}

bool restamp(const std::string& hostPath)
{
    if (!active() || hostPath.compare(0, s_root.size() + 1, s_root + "/") != 0)
        return false;
    const std::string relative = hostPath.substr(s_root.size() + 1);
    struct stat info;
    if (stat(hostPath.c_str(), &info) != 0)
        return false;
    for (StampEntry& entry : s_status.stamp.files)
    {
        if (entry.path == relative && entry.size != uint64_t(info.st_size))
        {
            entry.size = uint64_t(info.st_size);
            return writeStamp(s_root, s_status.stamp);
        }
    }
    return false;
}

}}
