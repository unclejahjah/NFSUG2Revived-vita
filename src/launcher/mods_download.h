#ifndef LAUNCHER_MODS_DOWNLOAD_H_
#define LAUNCHER_MODS_DOWNLOAD_H_

// The Mods tab's downloads (fetch or the player's zip, SHA-256 check, unpack, install) and the mods' Save builds, on
// a worker thread holding the file lock.

#include "cfgui.h"
#include "file_lock.h"
#include "player_zip.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ug2 { namespace launcher {

const int MaxFolderDepth = 9;       // below ux0:; the Vita cannot create files deeper
// Folder levels below the device ("ux0:" or "/").
int folderDepth(const std::string& folder);
// Free bytes on the folder's device; false when unknown.
bool freeSpace(const std::string& folder, uint64_t* bytes);

const size_t MaxPageBytes = 1024 * 1024;
const char* const NoPageLink = "The download page did not give a link; try again later or download on a PC.";
// '#' matches digits, '*' one path part; whole URL.
bool linkMatches(const std::string& url, const std::string& pattern);
// The page's first href matching pattern, or empty.
std::string pageLink(const std::string& page, const std::string& pattern);

class ModDownloads : public cfgui::ModFiles
{
public:
    using Values = mods::Values;
    using Report = mods::Report;

    struct Options
    {
        std::string gameFolder;
        std::string caFile;             // empty: the system's CA store
        bool plainHttp = false;         // http:// too, for the host tests' local server
        FileLock* lock = nullptr;
        std::function<bool(const std::string& folder, uint64_t* bytes)> freeSpace = launcher::freeSpace;
        int maxFolderDepth = MaxFolderDepth;
        std::function<const mods::Mod*(int source)> builder;    // tests: stands in for a mod's checks and build
        std::function<bool(const std::string& step, std::string* error)> fault;     // tests: false fails that step
    };

    explicit ModDownloads(const Options& options);
    ~ModDownloads() override;

    bool requirementsMet(int id) override;
    std::string savedValue(int id) override;
    void values(const Values& values) override { m_values = values; }
    Offer offer(int id) override;
    bool start(int id, std::string* error) override;
    int saveJob() override;
    bool startSave(int id, std::string* error) override;
    Progress progress() override;
    void cancel() override;
    void finish() override;

    struct Job;

private:
    using Zips = std::vector<std::vector<std::unique_ptr<PlayerZip>>>;  // by archive, shown name first

    const mods::Mod& builder(int id) const;
    Zips findZips(int id) const;
    bool launch(Job* job, std::string* error);
    Options m_options;
    Job* m_job = nullptr;
    float m_shown = 0.0f;               // the bar never moves back
    Values m_values;
    int m_offered = -1;                 // the feature m_zips were offered for
    Zips m_zips;
    std::vector<PlayerZip> m_rejected;  // failed this session: not offered again
};

}}

#endif
