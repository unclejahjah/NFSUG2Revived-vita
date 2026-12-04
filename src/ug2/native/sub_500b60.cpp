// Native sub_500b60 (the career's "is there a map?", thiscall, no arguments: al 1 in career free roam): for the World
// Map key (the call at 0x602EEA, RETURN_ADDRESS_SITES) on a race track's map (the phone's Tracks, travel_vita.c) no
// map: the World Map is the city's, as in Quick Race's Free Run where M does nothing (nfsu2-web travel.c).
#include <native/common.h>

extern "C" int travel_no_map(void);

namespace ug2
{

void sub_500b60_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_500b60(win32::WinApplication* app, x86::CPU& cpu)
{
    const x86::reg32 MapKeyReturn = 0x00602EEF;   // after the call at 0x602EEA
    const bool key = rc::ld32(cpu.esp) == MapKeyReturn;
    if (key)
        rc::st32(cpu.esp, 0);
    sub_500b60_guest(app, cpu);
    if (key && !cpu.terminate && travel_no_map())
        cpu.eax &= ~0xffu;
}

}

}
