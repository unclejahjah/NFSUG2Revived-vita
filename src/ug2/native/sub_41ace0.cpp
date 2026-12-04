// Native sub_41ace0 (the outrun challengers' manager asking whether an outrun is due, thiscall, no arguments: the
// career's 0x500CB0, then its three tuners' rides set up): on a race track's map (the phone's Tracks, travel_vita.c)
// no: the tuners stay in the city and the manager waits until the car is back there (nfsu2-web travel.c).
#include <native/common.h>

extern "C" int travel_no_outruns(void);

namespace ug2
{

void sub_41ace0_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_41ace0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (travel_no_outruns())
    {
        cpu.eax &= ~0xffu;
        cpu.esp += 4;   // ret
        return;
    }
    sub_41ace0_guest(app, cpu);
}

}

}
