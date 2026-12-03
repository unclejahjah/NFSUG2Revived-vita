// EU Car Content, the one Extra Options setting that needs files, shared by the game and the launcher.
// Its patches: applyPatches (src/ug2/mods_runtime.cpp).

#include "eu_cars.h"
#include "extra_options.h"
#include "../setting.h"
#include <overlay.h>
#include <sys/stat.h>

namespace ug2 { namespace modreq {

namespace
{

bool exists(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

class EuCars : public Setting
{
public:
    EuCars()
        : Setting(exopts::Name, "EU Car Content", exopts::IniPath, exopts::RegionSection, exopts::RegionKey) {}

    bool requirementsMet(const std::string& gameFolder) const override
    {
        bool all = true;
        for (const char* car : eucars::Cars)
            for (const char* file : eucars::CarFiles)
                // ExtraOptions 5.1.0.1340 [Gameplay] UnlockRegionalCars: deviation: all four files, the mod checks two
                all = exists(overlay::path(gameFolder, std::string("CARS/") + car + "/" + file)) && all;
        return all;
    }

    std::string requirementsString(const std::string& gameFolder) const override
    {
        return "Assets for PEUGOT106 and CORSA must be located in " + gameFolder + "/CARS";
    }
};

}

MOD_SETTING(EuCars, EuCarContent)

}}
