#ifndef MODS_MOD_H_
#define MODS_MOD_H_

// The base of every PC mod, launcher side: its settings, its download, how it is installed and whether its files are
// all there. The game never links it (docs/adding-a-mod.md).

#include "setting.h"
#include <platform/textfile.h>
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace ug2 { namespace mods {

// The Mods tab's settings, in the list's order.
enum Id
{
#define SETTING(id) id,
#define TAB_SETTING(id) id,
#include "list.def"
    Count
};

// The mods, in the list's order.
enum SourceId
{
#define MOD(id) id,
#include "list.def"
    SourceCount
};

struct Info
{
    const char* mod;            // its name
    const char* version;
    const char* author;
    const char* iniPath;        // relative to the game folder
    bool packaged = false;      // set only by mod packages: nothing on the Mods tab, which never writes the file
};

// One key of a mod's PC ini. A supported key has a Feature; flip the flag when one is added.
struct IniKey
{
    const char* section;
    const char* key;
    const char* def;            // the mod's default
    bool supported;
    const char* unavailable = nullptr;  // why the Vita cannot run it; shown on its unsupported row
};

// One file the mod needs: where it is in the archive and where it goes in the game folder.
struct FileLocation
{
    std::string from;           // path in the archive, '/' separated
    std::string to;             // relative to the game folder, as in the PC game's layout
    uint64_t bytes;
    std::string sha256 = std::string();     // lower-case hex; every file needs one to come from a player's zip
};

// One archive of a download, fetched directly or through a download page.
struct Archive
{
    std::string url;            // https: the archive (zip, 7z or rar), or with link the page that links to it
    std::string link;           // page kind: the href to take, '#' for digits and '*' for one path part
    std::string name;           // shown while fetched, a player's zip's name; empty: the URL's last part
    uint64_t bytes = 0;
    std::string sha256;         // lower-case hex
    std::vector<FileLocation> files;
    std::string otherName = std::string();  // a second name a player's zip may have

    std::string fileName() const;
};

// Where a mod's files can be fetched from; launcher only, the game never downloads.
struct Download
{
    std::string name;           // named in the pop-up; empty: the source mod's
    std::string author;         // credited after the name
    std::string from;           // credited as the files' host; empty: the internet
    std::vector<Archive> archives;
    std::string unpackTo;       // Install::ModFolder: the files unpack there (game-relative) and stay
    uint64_t installerBytes = 0;    // what its build writes
    std::string version = std::string();    // named after the name; empty: the files have none

    uint64_t archiveBytes() const;
    uint64_t installedBytes() const;
    size_t fileCount() const;
    // Archives + unpacked or installed files + installer bytes.
    uint64_t spaceNeeded() const { return archiveBytes() + installedBytes() + installerBytes; }
};

// How a mod's files get into the game folder.
enum class Install
{
    None,                       // it has no files
    Files,                      // unpacked straight to their places
    ModFolder,                  // unpacked to Download::unpackTo and kept; Save's build makes mods/<name> from them
};

enum class Status
{
    Missing,                    // no file is there
    Incomplete,                 // some files are missing
    Damaged,                    // a file is not the listed one
    Outdated,                   // the files are right, the built install is another revision's
    Ready,
};
enum class Check { Quick, Full };   // sizes; SHA-256 too

// A supported key on the Mods tab: its name, section, key and requirements are the shared setting's (setting.h), or
// for a launcher-only switch its own.
struct Feature
{
    Id id;
    modreq::SettingId setting;  // SettingCount with own
    SourceId source;            // its mod: heading, settings file and download
    const char* description;    // quoted from the mod's own readme
    const char* comment;        // our wording, for a line we write
    std::vector<const char*> overlaps;  // cfg keys that would control the same feature; none may exist
    const modreq::Setting* own = nullptr;   // a setting the game never sees
    const char* note = nullptr;             // our line after the description
};

struct State
{
    bool iniFound = false;
    bool unreadable = false;            // the ini exists but cannot be read (pf::readTextFile); the mod is off
    bool keyFound = false;              // the readable ini has the key
    double value = 0;                   // as the mod reads it, when keyFound; a missing key is vanilla
    bool on = false;                    // keyFound and the value non-zero
    bool met = false;                   // modreq::Setting::requirementsMet
    std::string requirements;           // modreq::Setting::requirementsString
};

typedef std::vector<std::pair<int, std::string>> Values;    // the Mods tab's, by Id
typedef std::function<void(float fraction, const std::string& text)> Report;

class Mod : public Info
{
public:
    std::vector<IniKey> keys;           // every key of its ini, in the ini's order
    std::vector<Feature> features;      // its supported keys
    Install install;
    Download download;                  // at most one; no archives: the files cannot be downloaded

    Mod(const Info& info, std::vector<IniKey> keys, std::vector<Feature> features, Install install = Install::None,
        Download download = Download())
        : Info(info), keys(std::move(keys)), features(std::move(features)), install(install),
          download(std::move(download)) {}
    Mod(const Mod&) = delete;
    Mod& operator=(const Mod&) = delete;
    virtual ~Mod() {}

    bool downloadable() const;
    // Where a listed file is once installed.
    std::string installedPath(const std::string& gameFolder, const FileLocation& file) const;
    // Whether every listed file is there; only reads.
    virtual Status status(const std::string& gameFolder, Check check) const;

    // Its settings file, or what stands for it.
    virtual pf::TextFile settingsFile(const std::string& gameFolder) const;
    // A feature's value as saved, without its requirements.
    virtual State read(const Feature& feature, const std::string& gameFolder) const;
    // A line before the feature's description, or empty.
    virtual std::string notice(const Feature& feature, const std::string& gameFolder) const;

    // No download is needed, with the Mods tab's values.
    virtual bool met(const Feature& feature, const std::string& gameFolder, const Values& values) const;

    // Install::ModFolder, each with the Mods tab's values.
    // Before the download.
    virtual bool ready(const std::string& gameFolder, const Values& values, std::string* error) const;
    // Save has something to build.
    virtual bool changed(const std::string& gameFolder, const Values& values) const;
    // Free bytes that build needs.
    virtual uint64_t buildBytes(const std::string& gameFolder, const Values& values) const;
    // Save's work; false: nothing changed.
    virtual bool build(const std::string& gameFolder, const Values& values, const Report& progress,
                       const std::atomic<bool>& abort, std::string* error) const;
};

// Each listed mod's object, which its <mod>.cpp defines.
#define MOD(id) Mod& id##Mod();
#include "list.def"

const Feature& get(Id id);
inline const modreq::Setting& def(const Feature& mod) { return mod.own ? *mod.own : modreq::setting(mod.setting); }
const Mod& source(SourceId id);
// Replaces a mod's download; the host tests register fake ones.
void setDownload(SourceId id, const Download& download);
std::string heading(const Mod& source);      // "{mod} {version} by {author}"
std::string fileName(const Mod& source);     // the ini's name, e.g. NFSU2ExtraOptionsSettings.ini
// The first cfg key controlling the same feature, or null.
const char* cfgOverlap(const Feature& mod);

// The mod's ini through mINI, patched for Extra Options' "Key = 1   // comment" lines.
namespace ini
{
// The value of key in section, without its comment.
bool get(const std::string& file, const char* section, const char* key, std::string* value);
}

// A settings file's path; the overlay's copy when it serves one.
std::string pathIn(const std::string& folder, const char* relative);
bool fileExists(const std::string& file);

State state(const Feature& mod, const std::string& gameFolder);

// On in the ini and every requirement met: what the game does.
bool runs(const Feature& mod, const std::string& gameFolder);

}}

#endif
