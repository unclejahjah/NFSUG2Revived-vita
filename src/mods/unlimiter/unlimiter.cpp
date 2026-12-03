// NFSU2 Unlimiter's ini keys, for the mod packages' installers; nothing on the Mods tab, no files.

#include "unlimiter.h"
#include "../mod.h"

namespace ug2 { namespace mods {

Mod& UnlimiterMod()
{
    // NFSU2 Unlimiter 3.1.1.1337 every key: its ini's keys in order, Init()'s defaults (RandomNameHook: the code reads
    // EnableRandomNameHook, so the ini's key is never found and the default 1 always applies)
    static Mod mod(
    {
        unlimiter::Name, unlimiter::Version, unlimiter::Author, unlimiter::IniPath,
        true,   // NFSU2 Unlimiter 3.1.1.1337 every key: set only by mod packages or by hand (user, 30 Nov)
    },
    {
        { "Main", "AllNewCarsInitiallyUnlocked", "0", false },
        { "Main", "AllNewCarsCanBeDrivenByAI", "0", false },
        { unlimiter::MainSection, unlimiter::ExtraCustomizationKey, "1", false },
        { "Main", "RandomNameHook", "1", false },
        { unlimiter::FixesSection, unlimiter::DisappearingWheelsFixKey, "1", false },
        { "Fixes", "WorldCrashFixes", "1", false },
        { unlimiter::FixesSection, unlimiter::CabinNeonFixKey, "1", false },
        { "Fixes", "RaceEngageDialogFix", "1", false },
        { unlimiter::FixesSection, unlimiter::FngFixKey, "1", false },
        { unlimiter::MiscSection, unlimiter::ExpandMemoryPoolsKey, "1", false, unlimiter::ExpandMemoryPoolsWhy },
        { "Misc", "ForceStockPartsOnAddOnOpponents", "0", false },
    },
    {});
    return mod;
}

}}
