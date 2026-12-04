// The mods' shared settings, from the one list (list.def): lookup and the values as the mods read them.

#include "setting.h"
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstring>

namespace ug2 { namespace modreq {

namespace
{

// Addresses only, so no static object of a mod is needed yet.
const Setting* const* const s_settings[SettingCount] =
{
#define SETTING(id) &id##Setting,
#define GAME_SETTING(id) &id##Setting,
#include "list.def"
};

// std::stoi(text, nullptr, base): false where it would throw.
bool stoi(const std::string& text, int base, int* out)
{
    const char* p = text.c_str();
    while (isspace(static_cast<unsigned char>(*p)))
        ++p;
    char* end = nullptr;
    errno = 0;
    const long value = strtol(p, &end, base);
    if (end == p || errno == ERANGE || value < INT_MIN || value > INT_MAX)
        return false;
    *out = int(value);
    return true;
}

}

const Setting& setting(SettingId id)
{
    return **s_settings[id];
}

SettingId find(const char* iniPath, const char* section, const char* key)
{
    for (int i = 0; i < SettingCount; ++i)
    {
        const Setting& s = **s_settings[i];
        if (!strcmp(s.iniPath, iniPath) && !strcmp(s.section, section) && !strcmp(s.key, key))
            return SettingId(i);
    }
    return SettingCount;
}

int carSetRevision(const std::string& folder)
{
#define CAR_SET(name, revision) if (folder == #name) return revision;
#include "list.def"
    return 0;
}

double codeDefault(const Setting& s)
{
    return atof(s.codeDefault);
}

double parse(const Setting& s, const std::string& text)
{
    if (s.kind == Kind::Float)
        return atof(text.c_str());
    const bool hex = text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
    int value;
    return stoi(text, hex ? 16 : 10, &value) ? value : codeDefault(s);
}

}}
