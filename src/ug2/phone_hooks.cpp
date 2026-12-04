// The phone's pages of ours (revived/roam/phone_vita.c: Friends, Nearby, Races) in the game's own Cingular SMS screen,
// UI_SMS_Mailbox.fng. Natives around the game's own functions:
//   0x4E1BF0  the screen's constructor (thiscall, 1 arg, ret 4): our categories appended after it
//   0x4CC900  its message list rebuilt for the current category (thiscall, no args): our rows after it, on our pages
//   0x4B2040  its rows' envelopes (thiscall, no args): our status dots after it, on our pages
//   0x4CCC10  its NotificationMessage (thiscall msg + 3, ret 0x10): Cross joins on our pages, Delete does nothing
// Each runs the game's own function; phone_vita.c's guest calls go through roam_win_call on this CPU
// (freeroam::GuestScope).
#include <freeroam.h>
#include "psbar.h"
#include <lib/winapp.h>
#include <recomp.h>

extern "C"
{
extern uint8_t* nfsu2_guest_base;
void phone_screen_before(void);
void phone_screen_made(uint32_t scr);
void phone_rebuilt(uint32_t scr);
void phone_dots(uint32_t scr);
int phone_message(uint32_t scr, uint32_t msg, int* back);
}

namespace ug2
{

void sub_4e1bf0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_4cc900_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_4b2040_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_4ccc10_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

namespace
{
void base()
{
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
}
}

void sub_4e1bf0(win32::WinApplication* app, x86::CPU& cpu)
{
    base();
    const uint32_t scr = cpu.ecx;
    phone_screen_before();
    sub_4e1bf0_guest(app, cpu);
    freeroam::GuestScope scope(app, cpu);
    phone_screen_made(scr);
}

void sub_4cc900(win32::WinApplication* app, x86::CPU& cpu)
{
    base();
    const uint32_t scr = cpu.ecx;
    sub_4cc900_guest(app, cpu);
    {
        freeroam::GuestScope scope(app, cpu);
        phone_rebuilt(scr);
    }
    psbar::refreshInGame(app, cpu);   // (our pages' prompts, or the game's again)
}

void sub_4b2040(win32::WinApplication* app, x86::CPU& cpu)
{
    base();
    const uint32_t scr = cpu.ecx;
    sub_4b2040_guest(app, cpu);
    freeroam::GuestScope scope(app, cpu);
    phone_dots(scr);
}

void sub_4ccc10(win32::WinApplication* app, x86::CPU& cpu)
{
    base();
    const uint32_t scr = cpu.ecx;
    const uint32_t msg = rc::ld32(cpu.esp + 4);
    int back = 0;
    int ours;
    {
        freeroam::GuestScope scope(app, cpu);
        ours = phone_message(scr, msg, &back);
    }
    if (!ours)
    {
        sub_4ccc10_guest(app, cpu);
        return;
    }
    if (back)
    {
        // the game's own Back: the phone closes (the join goes on in free roam)
        rc::st32(cpu.esp + 4, 0x911AB364u);
        sub_4ccc10_guest(app, cpu);
        return;
    }
    cpu.esp += 4 + 0x10;   // (ret 0x10: the return address' place and the 4 arguments)
}

}

}
