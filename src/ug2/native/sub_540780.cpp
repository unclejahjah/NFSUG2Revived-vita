// Native sub_540780 (free roam's setup, no arguments): nfsu2.xyz's Tracks (src/lib/winapi/revived/roam/travel_vita.c,
// from nfsu2-web travel.c): before the game's, a trip's start (or the city's place when the game itself loads free roam
// again on a race track's map); after it (which wrote track 4000), the trip's track.
#include <native/common.h>

extern "C"
{
extern uint8_t* nfsu2_guest_base;
void travel_presetup(void);
void travel_setup(void);
}

namespace ug2
{

void sub_540780_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_540780(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
    travel_presetup();
    sub_540780_guest(app, cpu);
    if (!cpu.terminate)
        travel_setup();
}

}

}
