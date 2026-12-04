// The Vita's settings for the game's own Options screens (options_menu.h; the screens are menu_entry.cpp): the
// settings of the browser version's Settings page that the Vita has, grouped as there, and their files.

#include "options_menu.h"
#include "exopts.h"
#include "novisrep.h"
#include <platform/cfgfile.h>
#include <platform/cloud_saves.h>
#include <platform/config.h>
#include <platform/log.h>
#include <platform/settings.h>
#ifdef __vita__
#include <psp2/appmgr.h>
#endif
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <strings.h>
#include <vector>

// src/lib/winapi/revived/revived_link.cpp: Social's "Add friend by name"
void revived_friend_ask(const std::string& name);
std::string revived_friend_status(unsigned* version);
// src/lib/winapi/revived/roam/stance_vita.c: the stance read from the .ini again at the next car drawn
extern "C" void stance_reload(void);
extern "C" void plates_reload(void);
extern "C" void roam_host_opt_set(const char* key, const char* value);   // roam_vita.cpp: an .ini row read live
extern "C" int stance_menu_get(const char* key, char* out, int n);
extern "C" void stance_menu_set(const char* key, const char* value);
// quick chat's library (the numbers are nfsu2.xyz's wire numbers), its categories and the groups' names
#include "../lib/winapi/revived/roam/phrases.h"

namespace ug2 { namespace options {

namespace
{

// ---- The settings ---------------------------------------------------------------------------------------------------

// NeedForSpeedUnderground2.cfg, scripts/NFSU2FreeRoam.ini's [FreeRoam], Extra Options' [Gameplay], or the Car Shop's
// Stance page's car (stance_vita.c's stance_menu_*: kept per car in the profile's MODPARTS.DAT when the page closes)
// Extra: Extra Options' settings file; its keys are "Section.Key" (a bare key is in [Gameplay]); a value of "" means
// the key's line is removed, which leaves the game vanilla for it (as the start-up screen's Mods tab writes it).
// Rep: the Visual Reputation Remover's own file (scripts/NFSU2VitaNoVisualRep.ini, [NFSU2]).
// Chat: Social's quick chat rows for one group at a time (chatValue, chatCycle): they show and change the .ini's
// QuickChatPhrases and QuickChatGroups, kept on the hidden page QuickChatData.
enum Store { Cfg, Ini, Extra, Car, Rep, Chat };
// Action: a row that does something (the cloud saves'). Heading: a group's name inside a page, a row that sets nothing.
enum Kind { Choice, Text, Secret, Action, Heading };

struct Option
{
    const char* value;              // as written to the file
    const char* name;               // as shown
};

struct Item
{
    const char*     label;
    Store           store;
    const char*     key;
    Kind            kind;
    const Option*   options;        // Choice
    int             optionCount;
    const char*     def;            // the value with no line in the file
    int             maxLength;      // Text
    const char*     empty;          // Text: what an empty value means
    const char*     help;
};

#define OPTIONS(a) a, int(sizeof(a) / sizeof(a[0]))

const Option OnOff[] = { { "on", "On" }, { "off", "Off" } };
const Option IniOnOff[] = { { "1", "On" }, { "0", "Off" } };
const Option HoodOff[] = { { "0", "Fitted" }, { "1", "Removed" } };
const Option RideHeights[] = { { "-100", "-100 mm (lower)" }, { "-90", "-90 mm (lower)" }, { "-80", "-80 mm (lower)" },
                               { "-70", "-70 mm (lower)" }, { "-60", "-60 mm (lower)" }, { "-50", "-50 mm (lower)" },
                               { "-40", "-40 mm (lower)" }, { "-30", "-30 mm (lower)" }, { "-20", "-20 mm (lower)" },
                               { "-10", "-10 mm (lower)" }, { "0", "0 mm (the car's own)" }, { "10", "+10 mm" },
                               { "20", "+20 mm" }, { "30", "+30 mm" }, { "40", "+40 mm" }, { "50", "+50 mm" },
                               { "60", "+60 mm" } };
const Option VisualRep[] = { { "0", "Shown" }, { "1", "Removed" } };
const Option Network[] = { { "revived", "On" }, { "direct", "Local Wi-Fi only" }, { "off", "Off" } };
const Option Movies[] = { { "vp6preferred", "Converted, else VP6" }, { "vp6only", "VP6 only" } };
const Option Core3Tasks[] = { { "helpers", "Helper threads" }, { "jobs", "Job workers" } };
const Option TextureCache[] = { { "0", "0 MB" }, { "12", "12 MB" }, { "24", "24 MB" }, { "32", "32 MB" },
                                { "48", "48 MB" }, { "64", "64 MB" } };
const Option TextureHeap[] = { { "0", "No cap" }, { "128", "128 MB" }, { "192", "192 MB" }, { "256", "256 MB" },
                               { "384", "384 MB" }, { "512", "512 MB" } };
const Option BlockMs[] = { { "10", "10 ms" }, { "20", "20 ms" }, { "30", "30 ms" }, { "40", "40 ms" } };
const Option Collide[] = { { "0", "Ghost cars" }, { "1", "Solid cars" }, { "none", "Ghost everything" } };
const Option MaxPlayers[] = { { "2", "2" }, { "4", "4" }, { "6", "6" }, { "8", "8" }, { "12", "12" }, { "16", "16" },
                              { "24", "24" }, { "33", "33" } };
const Option MaxCars[] = { { "0", "0" }, { "1", "1" }, { "2", "2" }, { "3", "3" }, { "4", "4" }, { "5", "5" } };
const Option Rate[] = { { "", "Default (20)" }, { "10", "10 a second" }, { "15", "15 a second" }, { "20", "20 a second" },
                        { "25", "25 a second" }, { "30", "30 a second" } };
const Option Delay[] = { { "", "Default (100 ms)" }, { "0", "0 ms" }, { "50", "50 ms" }, { "100", "100 ms" },
                         { "150", "150 ms" }, { "200", "200 ms" }, { "300", "300 ms" } };
const Option Extrap[] = { { "", "Default (250 ms)" }, { "0", "0 ms" }, { "100", "100 ms" }, { "250", "250 ms" },
                          { "500", "500 ms" }, { "1000", "1000 ms" } };
const Option CameraSpeed[] = { { "1", "1" }, { "2", "2" }, { "3", "3" }, { "4", "4" }, { "5", "5" },
                               { "6", "6" }, { "7", "7" }, { "8", "8" }, { "9", "9" }, { "10", "10" } };
const Option FreeLookSpeed[] = { { "90", "Slow" }, { "135", "Steady" }, { "180", "Normal" }, { "270", "Quick" },
                                 { "360", "Fast" }, { "540", "Fastest" }, { "0", "Instant" } };
const Option Steering[] = { { "analog", "Analog" }, { "digital", "Digital" } };
const Option SkipIntro[] = { { "off", "Off" }, { "logos", "Logos" }, { "opening", "Logos and opening" } };
const Option FrameRate[] = { { "30", "30 fps" }, { "0", "Unlocked" } };
const Option LodPixels[] = { { "0", "Off" }, { "64", "64 px" }, { "128", "128 px" }, { "192", "192 px" },
                             { "256", "256 px" } };
const Option MinPixels[] = { { "0", "Off" }, { "4", "4 px" }, { "8", "8 px" }, { "12", "12 px" }, { "16", "16 px" }, { "32", "32 px" }, { "48", "48 px" },
                             { "64", "64 px" } };
const Option MixRate[] = { { "0", "Game's own" }, { "44100", "44100 Hz" }, { "32000", "32000 Hz" },
                           { "22050", "22050 Hz" } };
const Option Silence[] = { { "-60", "-60 dB" }, { "-50", "-50 dB" }, { "-40", "-40 dB" }, { "off", "Off" } };
const Option DeadZone[] = { { "0", "0%" }, { "10", "10%" }, { "20", "20%" }, { "30", "30%" }, { "40", "40%" },
                            { "50", "50%" } };

// The cloud saves (nfsu2.xyz keeps them under the passphrase of Multiplayer's Passphrase). The value of the row last
// used is how it went.
const Item Saves[] = {
    { "Sync with the cloud", Cfg, "sync", Action, nullptr, 0, "", 0, nullptr,
      "Sends the saves here when they are newer and takes the cloud's when those are, as the browser does. When both "
      "changed it asks you to pick Upload or Download." },
    { "Upload saves", Cfg, "upload", Action, nullptr, 0, "", 0, nullptr,
      "The saves here replace the cloud's. The server keeps its copy of an earlier day." },
    { "Download saves", Cfg, "download", Action, nullptr, 0, "", 0, nullptr,
      "The cloud's saves replace the ones here. The saves here are kept first in save_backups, the last five." },
};

// Your cars' stances, as nfsu2.xyz's Stance mod sets them (src/lib/winapi/revived/roam/stance_vita.c): each car its own,
// seen by the players near you; theirs show on their cars. Only the look changes.
// (half degrees and 5 mm steps, as the Car Shop's Stance page moves them: stance_vita.c takes tenths of a degree)
const Option Cambers[] = { { "0", "0 degrees" }, { "0.5", "0.5 degrees" }, { "1", "1 degree" },
                           { "1.5", "1.5 degrees" }, { "2", "2 degrees" }, { "2.5", "2.5 degrees" },
                           { "3", "3 degrees" }, { "3.5", "3.5 degrees" }, { "4", "4 degrees" },
                           { "4.5", "4.5 degrees" }, { "5", "5 degrees" }, { "5.5", "5.5 degrees" },
                           { "6", "6 degrees" }, { "6.5", "6.5 degrees" }, { "7", "7 degrees" },
                           { "7.5", "7.5 degrees" }, { "8", "8 degrees" }, { "8.5", "8.5 degrees" },
                           { "9", "9 degrees" }, { "9.5", "9.5 degrees" }, { "10", "10 degrees" },
                           { "10.5", "10.5 degrees" }, { "11", "11 degrees" }, { "11.5", "11.5 degrees" },
                           { "12", "12 degrees" }, { "12.5", "12.5 degrees" }, { "13", "13 degrees" },
                           { "13.5", "13.5 degrees" }, { "14", "14 degrees" }, { "14.5", "14.5 degrees" },
                           { "15", "15 degrees" } };
const Option Offsets[] = { { "-40", "-40 mm (in)" }, { "-35", "-35 mm (in)" }, { "-30", "-30 mm (in)" },
                           { "-25", "-25 mm (in)" }, { "-20", "-20 mm (in)" }, { "-15", "-15 mm (in)" },
                           { "-10", "-10 mm (in)" }, { "-5", "-5 mm (in)" }, { "0", "0 mm" }, { "5", "+5 mm" },
                           { "10", "+10 mm" }, { "15", "+15 mm" }, { "20", "+20 mm" }, { "25", "+25 mm" },
                           { "30", "+30 mm" }, { "35", "+35 mm" }, { "40", "+40 mm" }, { "45", "+45 mm" },
                           { "50", "+50 mm" }, { "55", "+55 mm" }, { "60", "+60 mm" }, { "65", "+65 mm" },
                           { "70", "+70 mm" }, { "75", "+75 mm" }, { "80", "+80 mm" } };
const Option TireWidths[] = { { "80", "80 %" }, { "85", "85 %" }, { "90", "90 %" }, { "95", "95 %" },
                              { "100", "100 % (the car's own)" }, { "105", "105 %" }, { "110", "110 %" },
                              { "115", "115 %" }, { "120", "120 %" }, { "125", "125 %" }, { "130", "130 %" } };

const Item Mods[] = {
    { "NFSU2 Revived", Cfg, "network", Choice, OPTIONS(Network), "revived", 0, nullptr,
      "The game's LAN and Online menus through nfsu2.xyz, with the players in the browser. Local Wi-Fi only: LAN "
      "races with PCs on your network, Online through the Online server. Off: the game stays offline." },
    { "Free roam", Ini, "Enable", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Meet other players in the city (NFSU2 Revived's free-roam mod, scripts/NFSU2FreeRoam.ini)." },
    { "EU Car Content", Extra, "UnlockRegionalCars", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Drive the Peugeot 106 and Vauxhall Corsa in the US game (NFSU2 Extra Options). Needs their car folders." },
    { "Extra Options", Cfg, "", Heading, nullptr, 0, "", 0, nullptr, nullptr },
    { "Outrun in Quick Race", Extra, "Menu.ShowOutrun", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Outrun as a Quick Race type (Extra Options). Read at start-up." },
    { "Outrun track select", Extra, "Menu.OutrunTrackSelect", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Pick the track for an outrun in Quick Race (Extra Options)." },
    { "Subtitles", Extra, "Menu.ShowSubs", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "The Subtitles option in the game's Options (Extra Options)." },
    { "Special vinyls", Extra, "Menu.ShowSpecialVinyls", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "List the special vinyls in the vinyl shop (Extra Options)." },
    { "Remove race barriers", Extra, "Gameplay.RemoveRaceBarriers", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "No barriers closing the side roads in races (Extra Options). Read at start-up." },
    { "Remove locked-area barriers", Extra, "Gameplay.RemoveLockedAreaBarriers", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Drive into areas the career has not opened yet (Extra Options). Read at start-up." },
    { "Stance", Ini, "Stance", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Camber, offset and tire width per car (Stance Mod by Archie, as on nfsu2.xyz), set in Customize's Body Shop "
      "(Stance, after Rims). Only the look changes; players near you in free roam see it." },
    { "Show hidden races", Ini, "HiddenRaces", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "The career's 33 hidden races on the map like the others (Show Hidden Races Mod by MaxHwoy, as on nfsu2.xyz). "
      "Read at start-up." },
    { "GPS distance", Ini, "GpsDistance", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "The distance to your GPS destination under the GPS arrow, in your Speedometer Units (GPS Distance by "
      "roman01la, as on nfsu2.xyz). Read at start-up." },
};

// The Car Shop's Stance page (Customize, Body Shop, Stance after Rims: menu_entry.cpp): the stance of the car driven,
// shown on it behind the rows, and the Mods page's switch. Not one of Vita Settings' pages.
const Item StanceShop[] = {
    { "Stance", Ini, "Stance", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Your car's stance on or off. Moving any row below turns it on." },
    { "Front camber", Car, "FrontCamber", Choice, OPTIONS(Cambers), "0", 0, nullptr,
      "How far the front wheels' tops lean in." },
    { "Rear camber", Car, "RearCamber", Choice, OPTIONS(Cambers), "0", 0, nullptr,
      "How far the rear wheels' tops lean in." },
    { "Front offset", Car, "FrontOffset", Choice, OPTIONS(Offsets), "0", 0, nullptr,
      "How far the front wheels stand out from the body (in, below 0)." },
    { "Rear offset", Car, "RearOffset", Choice, OPTIONS(Offsets), "0", 0, nullptr,
      "How far the rear wheels stand out from the body (in, below 0)." },
    { "Tire width", Car, "TireWidth", Choice, OPTIONS(TireWidths), "100", 0, nullptr,
      "The tires' width, of the car's own." },
    // stance_vita.c's ride height and wing off (Jah 2026-12-02, as nfsu2.xyz's stance): this car's own, as the hood's
    { "Front ride height", Car, "RideHeight", Choice, OPTIONS(RideHeights), "0", 0, nullptr,
      "How low or high the front of the body sits over the wheels. Only the look changes; players near you in free "
      "roam see it." },
    { "Rear ride height", Car, "RideHeightRear", Choice, OPTIONS(RideHeights), "0", 0, nullptr,
      "How low or high the rear of the body sits over the wheels (apart from the front's: the body tilts). Only the "
      "look changes; players near you in free roam see it." },
    { "Wing", Car, "Wing", Choice, OPTIONS(HoodOff), "0", 0, nullptr,
      "Take this car's wing (spoiler) off. Players near you in free roam see it too. Your spoiler part stays yours." },
    // stance_vita.c's hood off: this car's own, whatever the Stance switch (Hoods in the Body Shop pick the part)
    { "Hood", Car, "Hood", Choice, OPTIONS(HoodOff), "0", 0, nullptr,
      "Take this car's hood off: the engine shows, in races, free roam and the menus. Players near you in free roam "
      "see it too. Your hood part stays yours." },
    // our license plate (plates_vita.c): one for every car, as nfsu2.xyz's; on your car at once, and friends see it
    { "License plate", Ini, "Plate", Text, nullptr, 0, "", 8, "The game's own",
      "Up to 8 letters and digits on your plate, the same on every car. Players near you in free roam see it." },
};

const Item Multiplayer[] = {
    { "Revived server", Cfg, "revived_server", Text, nullptr, 0, "nfsu2.xyz", 63, "nfsu2.xyz",
      "The NFSU2 Revived server to play on." },
    { "Player name", Cfg, "revived_name", Text, nullptr, 0, "", 24, "Vita user name",
      "The name the other players see on the Revived server. A claimed name needs its passphrase." },
    { "Passphrase", Cfg, "revived_passphrase", Secret, nullptr, 0, "", 128, nullptr,
      "The passphrase of your nfsu2.xyz cloud saves, to play under the name it claimed. It stays on the Vita: "
      "the server only gets a code made from it." },
    { "Online server", Cfg, "online_server", Text, nullptr, 0, "eahub.eu", 63, "eahub.eu",
      "Local Wi-Fi only: the community server the Online menu uses in place of EA's closed servers." },
};

const Option Worlds[] = { { "", "Main world" }, { "World 1", "World 1" }, { "World 2", "World 2" },
                          { "World 3", "World 3" }, { "World 4", "World 4 (no ghost cars)" } };

// Free roam's worlds: a world is a room, and only the players in the same one see each other. World 1 to 4 are
// rooms by a fixed name, so everyone who picks one meets there; the main world has no name. Both rows set Room.

// The flag before your name over your car (nfsu2.xyz's list, src/lib/winapi/revived/roam/flags.dat): the common
// ones here, any other by its code in the row under it.
const Option Flags[] = { { "", "None" }, { "gb", "United Kingdom" }, { "gb-eng", "England" }, { "gb-sct", "Scotland" },
                         { "gb-wls", "Wales" }, { "gb-nir", "Northern Ireland" }, { "ie", "Ireland" },
                         { "us", "United States" }, { "ca", "Canada" }, { "au", "Australia" }, { "nz", "New Zealand" },
                         { "de", "Germany" }, { "fr", "France" }, { "es", "Spain" }, { "it", "Italy" },
                         { "nl", "Netherlands" }, { "be", "Belgium" }, { "pt", "Portugal" }, { "pl", "Poland" },
                         { "cz", "Czechia" }, { "ro", "Romania" }, { "se", "Sweden" }, { "no", "Norway" },
                         { "dk", "Denmark" }, { "fi", "Finland" }, { "ru", "Russia" }, { "ua", "Ukraine" },
                         { "tr", "Turkey" }, { "br", "Brazil" }, { "mx", "Mexico" }, { "ar", "Argentina" },
                         { "jp", "Japan" }, { "kr", "South Korea" }, { "cn", "China" }, { "in", "India" },
                         { "ph", "Philippines" }, { "id", "Indonesia" }, { "za", "South Africa" } };

// Your horn in free roam (nfsu2.xyz's synthesised ones, src/lib/winapi/revived/roam/horn.c); off: none of yours
const Option Horns[] = { { "dual", "Dual tone" }, { "single", "Single tone" }, { "truck", "Truck air horn" },
                         { "train", "Train horn" }, { "klaxon", "Klaxon" }, { "cucaracha", "La Cucaracha" },
                         { "clown", "Clown horn" }, { "trombone", "Sad trombone" }, { "sputter", "Dying horn" },
                         { "off", "Off" } };

const Option HornButtons[] = { { "dpad_left", "D-pad Left" }, { "dpad_right", "D-pad Right" },
                               { "rear_l3", "Rear touch, lower left" }, { "rear_r3", "Rear touch, lower right" },
                               { "dpad_up", "D-pad Up" }, { "dpad_down", "D-pad Down" },
                               { "triangle", "Triangle" }, { "circle", "Circle" }, { "square", "Square" },
                               { "cross", "Cross" }, { "l", "L" }, { "r", "R" },
                               { "rear_l2", "Rear touch, upper left" }, { "rear_r2", "Rear touch, upper right" }, { "off", "Off" } };

const Option DriftButtons[] = { { "dpad_right", "D-pad Right" }, { "dpad_left", "D-pad Left" },
                                { "rear_r3", "Rear touch, lower right" }, { "rear_l3", "Rear touch, lower left" },
                                { "dpad_up", "D-pad Up" }, { "dpad_down", "D-pad Down" },
                                { "triangle", "Triangle" }, { "circle", "Circle" }, { "square", "Square" },
                                { "cross", "Cross" }, { "l", "L" }, { "r", "R" },
                                { "rear_l2", "Rear touch, upper left" }, { "rear_r2", "Rear touch, upper right" }, { "off", "Off" } };

const Option ChatButtons[] = { { "dpad_down", "Hold D-pad Down" }, { "dpad_up", "Hold D-pad Up" },
                               { "triangle", "Hold Triangle" }, { "select", "Select chords" },
                               { "dpad_left", "Hold D-pad Left" }, { "dpad_right", "Hold D-pad Right" },
                               { "circle", "Hold Circle" }, { "square", "Hold Square" }, { "cross", "Hold Cross" },
                               { "l", "Hold L" }, { "r", "Hold R" }, { "rear_l2", "Hold rear upper left" },
                               { "rear_r2", "Hold rear upper right" }, { "rear_l3", "Hold rear lower left" },
                               { "rear_r3", "Hold rear lower right" } };

// NFSU2 Extra Options 5.1.0.1340's settings (danos's Mods tab rows, src/ug2/mods_require.cpp): "" is Vanilla
const Option LapMins[] = { { "", "Vanilla" }, { "1", "1" }, { "2", "2" }, { "3", "3" }, { "5", "5" }, { "10", "10" } };
const Option LapMaxes[] = { { "10", "10 (the game's)" }, { "15", "15" }, { "20", "20" }, { "30", "30" }, { "50", "50" },
                            { "127", "127" }, { "0", "Unlimited" } };
const Option DriftMultipliers[] = { { "", "Vanilla (x5)" }, { "1", "x1" }, { "2", "x2" }, { "3", "x3" }, { "4", "x4" },
                                    { "5", "x5" }, { "6", "x6" }, { "7", "x7" }, { "8", "x8" }, { "9", "x9" } };
const Option StartingCash[] = { { "", "Vanilla" }, { "10000", "$10,000" }, { "50000", "$50,000" }, { "100000", "$100,000" },
                                { "250000", "$250,000" }, { "500000", "$500,000" }, { "1000000", "$1,000,000" },
                                { "9999000", "$9,999,000" } };
const Option NeonLevels[] = { { "1", "1.0 (the game's)" }, { "0", "Off" }, { "0.5", "0.5" }, { "1.5", "1.5" }, { "2", "2.0" },
                              { "3", "3.0" }, { "5", "5.0" } };

// Options > Controls > Customize's Hold/Press switch of a button (controlsshell.cpp)
const Option HoldPress[] = { { "hold", "Hold" }, { "press", "Press" } };
const Option ToggleHold[] = { { "toggle", "Toggle" }, { "hold", "Hold" } };

// Quick chat (Jah 2026-12-04: nfsu2.xyz's sixteen in four groups of four): Social shows one group at a time, picked
// on its Group row; its name and its four phrases (up, right, down, left) follow. The phrases' rows step through the
// whole library (phrases.h), category by category.
const Option ChatGroups[] = { { "0", "1 (Up)" }, { "1", "2 (Right)" }, { "2", "3 (Down)" }, { "3", "4 (Left)" } };
const Option ChatNone[] = { { "", "" } };
const char ChatDefaultPhrases[] = "0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,152";
const char ChatDefaultGroups[] = "hi,reply,drive,race";

// Social: friends, then crews just beneath, then quick chat, each under its heading row.
// (13 rows at most on a page: the game's options list draws no text past its 13th, 2026-11-26)
const Item Social[] = {
    { "Add friend by name", Ini, "AddFriend", Text, nullptr, 0, "", 24, "Type a name",
      "Send a friend request to a player by their claimed nfsu2.xyz name. Or meet them in free roam: touch front "
      "bumpers for 3 seconds. Needs your passphrase (Multiplayer)." },
    { "Crews", Cfg, "", Heading, nullptr, 0, "", 0, nullptr, nullptr },
    { "Crews", Ini, "Crew", Text, nullptr, 0, "", 120, "None",
      "Up to 4 crews, joined by commas. Players who share one see each other's names and map arrows in its colour." },
    { "Crew colours", Ini, "CrewColours", Text, nullptr, 0, "", 40, "Cyan, magenta, violet, red",
      "Each crew's colour in the order of Crews, 6 hex digits each, joined by commas (3cd2ff, ff4646)." },
    { "Quick chat", Cfg, "", Heading, nullptr, 0, "", 0, nullptr, nullptr },
    { "Quick chat", Ini, "QuickChat", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Say a set phrase to the players near you: press the quick chat button, a direction for a group, then a "
      "direction for its phrase. Theirs show after their names, in every player's own language on nfsu2.xyz." },
    { "Group", Chat, "group", Choice, OPTIONS(ChatGroups), "0", 0, nullptr,
      "The group of four phrases the rows below show and change: each opens on its direction in the quick chat menu." },
    { "Group name", Chat, "name", Choice, OPTIONS(ChatNone), "", 0, nullptr,
      "The group's name in the quick chat menu (one of nfsu2.xyz's phrase categories)." },
    { "Up", Chat, "0", Choice, OPTIONS(ChatNone), "", 0, nullptr,
      "The group's phrase on Up. Left and Right step through every phrase, category by category." },
    { "Right", Chat, "1", Choice, OPTIONS(ChatNone), "", 0, nullptr,
      "The group's phrase on Right. Left and Right step through every phrase, category by category." },
    { "Down", Chat, "2", Choice, OPTIONS(ChatNone), "", 0, nullptr,
      "The group's phrase on Down. Left and Right step through every phrase, category by category." },
    { "Left", Chat, "3", Choice, OPTIONS(ChatNone), "", 0, nullptr,
      "The group's phrase on Left. Left and Right step through every phrase, category by category." },
};

// Quick chat's layout in the .ini, never shown (Social's Chat rows edit it)
const Item QuickChatData[] = {
    { "Quick chat phrases", Ini, "QuickChatPhrases", Text, nullptr, 0, ChatDefaultPhrases, 80, nullptr, nullptr },
    { "Quick chat groups", Ini, "QuickChatGroups", Text, nullptr, 0, ChatDefaultGroups, 60, nullptr, nullptr },
};

const Item FreeRoam[] = {
    { "Player names", Ini, "Names", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Show each player's name (and flag) over their car. Turns on the game's own player names too." },
    { "Your flag", Ini, "Flag", Choice, OPTIONS(Flags), "", 0, nullptr,
      "The flag the other players see before your name. Players on nfsu2.xyz pick from the same list." },
    { "Other flag", Ini, "Flag", Text, nullptr, 0, "", 8, "None",
      "Any other flag by its two-letter country code (de, jp, br), or gb-eng style for a nation." },
    { "Show flags", Ini, "ShowFlags", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Show the flags before the names over the cars on your screen. The others still see yours." },
    { "Race rings", Ini, "RaceRings", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "The game's own ring where a race's career marker is gone; a different ring while a lobby is open there." },
    { "World", Ini, "Room", Choice, OPTIONS(Worlds), "", 0, nullptr,
      "Free roam shows only the players in the same world. World 4 has ghost cars off for everyone in it." },
    { "Own world", Ini, "Room", Text, nullptr, 0, "", 32, "Main world",
      "A world of your own by its name: only the players who type the same name see each other." },
    { "Ghost mode", Ini, "Collide", Choice, OPTIONS(Collide), "0", 0, nullptr,
      "Ghost cars: drive through other players. Solid cars: they can shove yours. Ghost everything: traffic too." },
    { "Group size", Ini, "MaxPlayers", Choice, OPTIONS(MaxPlayers), "8", 0, nullptr,
      "Players in your group, you included. More players cost frames on the Vita." },
    { "Players' cars shown", Ini, "MaxCars", Choice, OPTIONS(MaxCars), "2", 0, nullptr,
      "Other players' cars drawn at once. Each one is a car load of 2 to 5 seconds and costs frames." },
    { "Update rate", Ini, "Rate", Choice, OPTIONS(Rate), "", 0, nullptr,
      "How often your car's position is sent." },
    { "Smoothing delay", Ini, "Delay", Choice, OPTIONS(Delay), "", 0, nullptr,
      "Other cars are drawn this far in the past, smoothed. Less is closer to live, more is smoother." },
    { "Prediction", Ini, "Extrap", Choice, OPTIONS(Extrap), "", 0, nullptr,
      "How far ahead a car is predicted when its updates are late." },
};

// NFSU2 Revived's other free-roam features, a page of their own: the game's options list draws no text for the rows
// past the 13th (Free Roam had 21; 2026-11-26 the last ones were invisible, but still changed with Left/Right).
const Item FreeRoamExtras[] = {
    { "Player messages", Ini, "Messages", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "A line at the top of the screen when a player joins free roam, leaves, goes into a race or opens a race "
      "nearby. Never while you race." },
    { "Outruns with players", Ini, "Outruns", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Stay close to another player for a few seconds and the outrun icon comes up: Engage challenges them to the "
      "game's own outrun, or to a drift battle when your drift mode is on. Off: nobody can challenge you, and you "
      "challenge nobody." },
    { "Blocked players", Ini, "Blocked", Text, nullptr, 0, "", 255, "None",
      "Names as they show over cars, joined by commas (up to 32). You and they never see each other in free roam: "
      "no car, name, quick chat, outrun or race lobby. Takes effect the next time you go online." },
    { "Horn", Ini, "Horn", Choice, OPTIONS(Horns), "dual", 0, nullptr,
      "Your horn in free roam: the players near you hear it from your car. Off: you have none, theirs still sound." },
    { "Other players' car sounds", Ini, "CarSounds", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Hear the other players' engines, nitrous and hydraulics from their cars, with the game's own sounds." },
    { "Show-off", Ini, "ShowOff", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "With the car standing, Select + L opens the hood, then the trunk, the doors, all, and closes them. Players "
      "near you see them open, and you see theirs." },
    { "Drift angle meter", Ini, "DriftAngle", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "The Angle row in drift mode's box: how far the nose points off the way the car travels, and where the front "
      "wheels point." },
    // NFSU2 Extra Options' drift settings (every drift, not only free roam's; read at start-up)
    { "Drift multiplier limit", Extra, "Drift.MaximumMultiplier", Choice, OPTIONS(DriftMultipliers), "", 0, nullptr,
      "Highest drift multiplier, x1 to x9 (Extra Options). Heights drift races' set scores are scaled to match." },
    { "Drift plus sign", Extra, "Drift.PlusSign", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "A + before the drift points you are building, as +1500 (Extra Options). Only the look changes." },
    { "Drift points as AxB", Extra, "Drift.ShowWithoutMultiplying", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Show the drift points as base times multiplier, as 500x3, not the total (Extra Options)." },
    { "Hide drift messages", Extra, "Drift.HideNiftyDriftMessages", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "No Good Drift!, Perfect Drift! and the like while drifting (Extra Options)." },
};


// System: the Sound and Display groups, each under its heading row (Performance has its own page).
const Item AudioVideo[] = {
    { "Sound", Cfg, "", Heading, nullptr, 0, "", 0, nullptr, nullptr },
    { "Hardware music decoding", Cfg, "music_hw_decode", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "The Vita's MP3 decoder plays the music, which frees the processor. It sounds the same." },
    { "Short sound lock", Cfg, "audio_mixer_split", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "The sound mixer holds the game's sound lock for a shorter time. Worth about 1 fps in busy races." },
    { "Mix rate", Cfg, "audio_mix_rate", Choice, OPTIONS(MixRate), "0", 0, nullptr,
      "The rate the game mixes its sound at. 32000 Hz needs less processor time; 22050 Hz less again, but duller." },
    { "Sound block", Cfg, "audio_block_ms", Choice, OPTIONS(BlockMs), "20", 0, nullptr,
      "Length of one block of sound output. Shorter lowers the delay and costs more processor time." },
    { "Quiet sounds", Cfg, "audio_silence_db", Choice, OPTIONS(Silence), "-60", 0, nullptr,
      "Sounds quieter than this are not mixed, which saves processor time. -60 dB is inaudible; off mixes all." },
    { "Display", Cfg, "", Heading, nullptr, 0, "", 0, nullptr, nullptr },
    { "Scenery detail distance", Cfg, "dev_world_lod_pixels", Choice, OPTIONS(LodPixels), "64", 0, nullptr,
      "Scenery narrower than this on screen uses its simpler model. More gives speed and more pop-in." },
    { "Small scenery", Cfg, "dev_world_min_pixels", Choice, OPTIONS(MinPixels), "4", 0, nullptr,
      "Scenery smaller than this on screen is not drawn. More gives speed and more pop-in." },
    { "Movies", Cfg, "movies", Choice, OPTIONS(Movies), "vp6preferred", 0, nullptr,
      "How the game's movies play: the converted .mp4 files where they are there, else the original VP6 ones." },
    { "Optimised particles", Cfg, "optimised_particles", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "Cheaper tyre smoke and other particles, close to the original picture. Off is exactly as the original." },
    { "Neon brightness", Extra, "Gameplay.NeonBrightness", Choice, OPTIONS(NeonLevels), "1", 0, nullptr,
      "How bright the cars' neon glows (Extra Options). Read at start-up." },
    { "Visual rating", Rep, "RemoveVisualRep", Choice, OPTIONS(VisualRep), "0", 0, nullptr,
      "Off removes the visual rating stars and bar from the customisation screens (Visual Reputation Remover)." },
};

// Performance, a page of its own (System had 17 rows, and the game's list drew none past the 13th)
const Item Performance[] = {
    { "Third CPU core", Cfg, "use_core3", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "Use the Vita's third processor core when it can be unlocked." },
    { "Third core work", Cfg, "core3_tasks", Choice, OPTIONS(Core3Tasks), "helpers", 0, nullptr,
      "What the third core does: helper and file threads with the command-list worker, or job workers." },
    { "Texture cache", Cfg, "texture_cache_mb", Choice, OPTIONS(TextureCache), "12", 0, nullptr,
      "Memory for kept texture levels. More avoids reloading them." },
    { "Texture heap", Cfg, "texture_heap_mb", Choice, OPTIONS(TextureHeap), "0", 0, nullptr,
      "Largest size of the texture heap. No cap lets the game decide." },
};

const Item Controller[] = {
    { "Rear touch pad", Cfg, "rear_touch", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "The rear touch pad works as L2, R2, L3 and R3, unbound until you set them in the game's Controls screen." },
    { "Garage camera stick", Cfg, "garage_stick", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "The right stick turns the car in the garage and the customisation menus." },
    { "Camera stick dead zone", Cfg, "garage_stick_deadzone", Choice, OPTIONS(DeadZone), "30", 0, nullptr,
      "How far the right stick moves before the garage camera turns." },
    { "Right stick camera", Cfg, "camera_stick", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "While driving, the right stick turns the chase camera round the car and it comes back when released. In the "
      "hood and bumper views pushing it down looks back. Off: 0.9.0's free look instead." },
    { "Camera stick speed", Cfg, "camera_stick_speed", Choice, OPTIONS(CameraSpeed), "4", 0, nullptr,
      "How fast the right stick camera swings round to where the stick points, and back when released. "
      "1 is the slowest, 10 the fastest." },
    { "Free look ease back", Cfg, "free_look_ease_back", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "Free look (the right stick, where the Control Type leaves it free): let go less than 120 degrees round and the "
      "camera eases back behind the car; further round it cuts straight back. The stick shape rows are beside it, in Options > Controls > Sticks." },
    { "Free look speed", Cfg, "free_look_swing", Choice, OPTIONS(FreeLookSpeed), "180", 0, nullptr,
      "How fast free look swings round to where the stick points, and back when it eases back." },
    { "Steering", Cfg, "steering", Choice, OPTIONS(Steering), "analog", 0, nullptr,
      "Analog steers as far as the left stick is pushed. Digital: pushed past halfway, the stick turns smoothly to "
      "full lock and back when released, as on a keyboard." },
    { "Hidden camera modes", Extra, "Gameplay.EnableHiddenCameraModes", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "The game's unused camera views join Change Camera's list (Extra Options). Read at start-up." },
    { "Nitro accelerates", Cfg, "nitro_accelerates", Choice, OPTIONS(OnOff), "off", 0, nullptr,
      "Nitro also gives full throttle, in every control scheme (0.9.3). Read at start-up." },
    // free roam's buttons: Options > Controls > Customize's rows and Controls' Horn on screen (not in Vita Settings)
    { "Quick chat button", Cfg, "quick_chat_button", Choice, OPTIONS(ChatButtons), "triangle", 0, nullptr,
      "Hold it, then: Up phrase 1, Left 2, Right 3, Cross 4, Circle 5, Square 6 (Down takes Up's place when Up is "
      "the button). Select: Select + Down, Left, Right, Cross, Circle, Square. A short tap still does its usual job." },
    { "Horn button", Cfg, "horn_button", Choice, OPTIONS(HornButtons), "off", 0, nullptr,
      "Hold it to honk in free roam (the HORN touch button above the N2O meter honks too). A short D-pad press is still the game's (World Map)." },
    { "Horn on screen (free roam)", Cfg, "horn_touch_button", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "The red horn button on the screen's right edge, above the N2O meter: touch and hold it to honk. Off: it is "
      "hidden and touches there do nothing." },
    { "Drift button", Cfg, "drift_button", Choice, OPTIONS(DriftButtons), "dpad_right", 0, nullptr,
      "Hold it in free roam to switch drift mode on or off (a short D-pad press is still Read SMS): the drift "
      "events' handling, camera and points while you drive around. With it on, a challenge is a drift battle: most points in 90 seconds wins $100." },
    // Customize's Hold/Press switches (Options > Controls > Customize; not shown in Vita Settings)
    { "Horn button mode", Cfg, "horn_button_mode", Choice, OPTIONS(HoldPress), "hold", 0, nullptr,
      "Hold: held a quarter of a second it honks and a tap is still the button's; Press: the button only honks." },
    { "Drift button mode", Cfg, "drift_button_mode", Choice, OPTIONS(HoldPress), "hold", 0, nullptr,
      "Hold: held a quarter of a second it switches drift mode and a tap is still the button's; Press: at once." },
    { "Hold binds", Cfg, "hold_binds", Text, nullptr, 0, "", 250, "",
      "The game's actions set to Hold in Customize: each acts only once its button is held a quarter of a second." },
    { "Quick chat mode", Cfg, "quick_chat_mode", Choice, OPTIONS(ToggleHold), "toggle", 0, nullptr,
      "Toggle: a press opens the quick chat menu and the next closes it; Hold: the menu while the button is held." },
    { "Headlights mode", Cfg, "headlights_mode", Choice, OPTIONS(HoldPress), "press", 0, nullptr,
      "Press: each press switches the lights; Hold: only a press held a quarter of a second does." },
};

const Item Game[] = {
    { "Frame rate", Cfg, "frame_rate", Choice, OPTIONS(FrameRate), "30", 0, nullptr,
      "30 locks the game to 30 frames a second for steady pacing; unlocked runs as fast as it can." },
    { "Fast travel", Cfg, "fast_travel", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "On the World Map, pick a place and answer No to the GPS question to be put there. Yes still sets the route." },
    { "Skip intro movies", Cfg, "skip_intro_movies", Choice, OPTIONS(SkipIntro), "off", 0, nullptr,
      "Logos removes the EA and THX logos and the notice at start-up; logos and opening removes the opening movie too." },
    { "Free-roam log", Ini, "Log", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Write scripts/NFSU2FreeRoam.log." },
    { "Start-up screen", Cfg, "show_configurator_on_boot", Choice, OPTIONS(OnOff), "on", 0, nullptr,
      "The screen before the game starts, where START opens the settings manager." },
    { "Detailed log", Cfg, "log_info", Choice, OPTIONS(OnOff), "off", 0, nullptr,
      "Write a detailed log to NeedForSpeedUnderground2.log, useful when reporting a problem." },
    // NFSU2 Extra Options (read at start-up): 13 rows, the most the game's list shows
    { "Starting cash", Extra, "Gameplay.StartingCash", Choice, OPTIONS(StartingCash), "", 0, nullptr,
      "Cash a new career starts with (Extra Options). Vanilla is the game's own." },
    { "Unlock all things", Extra, "Gameplay.UnlockAllThings", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Every car, part, vinyl and track unlocked (Extra Options). Read at start-up." },
    { "Any track in any mode", Extra, "Menu.AnyTrackInAnyRaceMode", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Quick Race lists every track for every race type (Extra Options). Read at start-up." },
    { "Minimum laps", Extra, "LapControllers.Minimum", Choice, OPTIONS(LapMins), "", 0, nullptr,
      "Fewest laps in Quick Race and LAN options (Extra Options)." },
    { "Maximum laps", Extra, "LapControllers.Maximum", Choice, OPTIONS(LapMaxes), "10", 0, nullptr,
      "Most laps in Quick Race and LAN options (Extra Options). Unlimited races never end on laps." },
    { "Percent on 1-lap races", Extra, "Gameplay.ShowPercentOn1LapRaces", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Show how far through the race you are on one-lap races (Extra Options)." },
    { "Free Run track select", Extra, "Menu.FreeRunTrackSelect", Choice, OPTIONS(IniOnOff), "0", 0, nullptr,
      "Pick the track for Free Run in Quick Race (Extra Options)." },
};

// nfsu2.xyz's career changes (src/ug2/careerxyz.cpp), each on at first as there; read at start-up
const Item Career[] = {
    { "Unique parts after Caleb", Ini, "UniquesAfterCaleb", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Once Caleb is beaten, the unique body kits and the other outrun rewards are in every career car's shops." },
    { "Save in pause menu", Ini, "PauseSave", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "Career free roam's pause menu gets Save after Return to Explore Mode: the career is saved where your car "
      "stands." },
    { "Garage slots", Ini, "GarageSlots", Choice, OPTIONS(IniOnOff), "1", 0, nullptr,
      "The career garage has 10 car slots (2 open per stage) and Trade Car: Square sells the car shown for 80% of what "
      "you spent on it. Read at start-up." },
};

struct Page
{
    const char* title;
    const Item* items;
    int         count;
};

// The browser's Settings sections, the Vita's settings in each (Frame rate's one row is in Game). Ten at most: the
// game's UI_OptionsMain shows 11 icons, and Save and Restart is the 11th (with 12 pages Mods and it were not shown).
const Page Pages[] = {
    { "Multiplayer", OPTIONS(Multiplayer) },
    { "Free Roam", OPTIONS(FreeRoam) },
    { "Free Roam extras", OPTIONS(FreeRoamExtras) },
    { "Social", OPTIONS(Social) },
    { "Career", OPTIONS(Career) },
    { "System", OPTIONS(AudioVideo) },
    { "Performance", OPTIONS(Performance) },
    { "Game", OPTIONS(Game) },
    { "Saves", OPTIONS(Saves) },
    { "Mods", OPTIONS(Mods) },
    // Pages past Vita Settings' own (groupCount leaves them out), edited from the game's own screens:
    { "Controller", OPTIONS(Controller) },   // rows on Options > Controls and its Sticks screen (controlsshell.cpp ControlsSettings)
    { "Stance", OPTIONS(StanceShop) },   // the Car Shop's page
    { "Quick chat data", OPTIONS(QuickChatData) },   // never shown: Social's quick chat rows
};
const int PageCount = int(sizeof(Pages) / sizeof(Pages[0]));
const int ChatDataPage = PageCount - 1;
const int StancePage = PageCount - 2;
const int ControllerPage = PageCount - 3;

// Written when free roam is first turned on without an .ini: the PC mod's file with the Vita's defaults.
const char FreeRoamSection[] = "FreeRoam";

const char IniTemplate[] =
    "; NFSU2FreeRoam.ini: free-roam multiplayer for Need for Speed Underground 2 on the PS Vita port, the same\n"
    "; settings as the PC's NFSU2FreeRoam.asi plugin (NFSU2 Revived). It belongs in the \"scripts\" folder of the\n"
    "; game folder, as on PC (the Vita has the free-roam code built in, so there is no .asi). Written by the\n"
    "; main menu's Vita Settings; it can be edited by hand too.\n"
    "\n"
    "[FreeRoam]\n"
    "; 1 = on, 0 = the plugin does nothing\n"
    "Enable = 1\n"
    "\n"
    "; the name your friends see (printable ASCII, up to 24 characters); empty = your game profile's name\n"
    "Name =\n"
    "\n"
    "; only players with the same room name see each other (empty = everybody)\n"
    "Room =\n"
    "\n"
    "; your crews, up to 4, joined by commas (empty = none)\n"
    "Crew =\n"
    "\n"
    "; each crew's colour in the order of Crew, 6 hex digits without '#' (empty = cyan, magenta, violet, red)\n"
    "CrewColours =\n"
    "\n"
    "; names over the other players' cars (1) or not (0), and your flag before your name: a country code\n"
    "; (gb, us, de, gb-eng; empty = none)\n"
    "Names = 1\n"
    "Flag =\n"
    "; the flags before the names drawn on your screen (1) or not (0)\n"
    "ShowFlags = 1\n"
    "; the game's own ring at race spots with no career marker (1) or none (0)\n"
    "RaceRings = 1\n"
    "; a line at the top of the screen when a player joins free roam, leaves or goes into a race (1 on, 0 off)\n"
    "Messages = 1\n"
    "\n"
    "; quick chat (1 on, 0 off); its sixteen phrases by their numbers, four groups of four (up, right, down,\n"
    "; left), and the four groups' names (hi, reply, thanks, nice, drive, meet, race, react, help, quote)\n"
    "QuickChat = 1\n"
    "QuickChatPhrases = 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,152\n"
    "QuickChatGroups = hi,reply,drive,race\n"
    "\n"
    "; players you never see in free roam, nor they you: names as over cars, joined by commas (up to 32)\n"
    "Blocked =\n"
    "\n"
    "; your license plate, up to 8 letters and digits, seen by the players near you (empty = the game's own)\n"
    "Plate =\n"
    "\n"
    "; nfsu2.xyz's mods, free roam on or off: the career's hidden races on the map, and the distance to the GPS\n"
    "; destination under its arrow (1 on, 0 off)\n"
    "HiddenRaces = 0\n"
    "GpsDistance = 0\n"
    "\n"
    "; nfsu2.xyz's career changes (1 on, 0 off): unique parts for every car after Caleb, Save in career free\n"
    "; roam's pause menu, 10 garage slots and Trade Car\n"
    "UniquesAfterCaleb = 1\n"
    "PauseSave = 1\n"
    "GarageSlots = 1\n"
    "\n"
    "; 1 = friends' cars are solid; 0 = ghost cars you drive through; none = traffic is a ghost too\n"
    "Collide = 0\n"
    "\n"
    "; your horn (dual, single, truck, train, klaxon, cucaracha, clown, trombone, sputter or off; the cfg's\n"
    "; horn_button honks), and the other players' engines, nitrous and hydraulics heard (1) or not (0)\n"
    "Horn = dual\n"
    "CarSounds = 1\n"
    "; the show-off: Select + L opens the hood, the trunk, the doors (1 on, 0 off)\n"
    "ShowOff = 1\n"
    "; your cars' stances (1 on), each set in Customize's Body Shop, Stance (kept beside the profile)\n"
    "Stance = 0\n"
    "\n"
    "; outruns with other players: stay near one and press Engage to challenge them (1 on, 0 off)\n"
    "Outruns = 1\n"
    "\n"
    "; group size, you included (2..33), and friends' cars shown at once (0..5)\n"
    "MaxPlayers = 8\n"
    "MaxCars = 2\n"
    "\n"
    "; write scripts\\NFSU2FreeRoam.log (1) or not (0)\n"
    "Log = 1\n";

// ---- Settings files ---------------------------------------------------------------------------------------------------

typedef std::vector<std::string> Lines;

bool readLines(const std::string& path, Lines* lines)
{
    lines->clear();
    FILE* f = fopen(path.c_str(), "r");
    if (!f)
        return false;
    std::string line;
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), f))
    {
        line += buffer;
        if (!line.empty() && line.back() == '\n')
        {
            line.pop_back();
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            lines->push_back(line);
            line.clear();
        }
    }
    if (!line.empty())
        lines->push_back(line);
    fclose(f);
    return true;
}

void splitLines(const char* text, Lines* lines)
{
    lines->clear();
    std::string line;
    for (const char* p = text; *p; ++p)
    {
        if (*p == '\n')
        {
            lines->push_back(line);
            line.clear();
        }
        else
            line += *p;
    }
    if (!line.empty())
        lines->push_back(line);
}

// Written beside the file and moved over it; the Vita refuses to rename over a file, so that one goes first.
bool writeLines(const std::string& path, const Lines& lines)
{
    const std::string part = path + ".part";
    FILE* f = fopen(part.c_str(), "w");
    if (!f)
        return false;
    bool ok = true;
    for (const std::string& line : lines)
        ok = fprintf(f, "%s\n", line.c_str()) >= 0 && ok;
    ok = fclose(f) == 0 && ok;
    if (!ok)
    {
        unlink(part.c_str());
        return false;
    }
    if (rename(part.c_str(), path.c_str()) == 0)
        return true;
    struct stat status;
    return stat(path.c_str(), &status) == 0 && unlink(path.c_str()) == 0 && rename(part.c_str(), path.c_str()) == 0;
}

std::string trimmed(const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t'))
        ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r'))
        --b;
    return s.substr(a, b - a);
}

// The key a "key = value" line sets (case-insensitive), with the value; commented: the line starts with '#' or ';'.
bool lineSets(const std::string& line, const char* key, bool commented, std::string* value)
{
    size_t i = 0;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t'))
        ++i;
    const bool comment = i < line.size() && (line[i] == '#' || line[i] == ';');
    if (comment != commented)
        return false;
    if (comment)
    {
        ++i;
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t'))
            ++i;
    }
    const size_t n = strlen(key);
    if (line.size() < i + n || strncasecmp(line.c_str() + i, key, n) != 0)
        return false;
    i += n;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t'))
        ++i;
    if (i >= line.size() || line[i] != '=')
        return false;
    if (value)
        *value = trimmed(line.substr(i + 1));
    return true;
}

// The .ini's value after an inline comment is cut, as the free-roam port reads it (roam_vita.cpp).
std::string iniValue(const std::string& raw)
{
    std::string s = raw;
    for (size_t i = 0; i < s.size(); ++i)
        if ((s[i] == ';' || s[i] == '#') && (i == 0 || s[i - 1] == ' ' || s[i - 1] == '\t'))
        {
            s.resize(i);
            break;
        }
    return trimmed(s);
}

// A section: the first line after its header and the line after its last key; false without the section.
bool iniSection(const Lines& lines, const char* section, size_t* begin, size_t* end)
{
    for (size_t i = 0; i < lines.size(); ++i)
    {
        const std::string t = trimmed(lines[i]);
        if (t.size() < 2 || t[0] != '[')
            continue;
        const size_t n = strlen(section);
        if (t.size() < n + 2 || strncasecmp(t.c_str() + 1, section, n) != 0 || t[n + 1] != ']')
            continue;
        *begin = i + 1;
        size_t last = i + 1;
        for (size_t j = i + 1; j < lines.size(); ++j)
        {
            const std::string u = trimmed(lines[j]);
            if (!u.empty() && u[0] == '[')
                break;
            if (!u.empty() && u[0] != ';' && u[0] != '#')
                last = j + 1;
        }
        *end = last;
        return true;
    }
    return false;
}

bool iniGet(const Lines& lines, const char* section, const char* key, std::string* value)
{
    size_t begin, end;
    if (!iniSection(lines, section, &begin, &end))
        return false;
    bool found = false;
    for (size_t i = begin; i < end; ++i)
    {
        std::string raw;
        if (lineSets(lines[i], key, false, &raw))
        {
            *value = iniValue(raw);
            found = true;
        }
    }
    return found;
}

void iniSet(Lines& lines, const char* section, const char* key, const std::string& value)
{
    const std::string line = std::string(key) + " = " + value;
    size_t begin, end;
    if (!iniSection(lines, section, &begin, &end))
    {
        lines.push_back(std::string("[") + section + "]");
        lines.push_back(line);
        return;
    }
    for (size_t i = begin; i < end; ++i)
        if (lineSets(lines[i], key, false, nullptr))
        {
            lines[i] = line;
            return;
        }
    lines.insert(lines.begin() + long(end), line);
}

int boolValue(const std::string& v)
{
    const char* const On[] = { "on", "1", "true", "yes" };
    const char* const Off[] = { "off", "0", "false", "no" };
    for (const char* s : On)
        if (!strcasecmp(v.c_str(), s))
            return 1;
    for (const char* s : Off)
        if (!strcasecmp(v.c_str(), s))
            return 0;
    return -1;
}

// The option a value is, -1 for none (a value written by hand).
int optionIndex(const Item& item, const std::string& value)
{
    for (int i = 0; i < item.optionCount; ++i)
        if (!strcasecmp(item.options[i].value, value.c_str()))
            return i;
    // Booleans in any spelling the settings file takes; network=on is revived.
    const int b = boolValue(value);
    for (int i = 0; b >= 0 && i < item.optionCount; ++i)
        if (boolValue(item.options[i].value) == b)
            return i;
    if (!strcmp(item.key, "network") && b == 1)
        return 0;
    return -1;
}

// ---- The settings now --------------------------------------------------------------------------------------------------

std::string s_cfgPath, s_iniPath, s_extraPath, s_repPath;
const Item* s_lastAction = nullptr;       // the cloud saves row used last
bool s_enabled = false, s_loaded = false;
// Per page and item: the value in the file (or the default) and the value now.
std::vector<std::vector<std::string>> s_saved, s_values;

const Item& item(int g, int i)
{
    return Pages[g].items[i];
}

// ---- Quick chat's rows (Store Chat) -----------------------------------------------------------------------------------

int s_chatGroup = 0;            // Social's Group row: the group its rows show (not saved)

std::vector<std::string> chatWords(const std::string& v)
{
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i <= v.size(); ++i)
    {
        const char c = i < v.size() ? v[i] : ',';
        if (c == ',' || c == ' ' || c == '\t')
        {
            if (!cur.empty())
                out.push_back(cur);
            cur.clear();
        }
        else
            cur += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    }
    return out;
}

int chatCategory(const std::string& id)
{
    for (int c = 0; c < ROAM_PHRASE_CATS; ++c)
        if (id == ROAM_PHRASE_CAT_IDS[c])
            return c;
    return -1;
}

// the .ini's sixteen and four as roam_vita.cpp reads them (not sixteen good numbers, or not four names: the default)
void chatLayout(int phrases[16], int groups[4])
{
    std::vector<std::string> n = chatWords(s_values[ChatDataPage][0]);
    bool good = n.size() == 16;
    for (size_t i = 0; good && i < 16; ++i)
    {
        char* end = nullptr;
        const long v = strtol(n[i].c_str(), &end, 10);
        good = end && !*end && v >= 0 && v < ROAM_PHRASE_N;
    }
    if (!good)
        n = chatWords(ChatDefaultPhrases);
    for (int i = 0; i < 16; ++i)
        phrases[i] = atoi(n[size_t(i)].c_str());
    std::vector<std::string> g = chatWords(s_values[ChatDataPage][1]);
    bool named = g.size() == 4;
    for (size_t i = 0; named && i < 4; ++i)
        named = chatCategory(g[i]) >= 0;
    if (!named)
        g = chatWords(ChatDefaultGroups);
    for (int i = 0; i < 4; ++i)
        groups[i] = chatCategory(g[size_t(i)]);
}

void chatStore(const int phrases[16], const int groups[4])
{
    std::string p, g;
    for (int i = 0; i < 16; ++i)
        p += (i ? "," : "") + std::to_string(phrases[i]);
    for (int i = 0; i < 4; ++i)
        g += std::string(i ? "," : "") + ROAM_PHRASE_CAT_IDS[groups[i]];
    s_values[ChatDataPage][0] = p;
    s_values[ChatDataPage][1] = g;
}

// the library in the rows' order: category by category, by number within one
const std::vector<int>& chatOrder()
{
    static std::vector<int> order;
    if (order.empty())
        for (int c = 0; c < ROAM_PHRASE_CATS; ++c)
            for (int i = 0; i < ROAM_PHRASE_N; ++i)
                if (ROAM_PHRASE_CAT[i] == c)
                    order.push_back(i);
    return order;
}

std::string chatValue(const Item& it)
{
    if (!strcmp(it.key, "group"))
        return ChatGroups[s_chatGroup].name;
    int phrases[16], groups[4];
    chatLayout(phrases, groups);
    if (!strcmp(it.key, "name"))
        return ROAM_PHRASE_CAT_NAMES[groups[s_chatGroup]];
    const int p = phrases[s_chatGroup * 4 + atoi(it.key)];
    return std::string(ROAM_PHRASES[p]) + "  (" + ROAM_PHRASE_CAT_NAMES[ROAM_PHRASE_CAT[p]] + ")";
}

void chatCycle(const Item& it, int delta)
{
    if (!strcmp(it.key, "group"))
    {
        s_chatGroup = (s_chatGroup + delta + 4) % 4;
        return;
    }
    int phrases[16], groups[4];
    chatLayout(phrases, groups);
    if (!strcmp(it.key, "name"))
        groups[s_chatGroup] = (groups[s_chatGroup] + delta + ROAM_PHRASE_CATS) % ROAM_PHRASE_CATS;
    else
    {
        const std::vector<int>& order = chatOrder();
        int& p = phrases[s_chatGroup * 4 + atoi(it.key)];
        int at = 0;
        while (at < int(order.size()) && order[size_t(at)] != p)
            ++at;
        p = order[size_t((at + delta + int(order.size())) % int(order.size()))];
    }
    chatStore(phrases, groups);
}

}

void configure(const char* settingsPath, const char* gameFolder)
{
    s_enabled = pf::Config::getBool("options_menu", true);
    s_cfgPath = settingsPath;
    s_iniPath = std::string(gameFolder) + "/scripts/NFSU2FreeRoam.ini";
    s_extraPath = std::string(gameFolder) + "/" + exopts::IniPath;
    s_repPath = std::string(gameFolder) + "/" + novisrep::IniPath;
    pf::cloud::configure(gameFolder);
    pf::logInfo("options menu: %s", s_enabled ? "the main menu's Vita Settings" : "off (options_menu=off)");
}

bool enabled()
{
    return s_enabled;
}

// An Extra key's section and key ("Drift.PlusSign"; a bare key is in Extra Options' [Gameplay]).
void extraKey(const char* key, std::string* section, std::string* name)
{
    const char* dot = strchr(key, '.');
    *section = dot ? std::string(key, size_t(dot - key)) : std::string(exopts::RegionSection);
    *name = dot ? std::string(dot + 1) : std::string(key);
}

void iniRemove(Lines& lines, const char* section, const char* key)
{
    size_t begin, end;
    if (!iniSection(lines, section, &begin, &end))
        return;
    for (size_t i = end; i-- > begin;)
        if (lineSets(lines[i], key, false, nullptr))
            lines.erase(lines.begin() + long(i));
}

void load()
{
    std::string cfg;
    pf::cfgfile::readFile(s_cfgPath.c_str(), &cfg);
    Lines ini, extra, rep;
    const bool iniExists = readLines(s_iniPath, &ini);
    const bool extraExists = readLines(s_extraPath, &extra);
    const bool repExists = readLines(s_repPath, &rep);
    s_saved.assign(PageCount, {});
    for (int p = 0; p < PageCount; ++p)
        for (int i = 0; i < Pages[p].count; ++i)
        {
            const Item& it = Pages[p].items[i];
            std::string v = it.def;
            if (it.kind == Heading)
                ;                   // sets nothing
            else if (it.store == Cfg)
            {
                // The default and the old key name are the settings table's (src/platform/settings.cpp).
                if (const pf::Setting* setting = pf::findSetting(it.key))
                    v = pf::defaultText(*setting);
                pf::cfgfile::find(cfg, it.key, &v);
            }
            else if (!strcmp(it.key, "Enable"))
            {
                if (iniExists)      // Enable = 1 when the .ini has none, as roam_vita.cpp reads it
                {
                    v = "1";
                    iniGet(ini, FreeRoamSection, it.key, &v);
                }
                else
                    v = "0";        // no .ini: free roam is off
            }
            else if (it.store == Chat)
                ;                   // shown from the hidden page's rows (chatValue)
            else if (it.store == Car)
            {
                char value[16];
                if (stance_menu_get(it.key, value, int(sizeof(value))))
                    v = value;
            }
            else if (it.store == Extra)
            {
                // As the Mods tab reads it (0.9.1): no file, or no key, leaves the game vanilla
                std::string section, name;
                extraKey(it.key, &section, &name);
                if (extraExists)
                    iniGet(extra, section.c_str(), name.c_str(), &v);
            }
            else if (it.store == Rep)
            {
                if (repExists)
                    iniGet(rep, novisrep::Section, it.key, &v);
            }
            else
                iniGet(ini, FreeRoamSection, it.key, &v);
            s_saved[p].push_back(v);
        }
    s_values = s_saved;
    s_loaded = true;
}

bool dirty()
{
    return s_loaded && s_values != s_saved;
}

bool save()
{
    if (!dirty())
        return true;
    std::string cfg;
    pf::cfgfile::readFile(s_cfgPath.c_str(), &cfg);
    std::vector<pf::cfgfile::Change> changes;
    Lines ini;
    const bool haveIni = readLines(s_iniPath, &ini);
    bool iniChanged = false, extraChanged = false, repChanged = false;
    Lines extra, rep;
    const bool haveExtra = readLines(s_extraPath, &extra);
    const bool haveRep = readLines(s_repPath, &rep);
    for (int p = 0; p < PageCount; ++p)
        for (int i = 0; i < Pages[p].count; ++i)
        {
            if (s_values[p][i] == s_saved[p][i])
                continue;
            const Item& it = Pages[p].items[i];
            if (it.store == Cfg)
            {
                if (!strcmp(it.key, "revived_name") && haveIni)
                {
                    // One name: free roam's own Name follows it (empty: the game profile's name, as before).
                    iniSet(ini, FreeRoamSection, "Name", s_values[p][i]);
                    iniChanged = true;
                }
                if (!strncmp(it.key, "revived_", 8))
                    pf::Config::set(it.key, s_values[p][i].c_str());    // the cloud saves read them from there
                pf::cfgfile::Change change;
                change.key = it.key;
                change.value = s_values[p][i];
                const pf::Setting* setting = pf::findSetting(it.key);
                change.atDefault = setting && change.value == pf::defaultText(*setting);
                changes.push_back(change);
            }
            else if (it.store == Chat)
                continue;
            else if (it.store == Car)
                stance_menu_set(it.key, s_values[p][i].c_str());   // the car drawn with it at once
            else if (it.store == Extra)
            {
                // No file and vanilla stays no file; the mod's settings file is written when a setting leaves vanilla.
                // "" (Vanilla) removes the key's line.
                if (!haveExtra && !extraChanged && s_values[p][i] == it.def)
                    continue;
                std::string section, name;
                extraKey(it.key, &section, &name);
                if (s_values[p][i].empty())
                    iniRemove(extra, section.c_str(), name.c_str());
                else
                    iniSet(extra, section.c_str(), name.c_str(), s_values[p][i]);
                extraChanged = true;
            }
            else if (it.store == Rep)
            {
                if (!haveRep && !repChanged && s_values[p][i] == it.def)
                    continue;
                iniSet(rep, novisrep::Section, it.key, s_values[p][i]);
                repChanged = true;
            }
            else
            {
                if (!haveIni && !iniChanged)
                {
                    splitLines(IniTemplate, &ini);
                    // a first .ini for another of its rows (Show hidden races, GPS distance) leaves free roam off
                    if (strcmp(it.key, "Enable"))
                        iniSet(ini, FreeRoamSection, "Enable", "0");
                }
                iniSet(ini, FreeRoamSection, it.key, s_values[p][i]);
                iniChanged = true;
            }
        }
    bool ok = true;
    if (!changes.empty() && !pf::cfgfile::writeFile(s_cfgPath.c_str(), pf::cfgfile::apply(cfg, changes)))
    {
        pf::logError("options menu: %s could not be written", s_cfgPath.c_str());
        ok = false;
    }
    if (iniChanged)
    {
        const std::string folder = s_iniPath.substr(0, s_iniPath.rfind('/'));
        mkdir(folder.c_str(), 0777);
        if (!writeLines(s_iniPath, ini))
        {
            pf::logError("options menu: %s could not be written", s_iniPath.c_str());
            ok = false;
        }
    }
    if (extraChanged || repChanged)
        mkdir(s_extraPath.substr(0, s_extraPath.rfind('/')).c_str(), 0777);
    if (extraChanged && !writeLines(s_extraPath, extra))
    {
        pf::logError("options menu: %s could not be written", s_extraPath.c_str());
        ok = false;
    }
    if (repChanged && !writeLines(s_repPath, rep))
    {
        pf::logError("options menu: %s could not be written", s_repPath.c_str());
        ok = false;
    }
    if (ok)
    {
        pf::logInfo("options menu: settings saved");
        s_saved = s_values;
    }
    return ok;
}

void restart()
{
    pf::logInfo("options menu: restarting the game");
#ifdef __vita__
    // The game itself (app0:game.bin), past the start-up screen; eboot.bin when the game was copied over it.
    int result = sceAppMgrLoadExec("app0:game.bin", nullptr, nullptr);
    if (result < 0)
        result = sceAppMgrLoadExec("app0:eboot.bin", nullptr, nullptr);
    pf::logError("options menu: sceAppMgrLoadExec failed: 0x%08x", result);
#endif
}

int groupCount()
{
    return ControllerPage;  // Vita Settings' pages: all but Controller (on Options > Controls) and the Car Shop's Stance
}

int stanceGroup()
{
    return StancePage;
}

bool stanceIsOn()
{
    if (!s_loaded)
        load();
    return boolValue(s_values[StancePage][0]) == 1;
}

void shareValue(int g, int i);

void stanceTurnOn()
{
    if (!s_loaded)
        load();
    s_values[StancePage][0] = "1";
    shareValue(StancePage, 0);
}

const char* groupTitle(int g)
{
    return Pages[g].title;
}

int itemCount(int g)
{
    return Pages[g].count;
}

const char* itemLabel(int g, int i)
{
    const Item& it = item(g, i);
    if (it.kind != Heading)
        return it.label;
    // "---- SOUND ----": the group's name in capitals between rules, so the page reads as separate groups
    static std::vector<std::string> headings;
    std::string text = "---- ";
    for (const char* c = it.label; *c; ++c)
        text += char(*c >= 'a' && *c <= 'z' ? *c - 32 : *c);
    text += " ----";
    for (const std::string& h : headings)
        if (h == text)
            return h.c_str();
    headings.reserve(32);
    headings.push_back(text);
    return headings.back().c_str();
}

bool itemIsText(int g, int i)
{
    const Kind kind = item(g, i).kind;
    return kind == Text || kind == Secret;
}

// Social's Group row: a step shows another group in the rows under it, so the page's rows are set again
bool itemRefreshesPage(int g, int i)
{
    const Item& it = item(g, i);
    return it.store == Chat && !strcmp(it.key, "group");
}

bool itemIsHeading(int g, int i)
{
    return item(g, i).kind == Heading;
}

bool itemIsAction(int g, int i)
{
    return item(g, i).kind == Action;
}

void runAction(int g, int i)
{
    const Item& it = item(g, i);
    if (it.kind != Action)
        return;
    const pf::cloud::Action action = !strcmp(it.key, "upload") ? pf::cloud::Action::Upload
                                   : !strcmp(it.key, "download") ? pf::cloud::Action::Download : pf::cloud::Action::Sync;
    if (pf::cloud::start(action))
        s_lastAction = &it;
}

unsigned actionVersion()
{
    unsigned friends = 0;
    revived_friend_status(&friends);
    return pf::cloud::version() + friends;
}

bool itemIsSecret(int g, int i)
{
    return item(g, i).kind == Secret;
}

int itemMaxLength(int g, int i)
{
    return item(g, i).maxLength;
}

std::string itemValue(int g, int i)
{
    if (!s_loaded)
        load();
    const Item& it = item(g, i);
    const std::string& v = s_values[g][i];
    if (it.kind == Heading)
        return "----------------";
    if (it.store == Chat)
        return chatValue(it);
    if (it.kind == Action)
        return s_lastAction == &it ? pf::cloud::status() : std::string("Press Cross");
    if (it.kind == Secret)
        return v.empty() ? "Not set" : "Set";
    if (it.kind == Text && it.store == Ini && !strcmp(it.key, "AddFriend"))
    {
        const std::string status = revived_friend_status(nullptr);
        return status.empty() ? std::string(it.empty) : status;
    }
    if (it.kind == Text)
        return v.empty() ? std::string(it.empty) : v;
    const int o = optionIndex(it, v);
    return o >= 0 ? it.options[o].name : v;
}

std::string itemText(int g, int i)
{
    if (!s_loaded)
        load();
    return item(g, i).kind == Text ? s_values[g][i] : std::string();
}

// Rows of two pages that set one key (World and Own world) show the same value.
void shareValue(int g, int i)
{
    const Item& it = item(g, i);
    for (int p = 0; p < PageCount; ++p)
        for (int k = 0; k < Pages[p].count; ++k)
        {
            const Item& other = Pages[p].items[k];
            if ((p != g || k != i) && other.kind != Heading && other.store == it.store && !strcmp(other.key, it.key))
                s_values[p][k] = s_values[g][i];
        }
}

void cycle(int g, int i, int delta)
{
    if (!s_loaded)
        load();
    const Item& it = item(g, i);
    if (it.kind != Choice)
        return;
    if (it.store == Chat)
    {
        chatCycle(it, delta);
        return;
    }
    std::string& v = s_values[g][i];
    int o = optionIndex(it, v);
    o = o < 0 ? 0 : (o + delta + it.optionCount) % it.optionCount;
    v = it.options[o].value;
    shareValue(g, i);
}

void setText(int g, int i, const std::string& text)
{
    if (!s_loaded)
        load();
    const Item& it = item(g, i);
    if ((it.kind != Text && it.kind != Secret) || (it.kind == Secret && text.empty()))
        return;
    std::string v = trimmed(text);
    if (int(v.size()) > it.maxLength)
        v.resize(size_t(it.maxLength));
    if (it.store == Ini && !strcmp(it.key, "AddFriend"))
    {
        // not a setting: the request goes at once, and the row shows its answer (itemValue)
        revived_friend_ask(v);
        return;
    }
    s_values[g][i] = v;
    shareValue(g, i);
}

bool applyLive(int g, int i)
{
    // The settings read where they are used, rather than once at the start.
    static const char* const Live[] = { "log_info", "garage_stick", "garage_stick_deadzone", "steering", "fast_travel",
                                        "free_look_ease_back", "free_look_swing", "camera_stick", "camera_stick_speed",
                                        "quick_chat_button",
                                        "horn_button", "horn_touch_button", "drift_button",
                                        "horn_button_mode", "drift_button_mode", "headlights_mode", "quick_chat_mode", "hold_binds" };
    const Item& it = item(g, i);
    // The stance's switch: stance_vita.c reads the .ini again at the next car it draws.
    static const char* const StanceKeys[] = { "Stance" };
    // ...and our plate: plates_vita.c reads it again now (the car shown wears it, friends get it)
    if (it.store == Ini && !strcmp(it.key, "Plate"))
    {
        plates_reload();
        return true;
    }
    // ...and drift mode's angle row (roam_game.c looks at it every 2 s)
    if (it.store == Ini && !strcmp(it.key, "DriftAngle"))
    {
        roam_host_opt_set(it.key, s_values[g][i].c_str());
        return true;
    }
    if (it.store == Car)
        return true;        // (the page's car, drawn with it at once)
    if (it.store == Ini)
    {
        for (const char* key : StanceKeys)
            if (!strcmp(it.key, key))
            {
                stance_reload();
                return true;
            }
        return false;
    }
    if (it.store != Cfg)
        return false;
    for (const char* key : Live)
    {
        if (strcmp(it.key, key) != 0)
            continue;
        pf::Config::set(it.key, s_values[g][i].c_str());
        if (!strcmp(it.key, "log_info"))
            pf::logSetInfo(pf::Config::getBool("log_info", false));
        return true;
    }
    return false;
}

// A cfg setting's row from another screen (the Controls Customize screen's Horn and Drift Mode rows): its value as
// shown, and a step Left or Right, saved and applied at once. False when no page has the key.
static bool findCfg(const char* key, int* g, int* i)
{
    for (int p = 0; p < PageCount; ++p)
        for (int k = 0; k < Pages[p].count; ++k)
        {
            const Item& it = Pages[p].items[k];
            if (it.kind != Heading && it.key[0] && !strcmp(it.key, key))
            {
                *g = p;
                *i = k;
                return true;
            }
        }
    return false;
}

std::string cfgRaw(const char* key)
{
    int g, i;
    if (!findCfg(key, &g, &i))
        return std::string();
    if (!s_loaded)
        load();
    return s_values[g][i];
}

bool cfgSet(const char* key, const char* value)
{
    int g, i;
    if (!findCfg(key, &g, &i))
        return false;
    if (!s_loaded)
        load();
    s_values[g][i] = value;
    shareValue(g, i);
    const bool saved = save();
    applyLive(g, i);
    return saved;
}

std::string cfgLabel(const char* key)
{
    int g, i;
    return findCfg(key, &g, &i) ? std::string(itemLabel(g, i)) : std::string(key);
}

std::string cfgValue(const char* key)
{
    int g, i;
    return findCfg(key, &g, &i) ? itemValue(g, i) : std::string();
}

bool cfgCycle(const char* key, int delta)
{
    int g, i;
    if (!findCfg(key, &g, &i))
        return false;
    cycle(g, i, delta);
    const bool saved = save();
    applyLive(g, i);
    return saved;
}

}}
