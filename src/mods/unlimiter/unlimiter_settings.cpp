// NFSU2 Unlimiter's settings, shared by the game and the launcher. Its patches: src/ug2/unlimiter.cpp,
// src/ug2/native/unlimiter*.cpp, applyPatches, MOD_SWITCHES.

#include "unlimiter.h"
#include "../setting.h"

namespace ug2 { namespace modreq {

// NFSU2 Unlimiter 3.1.1.1337: code defaults from Init() (ReadInteger(..., 1) != 0), shipped values from its ini
#define OPTION(id, name, section, key) \
    MOD_SETTING(Setting, id, unlimiter::Name, name, unlimiter::IniPath, section, key)

OPTION(UnlimiterExtraCustomization, "Extra Customization", unlimiter::MainSection, unlimiter::ExtraCustomizationKey)
OPTION(UnlimiterDisappearingWheelsFix, "Disappearing Wheels Fix", unlimiter::FixesSection,
       unlimiter::DisappearingWheelsFixKey)
OPTION(UnlimiterCabinNeonFix, "Cabin Neon Fix", unlimiter::FixesSection, unlimiter::CabinNeonFixKey)
OPTION(UnlimiterFngFix, "FNG Fix", unlimiter::FixesSection, unlimiter::FngFixKey)

}}
