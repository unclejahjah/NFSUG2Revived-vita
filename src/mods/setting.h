#ifndef MODS_SETTING_H_
#define MODS_SETTING_H_

// The base of a mod setting: its key, value type and defaults, and whether it can work in a game folder. Built into
// both the game and the launcher, so both read and decide the same way.

#include <string>
#include <vector>

namespace ug2 { namespace modreq {

enum SettingId
{
#define SETTING(id) id,
#define GAME_SETTING(id) id,
#include "list.def"
    SettingCount
};

// Bool: a number read as != 0. Int and Enum: whole numbers, Enum with a label per value. Float: a decimal.
enum class Kind { Bool, Int, Float, Enum };

class Setting
{
public:
    const char* mod;                    // display name of the source mod
    const char* name;
    const char* iniPath;                // relative to the game folder
    const char* section;
    const char* key;
    Kind kind = Kind::Bool;
    const char* codeDefault = "1";      // what the mod uses when the key is missing
    const char* shipped = "1";          // the value in the mod's own settings file
    // The value with which the mod's patches give the game's own bytes: the Mods tab's default and a new file's
    // value. Empty when no value does: the key's Vanilla choice, which leaves it out of the file.
    const char* vanilla = "0";
    double min = 0, max = 1, step = 1;  // the Mods tab's range
    std::vector<const char*> labels;    // Enum: one per value from min

    Setting(const char* mod, const char* name, const char* iniPath, const char* section, const char* key)
        : mod(mod), name(name), iniPath(iniPath), section(section), key(key) {}
    Setting(const char* mod, const char* name, const char* iniPath, const char* section, const char* key, Kind kind,
            const char* codeDefault, const char* shipped, const char* vanilla, double min = 0, double max = 1,
            double step = 1, std::vector<const char*> labels = {})
        : mod(mod), name(name), iniPath(iniPath), section(section), key(key), kind(kind), codeDefault(codeDefault),
          shipped(shipped), vanilla(vanilla), min(min), max(max), step(step), labels(labels) {}
    virtual ~Setting() {}
    // The base needs nothing.
    virtual bool requirementsMet(const std::string&) const { return true; }
    // One short sentence saying what the setting needs.
    virtual std::string requirementsString(const std::string&) const { return std::string(); }
};

// Each listed setting's object, which its mod's <mod>_settings.cpp defines.
#define SETTING(id) extern const Setting* const id##Setting;
#define GAME_SETTING(id) extern const Setting* const id##Setting;
#include "list.def"
#define MOD_SETTING(Class, id, ...) \
    static const Class s_##id{ __VA_ARGS__ }; \
    const Setting* const id##Setting = &s_##id;

const Setting& setting(SettingId id);
// SettingCount when no setting uses that key.
SettingId find(const char* iniPath, const char* section, const char* key);

// The key's value as the mod reads it from text (no comment): an Int, Enum or Bool through std::stoi (base 16 after
// 0x), the code default when that fails; a Float through atof.
double parse(const Setting& s, const std::string& text);
double codeDefault(const Setting& s);

// A car set's installer revision; 0: another mod folder.
int carSetRevision(const std::string& folder);

}}

#endif
