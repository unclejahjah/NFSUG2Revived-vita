// The Mods tab's registry: each mod's ini keys and the features the port supports, read through mINI.

#include "mods_registry.h"
#include "exopts.h"
#include "novisrep.h"
#define MINI_CASE_SENSITIVE
#include "mini/ini.h"
#include <platform/settings.h>
#include <platform/textfile.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

namespace ug2 { namespace mods {

namespace
{

#ifdef DEV_SETTINGS
const char* const BayviewName = "'Bayview's Best' Car Pack";
const char* const BayviewIni = "scripts/NFSU2VitaBayviewsBest.ini";
#define Bayview "Bayview's_Best_Car_Pack_v2.0.1/MODCARS/"

// One car of the pack: on when its six files are there; the game never reads it.
class BayviewCar : public modreq::Setting
{
public:
    BayviewCar(const char* name, const char* car) : Setting(BayviewName, name, BayviewIni, "Cars", car)
    {
        codeDefault = "0";
        shipped = "0";
    }

    bool requirementsMet(const std::string& gameFolder) const override
    {
        for (const std::string& file : files())
            if (!fileExists(gameFolder + "/" + file))
                return false;
        return true;
    }

    std::string requirementsString(const std::string&) const override
    {
        const std::string car = key;
        return "CARS/" + car + "/{GEOMETRY,TEXTURES,VINYLS,PARTS_ANIMATIONS}.BIN, scripts/CarSoundData/CarTypeMapping/" +
               car + ".ini and scripts/UnlimiterData/" + car + ".ini must be in the game folder";
    }

private:
    std::vector<std::string> files() const
    {
        const std::string car = key;
        return { "CARS/" + car + "/GEOMETRY.BIN", "CARS/" + car + "/TEXTURES.BIN", "CARS/" + car + "/VINYLS.BIN",
                 "CARS/" + car + "/PARTS_ANIMATIONS.BIN", "scripts/CarSoundData/CarTypeMapping/" + car + ".ini",
                 "scripts/UnlimiterData/" + car + ".ini" };
    }
};

const BayviewCar s_gs300("Lexus GS300", "GS300");
const BayviewCar s_civic("Honda Civic Si EG6", "CIVICEG");
const BayviewCar s_fx45("Infiniti FX45", "INFIFX45");
const BayviewCar s_corvette("Chevrolet Corvette C5", "CORVETTEC5");
#endif

Source s_sources[SourceCount] =
{
    {
        exopts::Name,
        exopts::Version,
        exopts::Author,
        exopts::IniPath,
        {
            { "Hotkeys", "AnyTrackInAnyMode", "36", false },
            { "Hotkeys", "Headlights", "71", false },
            { "Hotkeys", "FreezeCamera", "19", false },
            { "Hotkeys", "UnlockAllThings", "116", false },
            { "Hotkeys", "AutoDrive", "117", false },
            { "Hotkeys", "EnableSaveLoadHotPos", "0", false },
            { "LapControllers", "Minimum", "0", true },
            { "LapControllers", "Maximum", "127", true },
            { "LapControllers", "KOEnabled", "5", false },
            { "OpponentControllers", "Minimum", "0", false },
            { "OpponentControllers", "Maximum", "5", false },
            { "OpponentControllers", "KOEnabled", "5", false },
            { "OpponentControllers", "MaximumLANPlayers", "6", false },
            { "Drift", "MaximumMultiplier", "5", true },
            { "Drift", "PlusSign", "0", true },
            { "Drift", "ShowWithoutMultiplying", "0", true },
            { "Drift", "HideNiftyDriftMessages", "0", true },
            { "Menu", "ShowOutrun", "0", true },
            { "Menu", "ShowMoreRaceOptions", "1", false },
            { "Menu", "ShowOnline", "1", false },
            { "Menu", "ShowSubs", "0", true },
            { "Menu", "ShowSpecialVinyls", "1", true },
            { "Menu", "ShowDebugCarCustomize", "0", false },
            { "Menu", "ShowDebugEventID", "0", false },
            { "Menu", "AnyTrackInAnyRaceMode", "0", true },
            { "Menu", "FreeRunTrackSelect", "1", true },
            { "Menu", "OutrunTrackSelect", "1", true },
            { "Menu", "SplashScreenTimeLimit", "30", false },
            { "Menu", "ShowcaseCamInfiniteYRotation", "0", false },
            { "Menu", "AllowLongerProfileNames", "1", false },
            { "Menu", "DisableTakeover", "0", false },
            { "Gameplay", "EnableHiddenCameraModes", "0", true },
            { "Gameplay", "EnableDebugCamera", "0", false },
            { "Gameplay", "GameSpeed", "1", false },
            { "Gameplay", "WorldAnimationSpeed", "45", false },
            { "Gameplay", "HeadlightsMode", "2", false },
            { "Gameplay", "LowBeamBrightness", "0.75", false },
            { "Gameplay", "HighBeamBrightness", "1", false },
            { "Gameplay", "RemoveRaceBarriers", "0", true },
            { "Gameplay", "RemoveLockedAreaBarriers", "0", true },
            { "Gameplay", "ShowPercentOn1LapRaces", "1", true },
            { "Gameplay", "GameRegion", "0", false },
            { "Gameplay", "StartingCash", "0", true },
            { "Gameplay", "UnlockRegionalCars", "1", true },
            { "Gameplay", "UnlockAllThings", "0", true },
            { "Gameplay", "NeonBrightness", "1", true },
            { "Gameplay", "NosTrailRepeatCount", "8", false },
            { "Weather", "AlwaysRain", "0", false },
            { "Weather", "GeneralRainAmount", "1", false },
            { "Weather", "RoadReflectionAmount", "1", false },
            { "Weather", "RainSize", "0.03", false },
            { "Weather", "RainIntensity", "0.7", false },
            { "Weather", "RainCrossing", "0.02", false },
            { "Weather", "RainSpeed", "0.03", false },
            { "Weather", "RainGravity", "0.35", false },
            { "Fixes", "DisappearingWheelsFix", "1", false },
            { "Fixes", "ExperimentalSplitScreenFix", "0", false },
            { "Fixes", "DamageFix", "1", false },
            { "Fixes", "MegalowPartsFix", "1", false },
            { "Misc", "WindowedMode", "0", false },
            { "Misc", "SkipMovies", "0", false },
            { "Misc", "EnableSound", "1", false },
            { "Misc", "EnableMusic", "1", false },
            { "Misc", "AllowMultipleInstances", "0", false },
        },
        {   // ExtraOptions 5.1.0.1340 [Gameplay] UnlockRegionalCars: the EU cars of "Regional US and EU Cars REUP"
            "EU Car Content",
            "",
            "MediaFire, via nfsmods.xyz",
            {
                {
                    "https://www.mediafire.com/file/ayagoftrnkmuzrn/Regional_US_and_EU_Cars.zip/file",
                    "https://download#.mediafire.com/*/ayagoftrnkmuzrn/*",
                    "Regional_US_and_EU_Cars.zip",
                    73056710, "3af185903b45cff153eb4ee7f333d50e9b122128082d54ae0597ee6ca28cb6e4",
                    {
                        { "CARS/CORSA/GEOMETRY.BIN", "CARS/CORSA/GEOMETRY.BIN", 7730192 },
                        { "CARS/CORSA/TEXTURES.BIN", "CARS/CORSA/TEXTURES.BIN", 752384 },
                        { "CARS/CORSA/VINYLS.BIN", "CARS/CORSA/VINYLS.BIN", 14542016 },
                        { "CARS/CORSA/PARTS_ANIMATIONS.bin", "CARS/CORSA/PARTS_ANIMATIONS.bin", 32608 },
                        { "CARS/PEUGOT106/GEOMETRY.BIN", "CARS/PEUGOT106/GEOMETRY.BIN", 7456896 },
                        { "CARS/PEUGOT106/TEXTURES.BIN", "CARS/PEUGOT106/TEXTURES.BIN", 848128 },
                        { "CARS/PEUGOT106/VINYLS.BIN", "CARS/PEUGOT106/VINYLS.BIN", 14280896 },
                        { "CARS/PEUGOT106/PARTS_ANIMATIONS.bin", "CARS/PEUGOT106/PARTS_ANIMATIONS.bin", 32704 },
                    },
                },
            },
        },
    },
    {   // https://nfsmods.xyz/mod/2773, v1.1: no ini of its own, the port keeps the switch in novisrep::IniPath
        novisrep::Name,
        novisrep::Version,
        novisrep::Author,
        novisrep::IniPath,
        {
            { novisrep::Section, novisrep::Key, "1", true },    // NFSU/NFSU2 Visual Reputation Remover 1.1 [NFSU2] RemoveVisualRep
        },
        {},
    },
#ifdef DEV_SETTINGS
    {   // https://nfsmods.xyz/mod/5196, v2.0.1: no ini of its own, the port keeps the switches in BayviewIni
        BayviewName,
        "2.0.1",
        "moses",
        BayviewIni,
        {
            { "Cars", "GS300", "0", true },
            { "Cars", "CIVICEG", "0", true },
            { "Cars", "INFIFX45", "0", true },
            { "Cars", "CORVETTEC5", "0", true },
        },
        {
            "",
            "moses",
            "MediaFire, via nfsmods.xyz",
            {
                {
                    "https://www.mediafire.com/file/iqhv5jt6bao263n/Bayview%2527s_Best_Car_Pack_v2.0.1.zip/file",
                    "https://download#.mediafire.com/*/iqhv5jt6bao263n/*",
                    "Bayview's_Best_Car_Pack_v2.0.1.zip",
                    72213412, "07b7242fb69e0804c71b55a083d710844527989c4fd252363fb27e301e009724",
                    {
                        { Bayview "GS300/GS300/GEOMETRY.BIN", "CARS/GS300/GEOMETRY.BIN", 8030252 },
                        { Bayview "GS300/GS300/TEXTURES.BIN", "CARS/GS300/TEXTURES.BIN", 374336 },
                        { Bayview "GS300/GS300/VINYLS.BIN", "CARS/GS300/VINYLS.BIN", 16193664 },
                        { Bayview "GS300/GS300/PARTS_ANIMATIONS.bin", "CARS/GS300/PARTS_ANIMATIONS.BIN", 38352 },
                        { Bayview "GS300/CarSoundData/CarTypeMapping/GS300.ini", "scripts/CarSoundData/CarTypeMapping/GS300.ini", 38 },
                        { Bayview "GS300/UnlimiterData/GS300.ini", "scripts/UnlimiterData/GS300.ini", 4051 },
                        { Bayview "CIVICEG/CIVICEG/GEOMETRY.BIN", "CARS/CIVICEG/GEOMETRY.BIN", 6286908 },
                        { Bayview "CIVICEG/CIVICEG/TEXTURES.BIN", "CARS/CIVICEG/TEXTURES.BIN", 643456 },
                        { Bayview "CIVICEG/CIVICEG/VINYLS.BIN", "CARS/CIVICEG/VINYLS.BIN", 14964032 },
                        { Bayview "CIVICEG/CIVICEG/PARTS_ANIMATIONS.bin", "CARS/CIVICEG/PARTS_ANIMATIONS.BIN", 32624 },
                        { Bayview "CIVICEG/CarSoundData/CarTypeMapping/CIVICEG.ini", "scripts/CarSoundData/CarTypeMapping/CIVICEG.ini", 37 },
                        { Bayview "CIVICEG/UnlimiterData/CIVICEG.ini", "scripts/UnlimiterData/CIVICEG.ini", 4051 },
                        { Bayview "FX45/INFIFX45/GEOMETRY.BIN", "CARS/INFIFX45/GEOMETRY.BIN", 2834384 },
                        { Bayview "FX45/INFIFX45/TEXTURES.BIN", "CARS/INFIFX45/TEXTURES.BIN", 442240 },
                        { Bayview "FX45/INFIFX45/VINYLS.BIN", "CARS/INFIFX45/VINYLS.BIN", 14445632 },
                        { Bayview "FX45/INFIFX45/PARTS_ANIMATIONS.bin", "CARS/INFIFX45/PARTS_ANIMATIONS.BIN", 19488 },
                        { Bayview "FX45/CarSoundData/CarTypeMapping/INFIFX45.ini", "scripts/CarSoundData/CarTypeMapping/INFIFX45.ini", 38 },
                        { Bayview "FX45/UnlimiterData/INFIFX45.ini", "scripts/UnlimiterData/INFIFX45.ini", 4051 },
                        { Bayview "CORVETTEC5/CORVETTEC5/GEOMETRY.BIN", "CARS/CORVETTEC5/GEOMETRY.BIN", 8857840 },
                        { Bayview "CORVETTEC5/CORVETTEC5/TEXTURES.BIN", "CARS/CORVETTEC5/TEXTURES.BIN", 700672 },
                        { Bayview "CORVETTEC5/CORVETTEC5/VINYLS.BIN", "CARS/CORVETTEC5/VINYLS.BIN", 15962752 },
                        { Bayview "CORVETTEC5/CORVETTEC5/PARTS_ANIMATIONS.bin", "CARS/CORVETTEC5/PARTS_ANIMATIONS.BIN", 32608 },
                        { Bayview "CORVETTEC5/scripts/CarSoundData/CarTypeMapping/CORVETTEC5.ini", "scripts/CarSoundData/CarTypeMapping/CORVETTEC5.ini", 38 },
                        { Bayview "CORVETTEC5/UnlimiterData/CORVETTEC5.ini", "scripts/UnlimiterData/CORVETTEC5.ini", 4278 },
                    },
                },
            },
        },
    },
#endif
};

#ifdef DEV_SETTINGS
#undef Bayview
const char* const BayviewDescription = "This pack currently has the following cars: Lexus GS300, Honda Civic Si (EG6), "
                                       "Infiniti FX45 [SUV], Chevrolet Corvette (C5). All of the cars in this mod are "
                                       "hand modelled by me";
const char* const BayviewNote = "Experiment: tests the download only; the cars do not appear in the game yet.";
const char* const BayviewComment = "1 when the car's files are installed";
#endif


#define EXOPTS(id, description, comment, overlap) { ExtraOptions, modreq::id, description, comment, { overlap } }

// ExtraOptions 5.1.0.1340: descriptions from its readme, comments ours
const Mod s_mods[Count] =
{
    {   // ExtraOptions 5.1.0.1340 [Gameplay] UnlockRegionalCars
        ExtraOptions,
        modreq::EuCarContent,
        "You can drive Peugeout 106 & Vauxhall Corsa in your NTSC game. Same deal with Acura RSX & Honda Civic in your "
        "PAL game. They will be available at Customize Menu and Career Car Lot. They also appear as AI opponents.",
        "1 lists the Corsa and the Peugeot 106 in the US game, 0 keeps them out",
        { "eu_content" },
    },
    // ExtraOptions 5.1.0.1340 [LapControllers] Minimum, Maximum
    EXOPTS(LapMinimum, "You can have from 0 (which makes the race unlimited) to 127 (Really long races) laps.",
           "fewest laps in Quick Race and LAN options, 0 to 127", "lap_minimum"),
    EXOPTS(LapMaximum, "You can have from 0 (which makes the race unlimited) to 127 (Really long races) laps.",
           "most laps in Quick Race and LAN options, 0 to 127", "lap_maximum"),
    // ExtraOptions 5.1.0.1340 [Drift] MaximumMultiplier, PlusSign, ShowWithoutMultiplying, HideNiftyDriftMessages
    EXOPTS(DriftMaximumMultiplier, "The default value was x5. You can boost it up to x9, or use x1 for more "
           "challenging drift races. Now with this hack, static drift scores in Heights Drift races are multiplied with "
           "Multiplier/5 (1.8 for x9) to balance them with you.", "highest drift multiplier, 1 to 9", "drift_multiplier"),
    EXOPTS(DriftPlusSign, "You can also tweak how your score will look like. Add a + before it, or show it without "
           "multiplying.", "1 shows a + before the drift points", "drift_plus_sign"),
    EXOPTS(DriftShowWithoutMultiplying, "You can also tweak how your score will look like. Add a + before it, or show "
           "it without multiplying.", "1 shows drift points as 500x3", "drift_points_axb"),
    EXOPTS(DriftHideNiftyMessages, "You can now get rid of \"Good Drift!\", \"Perfect Drift!\", etc. messages while "
           "drifting! You are always the drift king, tho.", "1 hides Good Drift! and the like", "drift_messages"),
    // ExtraOptions 5.1.0.1340 [Menu] ShowOutrun, ShowSubs, ShowSpecialVinyls, AnyTrackInAnyRaceMode
    EXOPTS(ShowOutrun, "Your 1vs1 game mode from Career and LAN is now available in Quick Race. But with some issues: "
           "Screen will stay black, it isn't even split. And you control 2 cars at the same time.",
           "1 adds Outrun to the Quick Race modes", "quick_race_outrun"),
    EXOPTS(ShowSubs, "You want to know what they talk about, but you can't understand what do they say? This is for "
           "you! Some subtitles are buggy, because of their cut strings.", "1 shows English subtitles", "subtitles"),
    EXOPTS(ShowSpecialVinyls, "Debug vinyl and sponsor vinyls; just go install them from the Vinyls menu. Some vinyls "
           "don't work for some cars.", "1 adds the special vinyl category", "special_vinyls"),
    EXOPTS(AnyTrackInAnyRaceMode, "Drift in your favourite track, or make a free roam Drag! This option will also add "
           "hidden tracks in menus. This will make the list too long. After some races, icons won't scroll. But you "
           "can select a race safely. If you select a Sprint Drift (Heights Drifts) for another game mode, your game "
           "will crash when you finish the race.", "1 lists every track in every race mode", "any_track"),
    // ExtraOptions 5.1.0.1340 [Menu] FreeRunTrackSelect, OutrunTrackSelect
    EXOPTS(FreeRunTrackSelect, "They have a very long list! Just try it.", "1 lets Free Run pick its track", "free_run_track_select"),
    EXOPTS(OutrunTrackSelect, "They have a very long list! Just try it. No more random tracks for Outrun game mode!",
           "1 lets Outrun pick its track", "outrun_track_select"),
    // ExtraOptions 5.1.0.1340 [Gameplay] EnableHiddenCameraModes, RemoveRaceBarriers, RemoveLockedAreaBarriers
    EXOPTS(EnableHiddenCameraModes, "Birds eye free roam? Yeah, it's here! Unused Driver Camera is here, too!",
           "1 adds the hidden camera modes", "camera_modes"),
    EXOPTS(RemoveRaceBarriers, "Locked area barriers or route indicators, remove if you don't want them! This hack "
           "will be disabled for Drift, StreetX and URL tracks to fix invisible walls bug.",
           "1 removes the race route barriers", "race_barriers"),
    EXOPTS(RemoveLockedAreaBarriers, "Locked area barriers or route indicators, remove if you don't want them!",
           "1 removes the locked area barriers", "locked_area_barriers"),
    // ExtraOptions 5.1.0.1340 [Gameplay] ShowPercentOn1LapRaces, StartingCash, UnlockAllThings
    EXOPTS(ShowPercentOn1LapRaces, "No more LAPS 1/1! You'll see % progress on 1-lap races now.",
           "1 shows the % progress on 1-lap races", "lap_percent"),
    EXOPTS(StartingCash, "Start with a specified amount of cash. Get rich easily from the start!",
           "cash of a new career", "starting_cash"),
    EXOPTS(UnlockAllThings, "This will unlock everything in game. Like a season pass, but it's for FREE!",
           "1 unlocks everything", "unlock_all"),
    // ExtraOptions 5.1.0.1340 [Gameplay] NeonBrightness
    EXOPTS(NeonBrightness, "Are that neons too bright for you? You can dim them.", "under-car neon brightness", "neon_brightness"),
    {   // NFSU/NFSU2 Visual Reputation Remover 1.1 [NFSU2] RemoveVisualRep
        NoVisualRep,
        modreq::VisualRepRemover,
        "The Visual Rating system in NFSU2 only interacts with the availability of DVD Covers. Therefore this patch fixes "
        "the rating at values good enough to acquire the covers for each game stage, as such, you receive SMS about cover "
        "opportunities at the beginning of each stage. Stage 0, 1, 2, 3 and 4 are fixed with 0, 1, 3, 5.5 and 8 stars "
        "respectively. Stage 5 onwards are fixed with 10 stars. Visual Rating Meter is removed from the customization menu.",
        "1 fixes the visual rating by game stage and removes its meter, 0 keeps the game's",
        { "visual_rating" },
    },
#ifdef DEV_SETTINGS
    { BayviewsBest, modreq::SettingCount, BayviewDescription, BayviewComment, { "bayview_cars" }, &s_gs300, BayviewNote },
    { BayviewsBest, modreq::SettingCount, BayviewDescription, BayviewComment, { "bayview_cars" }, &s_civic, BayviewNote },
    { BayviewsBest, modreq::SettingCount, BayviewDescription, BayviewComment, { "bayview_cars" }, &s_fx45, BayviewNote },
    { BayviewsBest, modreq::SettingCount, BayviewDescription, BayviewComment, { "bayview_cars" }, &s_corvette, BayviewNote },
#endif
};

#undef EXOPTS

}

std::string pathIn(const std::string& folder, const char* relative)
{
    return folder + "/" + relative;
}

bool fileExists(const std::string& file)
{
    struct stat info;
    return stat(file.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

namespace
{

void readValue(const std::string& file, const Mod& mod, State* s)
{
    std::string text, value;
    const pf::TextFile kind = pf::readTextFile(file.c_str(), &text);
    s->iniFound = kind != pf::TextFile::Missing;
    s->unreadable = kind == pf::TextFile::Unreadable;
    s->keyFound = kind == pf::TextFile::Readable && ini::get(file, def(mod).section, def(mod).key, &value);
    // ExtraOptions 5.1.0.1340 every key: deviation (user decision): missing is vanilla, not the code default
    s->value = s->keyFound ? modreq::parse(def(mod), value) : 0;
    s->on = s->keyFound && s->value != 0;
}

}

const Mod& get(Id id)
{
    return s_mods[id];
}

const Source& source(SourceId id)
{
    return s_sources[id];
}

void setDownload(SourceId id, const Download& download)
{
    s_sources[id].download = download;
}

std::string Archive::fileName() const
{
    if (!name.empty())
        return name;
    const size_t slash = url.rfind('/');
    return slash == std::string::npos ? url : url.substr(slash + 1);
}

uint64_t Download::archiveBytes() const
{
    uint64_t total = 0;
    for (const Archive& archive : archives)
        total += archive.bytes;
    return total;
}

uint64_t Download::installedBytes() const
{
    uint64_t total = 0;
    for (const Archive& archive : archives)
        for (const FileLocation& file : archive.files)
            total += file.bytes;
    return total;
}

size_t Download::fileCount() const
{
    size_t count = 0;
    for (const Archive& archive : archives)
        count += archive.files.size();
    return count;
}

bool Source::downloadable() const
{
    if (download.archives.empty())
        return false;
    for (const Archive& archive : download.archives)
        if (archive.url.empty() || archive.files.empty())
            return false;
    return true;
}

std::string fileName(const Source& source)
{
    const char* slash = strrchr(source.iniPath, '/');
    return slash ? slash + 1 : source.iniPath;
}

std::string heading(const Source& source)
{
    return std::string(source.mod) + " " + source.version + " by " + source.author;
}

const char* cfgOverlap(const Mod& mod)
{
    for (const char* key : mod.overlaps)
    {
        if (pf::findSetting(pf::canonicalKey(key)))
            return key;
    }
    return nullptr;
}

namespace ini
{

bool get(const std::string& file, const char* section, const char* key, std::string* value)
{
    mINI::INIStructure data;
    if (!mINI::INIFile(file).read(data) || !data.has(section) || !data.get(section).has(key))
        return false;
    *value = data.get(section).get(key);
    return true;
}


}

State state(const Mod& mod, const std::string& gameFolder)
{
    State s;
    readValue(pathIn(gameFolder, s_sources[mod.source].iniPath), mod, &s);
    s.met = def(mod).requirementsMet(gameFolder);
    s.requirements = def(mod).requirementsString(gameFolder);
    return s;
}

bool runs(const Mod& mod, const std::string& gameFolder)
{
    const State s = state(mod, gameFolder);
    return s.on && s.met;
}

}}
