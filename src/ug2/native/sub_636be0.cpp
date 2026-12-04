// Native sub_636be0 (the car part database's bChunkLoader, cdecl (chunk)): the chunk 0x80034602 goes to the game's
// loader as a copy with Art Factory 28 to 34 in it when the vinyl packs are there, as nfsu2.xyz has them (nfsu2-web
// vinylpacks.c; src/lib/winapi/revived/roam/vinylpacks_vita.c). The caller's argument is put back after the call.
#include <native/common.h>

extern "C"
{
extern uint8_t* nfsu2_guest_base;
uint32_t vinylpacks_grow(uint32_t chunk);
}

namespace ug2
{

void sub_636be0_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_636be0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
    const x86::reg32 slot = cpu.esp + 4, chunk = rc::ld32(slot);
    const x86::reg32 copy = vinylpacks_grow(chunk);
    if (copy)
        rc::st32(slot, copy);
    sub_636be0_guest(app, cpu);
    if (copy)
        rc::st32(slot, chunk);
}

}

}
