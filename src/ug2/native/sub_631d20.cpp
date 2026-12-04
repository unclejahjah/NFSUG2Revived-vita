// RideInfo::SetPart 0x631D20 (thiscall, ret 8): NFSU2 Unlimiter's RideInfo_SetPart with EnableExtraCustomization.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_631d20_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_61bcd0(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_631d20(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_631d20_guest(app, cpu);
        return;
    }
    const x86::reg32 ride = cpu.ecx, slot = argument(cpu, 0), part = argument(cpu, 1);
    const x86::reg32 at = ride + 4 * (356 + slot), previous = ride ? rc::ld32(at) : 0;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: RideInfo_SetPart, every slot but HOOD_UNDER
    if (ride && slot != 25)
    {
        rc::st32(at, part);
        if (!unl::call(app, cpu, sub_61bcd0, {}, ride))
            return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: deviation: eax the previous part (mod: undefined)
    cpu.eax = previous;
    cpu.esp += 12;
}

}

}
