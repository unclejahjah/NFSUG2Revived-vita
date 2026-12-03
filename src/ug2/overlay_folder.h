#ifndef UG2_OVERLAY_FOLDER_H_
#define UG2_OVERLAY_FOLDER_H_

// Mod folders under <game>/mods: switch, install stamp, status and the interruption-safe swap. No guest code; the
// launcher links it (docs/overlay.md).

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ug2 { namespace overlay {

const char* const ModsFolder = "mods";                  // relative to the game folder
const char* const SwitchFile = "vita.ini";              // in the mod folder
const char* const SwitchSection = "Vita";
const char* const SwitchKey = "Enabled";
const char* const StampFile = "vita_install.txt";       // in the mod folder, written last by the installer
const char* const StagingSuffix = ".installing";        // mods/<name>.installing: the new files being staged
const char* const OldSuffix = ".old";                   // mods/<name>.old: the previous install during a swap
const char* const CarsSuffix = ".ini";                  // mods/<name>.ini: a car set's chosen cars, its only switch
const char* const DataSuffix = ".data";                 // mods/<name>.data: an installer's kept files, never a mod
const char* const DownloadsFolder = "downloads";        // mods/downloads: the player's zips, only ever read, never a mod

struct StampEntry
{
    std::string path;                                   // relative, '/' separators, the game folder's case
    uint64_t size = 0;
};

struct Stamp
{
    std::string name;
    std::string version;
    std::string zip = "-";                              // the archive's sha256 in hex, or "-"
    int revision = 0;                                   // the installer's, written when not 0
    std::vector<StampEntry> files;
};

// Whether a mod folder's name is the player's folder's.
bool playerFolder(const std::string& name);
std::string modFolder(const std::string& gameFolder, const std::string& name);
std::string stagingFolder(const std::string& gameFolder, const std::string& name);
std::string oldFolder(const std::string& gameFolder, const std::string& name);

// Parses a stamp; false with the faulty line in error.
bool parseStamp(const std::string& text, Stamp* out, std::string* error);
std::string formatStamp(const Stamp& stamp);
bool readStamp(const std::string& folder, Stamp* out, std::string* error);
// Through a temporary file and a rename.
bool writeStamp(const std::string& folder, const Stamp& stamp);
// Every stamped file present with its size.
bool verify(const std::string& folder, const Stamp& stamp, std::string* error);
// Whether a stamp path is a port file (vita.ini, stamp).
bool portFile(const std::string& path);

bool switchOn(const std::string& folder);
bool setSwitch(const std::string& folder, bool on);
// vita.ini's switch, or a complete stamp; a car set's chosen cars too.
bool on(const std::string& folder);

typedef std::set<std::string> Cars;
// The stamped CARS/<car>/GEOMETRY.BIN, upper case.
Cars stampCars(const Stamp& stamp);
// The chosen cars; false with why when missing or damaged.
bool readCars(const std::string& folder, Cars* cars, std::string* why);
// Writes and checks them; false: the previous file is back.
bool writeCars(const std::string& folder, const Cars& cars);

struct Status
{
    std::string name;
    bool present = false;       // the mod folder exists
    bool enabled = false;       // vita.ini [Vita] Enabled = 1, or no vita.ini (the stamp decides)
    bool leftovers = false;     // mods/<name>.installing or mods/<name>.old exists
    bool stamped = false;       // the stamp parses
    bool complete = false;      // every stamped file has its size
    bool carsBad = false;       // a car set's chosen cars are missing, damaged or not the stamped ones
    bool outdated = false;      // a car set's complete stamp has another installer revision
    Stamp stamp;
    std::string reason;         // why it is off; empty when it can be on
    bool usable() const { return reason.empty(); }
    // Complete and of this revision, on or dormant.
    bool installed() const { return present && enabled && !leftovers && complete && !outdated; }
};
Status status(const std::string& gameFolder, const std::string& name);

// Sorted mod folder names; leftovers and data folders left out.
std::vector<std::string> names(const std::string& gameFolder);
// Switched-on mod folders; true when more than one.
bool conflict(const std::string& gameFolder, std::vector<std::string>* names);

// Swaps a verified staging folder in for mods/<name>; keeps vita.ini.
bool swapIn(const std::string& gameFolder, const std::string& name, std::string* error);
// Finishes or undoes an interrupted swap; not during an install.
bool repair(const std::string& gameFolder, const std::string& name);
void repairAll(const std::string& gameFolder);
bool removeTree(const std::string& path);

}}

#endif /* !UG2_OVERLAY_FOLDER_H_ */
