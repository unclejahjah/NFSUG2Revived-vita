// Native sub_600090 (the HUD parts' bits, thiscall Player -> eax the low bits, edx the high ones): from Player::Update's
// HUD step (the call at 0x600595, RETURN_ADDRESS_SITES), the Bank and the top-left box only when they say something, as
// nfsu2.xyz has them (nfsu2-web hudbank.c; src/lib/winapi/revived/roam/hudbank_vita.c).
#include <native/common.h>

extern "C"
{
extern uint8_t* nfsu2_guest_base;
uint32_t hudbank_step(uint32_t pl, uint32_t edx);
}

namespace ug2
{

void sub_600090_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_600090(win32::WinApplication* app, x86::CPU& cpu)
{
    const x86::reg32 HookReturn = 0x0060059A;   // after the call at 0x600595
    const bool step = rc::ld32(cpu.esp) == HookReturn;
    if (step)
        rc::st32(cpu.esp, 0);
    const x86::reg32 player = cpu.ecx;
    sub_600090_guest(app, cpu);
    if (!step || cpu.terminate)
        return;
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
    cpu.edx = hudbank_step(player, cpu.edx);
}

}

}
