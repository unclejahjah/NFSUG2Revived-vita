#ifndef MODS_BAYVIEW_H_
#define MODS_BAYVIEW_H_

// Bayview's Best Car Pack 2.0.1 as the launcher knows it: developer settings only; its four switches are the cars in
// mods/bayview.ini.

#include "../mod.h"

namespace ug2 { namespace mods {

class BayviewPack : public Mod
{
public:
    BayviewPack();
    Status status(const std::string& gameFolder, Check check) const override;
    pf::TextFile settingsFile(const std::string& gameFolder) const override;
    State read(const Feature& feature, const std::string& gameFolder) const override;
    std::string notice(const Feature& feature, const std::string& gameFolder) const override;
    bool met(const Feature& feature, const std::string& gameFolder, const Values& values) const override;
    bool changed(const std::string& gameFolder, const Values& values) const override;
    uint64_t buildBytes(const std::string& gameFolder, const Values& values) const override;
#ifdef NFSU_MOD_DOWNLOAD
    // bayview_install.cpp:
    bool ready(const std::string& gameFolder, const Values& values, std::string* error) const override;
    bool build(const std::string& gameFolder, const Values& values, const Report& progress,
               const std::atomic<bool>& abort, std::string* error) const override;
#endif
};

const char* const BayviewData = "mods/bayview.data";    // the kept, unpacked v2.0.1 archive
// Car bits of a complete 2.0.1 mods/bayview, on or dormant.
int bayviewInstalled(const std::string& gameFolder);
// Car bits of an install by another installer revision.
int bayviewOutdated(const std::string& gameFolder);
// The installed bits when the chosen cars are those.
int bayviewOn(const std::string& gameFolder);
// Every pinned file of the kept data with its size.
bool bayviewData(const std::string& gameFolder);
// Car bits from the Mods tab's values, else those on.
int bayviewChosen(const std::string& gameFolder, const Values& values);

}}

#endif
