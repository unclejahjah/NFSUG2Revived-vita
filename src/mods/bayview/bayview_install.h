#ifndef LAUNCHER_BAYVIEW_H_
#define LAUNCHER_BAYVIEW_H_

// Bayview's Best Car Pack 2.0.1 installed into mods/bayview: the bytes headless Binary 2.8.3 writes, after pinned
// checks of the mod and the stock files (docs/bayview.md).

#include "bayview_files.h"
#include "binary/keys.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ug2 { namespace bayview {

const char* const LaunchFile = "ModInstaller.end";

// The car's CarTypeInfos name, as in mods/bayview.ini.
const char* carKey(Car car);

// Binary key-list strings the install needs, in list order.
const std::vector<const char*>& listKeys();

// The game files an install starts from, by game-relative path.
class BaseFiles
{
public:
    virtual ~BaseFiles() {}
    virtual bool exists(const std::string& path) = 0;
    virtual bool read(const std::string& path, bin::Bytes* out, std::string* error) = 0;
    // The path in the base's case; missing parts as given.
    virtual std::string stored(const std::string& path) = 0;
};

// A game folder's own files, matched case-insensitively.
class GameFolder : public BaseFiles
{
public:
    explicit GameFolder(const std::string& folder) : m_folder(folder) {}
    bool exists(const std::string& path) override;
    bool read(const std::string& path, bin::Bytes* out, std::string* error) override;
    std::string stored(const std::string& path) override;

private:
    std::string m_folder;
};

// A folder's existing path matching relative case-insensitively, or relative's case.
std::string storedCase(const std::string& folder, const std::string& relative);

struct Options
{
    std::string gameFolder;     // mods/bayview and mods/bayview.ini go here; nothing else is written
    std::string modRoot;        // the unpacked archive: ModInstaller.end and MODCARS
    BaseFiles* base = nullptr;  // null: the game folder's files
    bool cars[CarCount] = { true, true, true, true };
    std::string zipSha256 = "-";
    std::function<void(float fraction, const std::string& text)> progress;
    const std::atomic<bool>* abort = nullptr;
    bool removeDamaged = false; // a mod file failing its check is deleted from modRoot
    std::function<bool(const std::string& step, std::string* error)> fault;  // tests: false fails that step
    bin::Keys* keys = nullptr;  // tests: fresh keys with their own list; null: listKeys()
    bool stockCarTypes = true;  // false: Binary's rewrite of the stock car types (tests)
};

// Checks needing no mod files: other mods, cars, stock files.
bool ready(const Options& options, std::string* error);
// Installs and swaps in; false: one reason, nothing changed.
bool install(const Options& options, std::string* error);
// Chooses the cars; installs only a set not installed.
bool update(const Options& options, std::string* error);

// A complete 2.0.1 mods/bayview, on or dormant; cars as stamped.
bool installed(const std::string& gameFolder, bool cars[CarCount]);

}}

#endif
