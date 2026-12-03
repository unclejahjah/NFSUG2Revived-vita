// The launcher's mods, from the one list (list.def): lookup, headings and the saved state of their settings.

#include "mod.h"
#include <overlay.h>
#define MINI_CASE_SENSITIVE
#include "mini/ini.h"
#include <platform/settings.h>
#include <cstring>
#include <sys/stat.h>

namespace ug2 { namespace mods {

namespace
{

// Functions, so no static object of a mod is needed yet.
typedef Mod& (*Getter)();
const Getter s_mods[] =
{
#define MOD(id) id##Mod,
#include "list.def"
};

std::vector<const Feature*> byId()
{
    std::vector<const Feature*> table(Count, nullptr);
    for (Getter mod : s_mods)
        for (const Feature& feature : mod().features)
            table[feature.id] = &feature;
    return table;
}

}

const Feature& get(Id id)
{
    static const std::vector<const Feature*> table = byId();
    return *table[id];
}

const Mod& source(SourceId id)
{
    return s_mods[id]();
}

void setDownload(SourceId id, const Download& download)
{
    s_mods[id]().download = download;
}

std::string fileName(const Mod& source)
{
    const char* slash = strrchr(source.iniPath, '/');
    return slash ? slash + 1 : source.iniPath;
}

std::string heading(const Mod& source)
{
    return std::string(source.mod) + " " + source.version + " by " + source.author;
}

const char* cfgOverlap(const Feature& mod)
{
    for (const char* key : mod.overlaps)
    {
        if (pf::findSetting(pf::canonicalKey(key)))
            return key;
    }
    return nullptr;
}

namespace ini
{

bool get(const std::string& file, const char* section, const char* key, std::string* value)
{
    mINI::INIStructure data;
    if (!mINI::INIFile(file).read(data) || !data.has(section) || !data.get(section).has(key))
        return false;
    *value = data.get(section).get(key);
    return true;
}

}

std::string pathIn(const std::string& folder, const char* relative)
{
    return overlay::path(folder, relative);
}

bool fileExists(const std::string& file)
{
    struct stat info;
    return stat(file.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

State state(const Feature& mod, const std::string& gameFolder)
{
    State s = source(mod.source).read(mod, gameFolder);
    s.met = def(mod).requirementsMet(gameFolder);
    s.requirements = def(mod).requirementsString(gameFolder);
    return s;
}

bool runs(const Feature& mod, const std::string& gameFolder)
{
    const State s = state(mod, gameFolder);
    return s.on && s.met;
}

}}
