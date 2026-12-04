// nfsu2.xyz's career changes on the Vita (Jah 2026-12-04, batch 3), from nfsu2-web's runtime (th0mk/nfsu2-web
// @9e02302, MIT), always on as there (Jah 2026-12-04 took their Vita Settings rows out):
//
//  - Unique parts after Caleb (uniques.c): once Caleb is beaten, the unique visual parts (the wide body kits and the other
//    rewards of the stages' outruns) are in every career car's shops. The game gives each to the one car driven to
//    its star and opens them all after Caleb only in Customize mode. 0x515500(filter, slot, part), the career's half
//    of the shops' IsUnlocked (0x52A010), here also says yes to a level-4 part (byte +5's top 3 bits) asked with the
//    stage's bit (4) once stage 5's final event (stage 5's stage info [0x86262C] +0x28) is won.
//
//  - Save in the pause menu (savegame.c): career free roam's pause menu gets Save after Return to Explore Mode: the car's place and
//    heading go where leaving free roam keeps them (Career 0x85AD40 +0x8750 float[3], +0x8760 u16, +0x8744 1), and
//    the game's own save screen (0x4A3100, job 0x151, the crib's) runs over the pause menu, whatever the Save option
//    says (with Prompt and Off it asks first, as for the game's own saves; with Autosave the "overwrite?" question is
//    taken as answered Yes, so its No cannot turn Autosave off). Greyed out with no profile, in
//    a new career's prologue, in a free-roam race lobby and while a save runs. The item is of Replay's class
//    (0x7954F0, its action 0x4C26B0) with the game's own label MU_PAUSE_SAVE_GAME; its icon is the game's
//    GENERIC_ICON_SAVE (0x228B7E32, a disc with an arrow going in: GlobalB's, which the pause menus have too), the Save
//    icon of the game's other menus (Jah 2026-12-04; the crib's own is a front-end texture the world has not).
//
//  - Race again (nfsu2.xyz's race_again, "More game settings", off at first; their own, no public code: written here
//    from its settings text and changelog), scripts/NFSU2FreeRoam.ini RaceAgain: races won in the career's finished
//    stages come back on the map a few at a time, and winning one pays its prize again. The game's refresh of the open
//    races (0x527D30, thiscall Career: the 64 slots at Career +0x71C8) offers only the current stage's (race +0x37)
//    races not won; after it, up to RaceAgainCount won races of stages 1 to the one before are put in its free slots,
//    a new pick at each refresh (after each race, each load). Nothing of the game's is taken off the map, so the
//    other markers (the airport's among them) stay. A replay goes the game's own way: the card's Yes (0x499B50, its
//    intro movie first where it has one, as Caleb's), StartRace (0x541160) keeps a won race's record won, a loss
//    (0x528500) keeps it won, a win (0x541420) pays the race's cash again. After a replay the race's outro movie
//    and the stage 2 Scene07 the game picks for a race of another stage (0x513A50) are left out. The card's No
//    (0x5138F0, state 3 "declined") leaves a won race won: always, setting or not (no won race had a card before).
#include "careerxyz.h"
#include <platform/log.h>
#include <recomp.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <strings.h>

extern "C"
{
int career_fe_active(const char* name);       // mp/mp_vita.c
int mprace_car_ok(void);                      // mp/mprace.c: the career has a car of its own
int roam_vita_in_lobby(void);                 // roam_game.c
int travel_city(float p[3], uint16_t* h);    // travel_vita.c: on a race track's map, the city's place the car left
const char* roam_opt(const char* name);       // roam_vita.cpp: the .ini's value
}

namespace ug2
{

void sub_515500_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_527d30_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_541160_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_513a50_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_5138f0_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace
{

using x86::reg32;

bool committed(reg32 a, reg32 n)
{
    return a && a + n > a && a + n < 0x10000000u;
}

// ---- uniques after Caleb ---------------------------------------------------------------------------------------------

const reg32 Career        = 0x0085AD40;
const reg32 CareerNEvents = 0x7AFC;       // career: events with a record
const reg32 CareerEvents  = 0x7B00;       // those records, 8 bytes {hash, ..., +6 state (1 won)}
const reg32 CareerMaxEvents = 0x181;
const reg32 Stage5Info    = 0x0086262C;   // stage 5's stage info (its stage record +0x100)
const reg32 InfoFinal     = 0x28;         // stage info: the final event's hash
const reg32 PartLevel     = 5;            // part: top 3 bits its unlock level
const reg32 LevelUnique   = 4;
const reg32 FilterStage   = 4;            // 0x515500's filter: the stage's unlocks (the shops)

bool calebBeaten()
{
    const reg32 si = rc::ld32(Stage5Info);
    if (!committed(si, InfoFinal + 4))
        return false;
    const reg32 h = rc::ld32(si + InfoFinal), n = rc::ld32(Career + CareerNEvents);
    if (!h || n > CareerMaxEvents)
        return false;
    for (reg32 i = 0; i < n; ++i)
    {
        const reg32 r = Career + CareerEvents + 8 * i;
        if (rc::ld32(r) == h)
            return rc::ld8(r + 6) == 1;
    }
    return false;
}

// ---- the pause menu's Save -------------------------------------------------------------------------------------------

const reg32 OperatorNew   = 0x00575620;   // cdecl (size)
const reg32 ItemConstructor = 0x0051F670; // thiscall (icon, label, 0; ret 0xC)
const reg32 AddOption     = 0x0050DAB0;   // thiscall (item; ret 4)
const reg32 McJob         = 0x004A3100;   // cdecl (package, package to tell, job, 0, 0, 0, 0)
const reg32 LibFlags      = 0x006FBFCC;   // thiscall (the library) (on, bits; ret 8)
const reg32 ReplayAction  = 0x004C26B0;   // Replay's class's action (thiscall: package, message, 3 more; ret 0x14)
const reg32 GameMode      = 0x00850078;   // 1 career
const reg32 RaceType      = 0x0089E7B0;   // 0 free roam
const reg32 ProfileName   = 0x0083A9E0;   // +0x20 1: a profile is loaded
const reg32 Player1       = 0x008900AC;   // Player*: +4 its car
const reg32 McJobWord     = 0x00836514;   // the save screen's job: 0 none
const reg32 McManager     = 0x00836498;   // +6 the overwrite question answered Yes; +0x5C the memory-card library
const reg32 Autosave      = 0x00844AD9;   // byte: Save at Autosave
const reg32 LibAsked      = 0x100;
const reg32 SpotSet       = 0x8744;       // Career: byte, the kept spot is where free roam's setup puts the car
const reg32 Spot          = 0x8750;       // Career: float[3]
const reg32 SpotHeading   = 0x8760;       // Career: u16
const reg32 CarPlace      = 0x60;
const reg32 CarHeading    = 0x40C;
const reg32 ExploreClass  = 0x007954D8;   // Return to Explore Mode's item class
const reg32 ReplayClass   = 0x007954F0;
const reg32 LabelExplore  = 0xC3E5BCDC;   // MU_PAUSE_EXPLORE
const reg32 LabelSave     = 0x37D13AE5;   // MU_PAUSE_SAVE_GAME "Save"
const reg32 ItemBytes     = 0x48;
const reg32 IconSave      = 0x228B7E32;   // GENERIC_ICON_SAVE (GLOBAL/GlobalB)
const reg32 ItemGrey      = 0x20;
const reg32 ItemLabel     = 0x2C;
const reg32 Accept        = 0x0C407210;
const reg32 JobSave       = 0x151;
const float PlaceMax      = 100000.0f;
const unsigned WaitFrames = 7200;         // a save not over by then (2 minutes at 60 fps): the flag back anyway

win32::MethodPtr s_replayAction = nullptr;
struct
{
    bool pending;
    int keepWas;
    unsigned at;
} s_save;
unsigned s_frame = 0;

reg32 callGuest(win32::WinApplication* app, x86::CPU& cpu, reg32 function, reg32 ecx, std::initializer_list<reg32> args)
{
    x86::CPU saved = cpu;
    reg32 esp = cpu.esp - 64;
    const reg32* a = args.begin();
    for (size_t i = args.size(); i-- > 0;)
        rc::st32(esp -= 4, a[i]);
    esp -= 4;
    cpu.esp = esp;
    cpu.ecx = ecx;
    app->dynamic_call(function, cpu);
    const reg32 result = cpu.eax;
    cpu = saved;
    return result;
}

reg32 playerCar()
{
    const reg32 p = rc::ld32(Player1), car = p ? rc::ld32(p + 4) : 0;
    return committed(car, CarHeading + 2) ? car : 0;
}

// why Save cannot run now, nullptr: it can
const char* notNow()
{
    if (rc::ld32(GameMode) != 1 || rc::ld32(RaceType) != 0)
        return "not career free roam";
    if (!rc::ld8(ProfileName + 0x20))
        return "no profile loaded";
    if (!mprace_car_ok())
        return "no car of the career's own yet";
    if (roam_vita_in_lobby())
        return "in a race lobby";
    if (s_save.pending || career_fe_active("MC_Main.fng"))
        return "a save runs";
    const reg32 car = playerCar();
    if (!car)
        return "no car";
    // No "standing still" rule (nfsu2-web greys Save out at 3.6 km/h or faster): the Vita's pause comes up mid-drive,
    // and the world's next load puts the car at the kept place standing, whatever its speed was.
    for (reg32 i = 0; i < 3; ++i)
    {
        const float p = rc::ldf32(car + CarPlace + 4 * i);
        if (!std::isfinite(p) || std::fabs(p) > PlaceMax)
            return "no place on the map";
    }
    return nullptr;
}

// Replay's class's action: Save's Accept saves (the call returns here); Replay's and Photo's as the game has them.
void replayAction(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 it = cpu.ecx, pkg = rc::ld32(cpu.esp + 4), msg = rc::ld32(cpu.esp + 8);
    if (!committed(it, ItemLabel + 4) || rc::ld32(it) != ReplayClass || rc::ld32(it + ItemLabel) != LabelSave)
    {
        s_replayAction(app, cpu);
        return;
    }
    if (msg == Accept && !rc::ld8(it + ItemGrey))
    {
        if (const char* why = notNow())
            pf::logInfo("career: pause Save not now (%s)", why);
        else
        {
            const reg32 car = playerCar(), k = Career;
            s_save.keepWas = rc::ld8(k + SpotSet);
            float city[3];
            uint16_t cityHeading = 0;
            if (travel_city(city, &cityHeading))
            {
                // on a race track's map (the phone's Tracks): the city's place the car left; a save loads in the city
                for (reg32 i = 0; i < 3; ++i)
                    rc::store<float>(k + Spot + 4 * i, city[i]);
                rc::store<uint16_t>(k + SpotHeading, cityHeading);
            }
            else
            {
                for (reg32 i = 0; i < 3; ++i)
                    rc::store<float>(k + Spot + 4 * i, rc::ldf32(car + CarPlace + 4 * i));
                rc::store<uint16_t>(k + SpotHeading, rc::ld16(car + CarHeading));
            }
            rc::st8(k + SpotSet, 1);
            const reg32 mgr = rc::ld32(McManager), lib = committed(mgr, 0x60) ? rc::ld32(mgr + 0x5C) : 0;
            if (rc::ld8(Autosave) && lib)
            {
                rc::st8(mgr + 6, 1);    // no "overwrite?", whose No turns Autosave off
                callGuest(app, cpu, LibFlags, lib, { 1, LibAsked });
            }
            s_save.pending = true;
            s_save.at = s_frame;
            pf::logInfo("career: pause Save at %.1f %.1f %.1f, the save screen", double(rc::ldf32(k + Spot)),
                        double(rc::ldf32(k + Spot + 4)), double(rc::ldf32(k + Spot + 8)));
            callGuest(app, cpu, McJob, 0, { pkg, pkg, JobSave, 0, 0, 0, 0 });
        }
    }
    cpu.esp += 4 + 0x14;    // thiscall, 5 arguments
}


// ---- race again ------------------------------------------------------------------------------------------------------

const reg32 Races         = 0x008383E0;   // the career's races, RaceSize each, [NRaces] of them
const reg32 NRaces        = 0x008383E4;
const reg32 RaceSize      = 0x88;
const reg32 RaceHash      = 0x08;
const reg32 RaceSuv       = 0x0D;         // 1: an SUV race (the game offers it only with an SUV)
const reg32 RaceIcon      = 0x34;         // 2: offered by the refresh's own rules (0x513510)
const reg32 RaceStage     = 0x37;         // signed byte: the stage it belongs to (0 the prologue)
const reg32 RaceHidden    = 0x7F;
const reg32 RaceSpecial   = 0x04CCE3E1;   // the one race the refresh never offers by itself
const reg32 CareerStage   = 0x7AF8;       // the current stage
const reg32 CareerOpen    = 0x71C8;       // the open races: 64 race pointers, 0 free
const reg32 OpenSlots     = 64;
const reg32 CareerRace    = 0x8730;       // the race being run
const int   PickMax       = 3;            // "a few at a time"
const int   EligibleMax   = 256;

int s_againOn = -1;
int s_againCount = PickMax;
bool s_replay = false;                     // the race being run was won before it started
uint32_t s_seed = 0x9E3779B9u;

bool againOn()
{
    if (s_againOn < 0)
    {
        const char* v = roam_opt("NFSU2_RACE_AGAIN");
        s_againOn = v && (!strcmp(v, "1") || !strcasecmp(v, "on") || !strcasecmp(v, "true"));
        if (const char* n = roam_opt("NFSU2_RACE_AGAIN_COUNT"))
        {
            const int c = atoi(n);
            if (c >= 1 && c <= 8)
                s_againCount = c;
        }
        pf::logInfo("career: race again %s", s_againOn ? "on" : "off");
    }
    return s_againOn != 0;
}

// the race's record's state (1 won, 2 running, 3 declined, 4 lost), -1 none
int recordState(reg32 hash)
{
    const reg32 n = rc::ld32(Career + CareerNEvents);
    if (n > CareerMaxEvents)
        return -1;
    for (reg32 i = 0; i < n; ++i)
    {
        const reg32 r = Career + CareerEvents + 8 * i;
        if (rc::ld32(r) == hash)
            return rc::ld8(r + 6);
    }
    return -1;
}

void setRecordState(reg32 hash, uint8_t state)
{
    const reg32 n = rc::ld32(Career + CareerNEvents);
    for (reg32 i = 0; i < n && n <= CareerMaxEvents; ++i)
    {
        const reg32 r = Career + CareerEvents + 8 * i;
        if (rc::ld32(r) == hash)
        {
            rc::st8(r + 6, state);
            return;
        }
    }
}

uint32_t nextRandom()
{
    s_seed ^= s_seed << 13;
    s_seed ^= s_seed >> 17;
    s_seed ^= s_seed << 5;
    return s_seed;
}

// after the game's refresh: a few won races of the finished stages in the open races' free slots
void offerAgain()
{
    if (rc::ld32(GameMode) != 1)
        return;
    const reg32 races = rc::ld32(Races), n = rc::ld32(NRaces);
    const int stage = int(rc::ld32(Career + CareerStage));
    if (!races || n > 1024 || stage < 2 || stage > 6 || !committed(races, n * RaceSize))
        return;
    reg32 eligible[EligibleMax];
    int count = 0;
    for (reg32 i = 0; i < n && count < EligibleMax; ++i)
    {
        const reg32 r = races + i * RaceSize;
        const int s = int8_t(rc::ld8(r + RaceStage));
        const reg32 h = rc::ld32(r + RaceHash);
        if (s < 1 || s >= stage || rc::ld8(r + RaceHidden) || rc::ld8(r + RaceSuv) == 1 || rc::ld8(r + RaceIcon) == 2 ||
            h == RaceSpecial || recordState(h) != 1)
            continue;
        bool open = false;
        for (reg32 k = 0; k < OpenSlots && !open; ++k)
            open = rc::ld32(Career + CareerOpen + 4 * k) == r;
        if (!open)
            eligible[count++] = r;
    }
    s_seed ^= s_frame * 2654435761u + 1;
    int added = 0;
    for (reg32 k = 0; k < OpenSlots && added < s_againCount && count > 0; ++k)
    {
        if (rc::ld32(Career + CareerOpen + 4 * k))
            continue;
        const int j = int(nextRandom() % uint32_t(count));
        rc::st32(Career + CareerOpen + 4 * k, eligible[j]);
        eligible[j] = eligible[--count];
        ++added;
    }
    if (added)
        pf::logInfo("career: race again, %d won race%s of stages 1-%d back on the map (%d more to come)", added,
                    added == 1 ? "" : "s", stage - 1, count);
}
}

namespace native
{

// the shops' career check of a part (cdecl: filter, slot, part): a unique part for every car once Caleb is beaten
void sub_515500(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 filter = rc::ld32(cpu.esp + 4), part = rc::ld32(cpu.esp + 12);
    sub_515500_guest(app, cpu);
    if ((cpu.eax & 0xFF) || !(filter & FilterStage) || !committed(part, PartLevel + 1))
        return;
    if ((rc::ld8(part + PartLevel) >> 5) != LevelUnique || !calebBeaten())
        return;
    cpu.eax = (cpu.eax & ~0xFFu) | 1u;
    static bool s_said = false;
    if (!s_said)
    {
        s_said = true;
        pf::logInfo("career: Caleb beaten, the unique visual parts are in every car's shops");
    }
}


// the career's refresh of the open races (thiscall Career): Race again's picks after the game's own
void sub_527d30(win32::WinApplication* app, x86::CPU& cpu)
{
    sub_527d30_guest(app, cpu);
    if (againOn())
        offerAgain();
}

// StartRace (thiscall Career, race): a won race run again is a replay
void sub_541160(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 race = rc::ld32(cpu.esp + 4);
    s_replay = false;
    if (committed(race, RaceSize) && againOn())
    {
        const int s = int8_t(rc::ld8(race + RaceStage));
        s_replay = s >= 1 && s < int(rc::ld32(Career + CareerStage)) && recordState(rc::ld32(race + RaceHash)) == 1;
        if (s_replay)
            pf::logInfo("career: race again, a replay of a stage %d race", s);
    }
    sub_541160_guest(app, cpu);
}

// after a race (thiscall Career, stage differs, movie name out; ret 8): its outro movie, or Scene07 in stage 2; none
// after a replay
void sub_513a50(win32::WinApplication* app, x86::CPU& cpu)
{
    if (s_replay && rc::ld32(Career + CareerRace))
    {
        s_replay = false;
        cpu.eax &= ~0xFFu;
        cpu.esp += 4 + 8;
        return;
    }
    s_replay = false;
    sub_513a50_guest(app, cpu);
}

// a race card's No (thiscall Career, race; ret 4): the race's record "declined" (3); a won race stays won
void sub_5138f0(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 race = rc::ld32(cpu.esp + 4);
    const reg32 h = committed(race, RaceSize) ? rc::ld32(race + RaceHash) : 0;
    const bool won = h && recordState(h) == 1;
    sub_5138f0_guest(app, cpu);
    if (won)
    {
        setRecordState(h, 1);
        pf::logInfo("career: a won race's card answered No, still won");
    }
}
}

namespace careerxyz
{

void configure(win32::WinApplication& app)
{
    s_replayAction = app.replaceMethod(ReplayAction, replayAction);
}

void afterAddOption(win32::WinApplication* app, x86::CPU& cpu, reg32 menu, reg32 item)
{
    if (!committed(item, ItemLabel + 4) || rc::ld32(item) != ExploreClass || rc::ld32(item + ItemLabel) != LabelExplore)
        return;
    if (rc::ld32(GameMode) != 1 || rc::ld32(RaceType) != 0)
        return;
    const reg32 save = callGuest(app, cpu, OperatorNew, 0, { ItemBytes });
    if (!save)
        return;
    callGuest(app, cpu, ItemConstructor, save, { IconSave, LabelSave, 0 });
    rc::st32(save, ReplayClass);
    const char* why = notNow();
    rc::st8(save + ItemGrey, why ? 1 : 0);
    callGuest(app, cpu, AddOption, menu, { save });
    pf::logInfo("career: the pause menu's Save%s%s", why ? ", greyed out: " : "", why ? why : "");
}

void frame()
{
    ++s_frame;
    if (!s_save.pending)
        return;
    const bool up = rc::ld32(McJobWord) || career_fe_active("MC_Main.fng");
    if ((up || s_frame - s_save.at < 10) && s_frame - s_save.at < WaitFrames)
        return;
    rc::st8(Career + SpotSet, uint8_t(s_save.keepWas));
    s_save.pending = false;
    pf::logInfo("career: pause Save %s", up ? "screen still up after 2 minutes" : "over");
}

bool saving()
{
    return s_save.pending;
}

}

}

extern "C" int careerxyz_saving(void)
{
    return ug2::careerxyz::saving();
}
