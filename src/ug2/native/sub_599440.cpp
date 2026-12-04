// Native sub_599440 (cdecl, chunk), LoaderPerformanceConfigChunk: the translated loader, then NFSU2 Unlimiter's fill-up.

#include "../unlimiter.h"
#include <native/common.h>

namespace ug2
{

void sub_599440_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_599440(win32::WinApplication* app, x86::CPU& cpu)
{
    const x86::reg32 id = rc::ld32(argument(cpu, 0));
    sub_599440_guest(app, cpu);
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] PerformanceConfigFixCodeCave 0x5994BB: both exits of the config branch
    if (!cpu.terminate && id == 0x80034a30)
        unlimiter::fillPerformanceConfig();
}

}

}
