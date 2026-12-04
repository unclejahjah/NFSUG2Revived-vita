// Extra Options' settings, shared by the game and the launcher. Its patches: applyPatches (src/ug2/mods_runtime.cpp),
// src/ug2/native/exopts*.cpp, MOD_SWITCHES (tools/recompiler/games/ug2.py).

#include "extra_options.h"
#include "../setting.h"

namespace ug2 { namespace modreq {

// ExtraOptions 5.1.0.1340: code defaults from Init() (checked against the release ASI), shipped values from its ini,
// vanilla values from SPEED2.EXE (docs/extra-options.md)
#define OPTION(id, name, section, ...) \
    MOD_SETTING(Setting, id, exopts::Name, name, exopts::IniPath, section, __VA_ARGS__)

static const Kind B = Kind::Bool, I = Kind::Int, F = Kind::Float;

OPTION(LapMinimum, "Minimum Laps", "LapControllers", "Minimum", I, "0", "0", "", 0, 127)
OPTION(LapMaximum, "Maximum Laps", "LapControllers", "Maximum", I, "127", "127", "10", 0, 127)
OPTION(DriftMaximumMultiplier, "Maximum Drift Multiplier", "Drift", "MaximumMultiplier", I, "5", "5", "", 1, 9)
OPTION(DriftPlusSign, "Drift Plus Sign", "Drift", "PlusSign", B, "0", "0", "0")
OPTION(DriftShowWithoutMultiplying, "Drift Points as AxB", "Drift", "ShowWithoutMultiplying", B, "0", "0", "0")
OPTION(DriftHideNiftyMessages, "Hide Drift Messages", "Drift", "HideNiftyDriftMessages", B, "0", "0", "0")
OPTION(ShowOutrun, "Outrun in Quick Race", "Menu", "ShowOutrun", B, "1", "0", "0")
OPTION(ShowSubs, "Subtitles", "Menu", "ShowSubs", B, "1", "0", "0")
OPTION(ShowSpecialVinyls, "Special Vinyls", "Menu", "ShowSpecialVinyls", B, "1", "1", "0")
OPTION(AnyTrackInAnyRaceMode, "Any Track in Any Mode", "Menu", "AnyTrackInAnyRaceMode", B, "1", "0", "0")
OPTION(FreeRunTrackSelect, "Free Run Track Select", "Menu", "FreeRunTrackSelect", B, "1", "1", "0")
OPTION(OutrunTrackSelect, "Outrun Track Select", "Menu", "OutrunTrackSelect", B, "1", "1", "0")
OPTION(EnableHiddenCameraModes, "Hidden Camera Modes", "Gameplay", "EnableHiddenCameraModes", B, "1", "0", "0")
OPTION(RemoveRaceBarriers, "Remove Race Barriers", "Gameplay", "RemoveRaceBarriers", B, "0", "0", "0")
OPTION(RemoveLockedAreaBarriers, "Remove Locked Area Barriers", "Gameplay", "RemoveLockedAreaBarriers", B, "1", "0", "0")
OPTION(ShowPercentOn1LapRaces, "Percent on 1-Lap Races", "Gameplay", "ShowPercentOn1LapRaces", B, "0", "1", "0")
OPTION(StartingCash, "Starting Cash", "Gameplay", "StartingCash", I, "0", "0", "", 0, 9999000, 1000)
OPTION(UnlockAllThings, "Unlock All Things", "Gameplay", "UnlockAllThings", B, "1", "0", "0")
OPTION(NeonBrightness, "Neon Brightness", "Gameplay", "NeonBrightness", F, "1", "1", "1", 0, 10, 0.05)

}}
