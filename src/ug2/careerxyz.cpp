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
#include "careerxyz.h"
#include <platform/log.h>
#include <recomp.h>
#include <cmath>
#include <cstring>
#include <strings.h>

extern "C"
{
int career_fe_active(const char* name);       // mp/mp_vita.c
int mprace_car_ok(void);                      // mp/mprace.c: the career has a car of its own
int roam_vita_in_lobby(void);                 // roam_game.c
int travel_city(float p[3], uint16_t* h);    // travel_vita.c: on a race track's map, the city's place the car left
}

namespace ug2
{

void sub_515500_guest(win32::WinApplication* app, x86::CPU& cpu);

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
