// Native sub_43dc30 (strcmp, cdecl (a, b)): the race flow step's (0x581820) two compares of the region the next track
// is in with the loaded one's (the calls at 0x581891 and 0x58194A, RETURN_ADDRESS_SITES). The same region takes the
// short way, which keeps the region's L4RA.BUN in memory; a mod pack that changes the city's map for free roam only
// (MODPACKS/TUNNEL: the Open Construction Tunnel, nfsu2.xyz's, whose PC plugin keeps races on the original map) needs
// the region read again when the game goes between free roam (track 4000) and a race, so then the compare says
// "another region": the full load, a Loading screen, and the file gate below picks the city's map for it.
// The phone's Tracks (travel_vita.c) wants the same for a trip between two spots of one race track's map, whose
// short way would leave the car where it is.
#include <native/common.h>
#include <lib/file.h>
#include <platform/log.h>
#include <cstring>

extern "C" int travel_full(int last);

namespace ug2
{

void sub_43dc30_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace
{

const x86::reg32 RaceParameters = 0x89e7a0;   // +0: the track
const x86::reg32 FreeRoamTrack = 4000;
const char* const CityMap = "tracks/l4ra.bun";

int s_loaded = -1;   // the city's map in memory: 1 the pack's, 0 the game's, -1 not known

// The file gate: the city's region file is the pack's only for free roam.
bool cityGate(const char* relative)
{
    if (strcmp(relative, CityMap) != 0)
        return true;
    const bool roam = rc::ld32(RaceParameters) == FreeRoamTrack;
    s_loaded = roam ? 1 : 0;
    pf::logInfo("tunnel: the city's map for %s (track %u): %s", roam ? "free roam" : "a race",
                unsigned(rc::ld32(RaceParameters)), roam ? "the mod pack's" : "the game's own");
    return roam;
}

const bool s_gate = (win32::File::setSpliceGate(&cityGate), true);

}

namespace native
{

void sub_43dc30(win32::WinApplication* app, x86::CPU& cpu)
{
    const x86::reg32 FirstReturn = 0x00581896, SecondReturn = 0x0058194f;   // after the calls at 0x581891, 0x58194A
    const x86::reg32 ret = rc::ld32(cpu.esp);
    const bool step = ret == FirstReturn || ret == SecondReturn;
    if (step)
        rc::st32(cpu.esp, 0);
    // the next track: the first compare's is in edi (0x58187A), the second's the race parameters' (0x581939)
    const x86::reg32 track = ret == FirstReturn ? cpu.edi : rc::ld32(RaceParameters);
    sub_43dc30_guest(app, cpu);
    (void)s_gate;
    if (step && !cpu.terminate && travel_full(ret == SecondReturn ? 1 : 0))
    {
        cpu.eax = 1;
        return;
    }
    if (!step || cpu.terminate || cpu.eax != 0 || s_loaded < 0 || !win32::File::hasSplice(CityMap))
        return;
    const int want = track == FreeRoamTrack ? 1 : 0;
    if (want == s_loaded)
        return;
    cpu.eax = 1;
    if (ret == SecondReturn)
        pf::logInfo("tunnel: track %u wants the city's %s map: the region is read again", unsigned(track),
                    want ? "free roam" : "original");
}

}

}
