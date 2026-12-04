// Native sub_545920 (PartSelectionScreen's category add, thiscall screen (category, icon, label), ret 0xC): after the
// game's last vinyl category, Sponsor (0x16), the vinyls of the game's hidden category 0x1C ("Special": STREET REAPER,
// D3, JAPAN TUNING, SHINESTREET, CHINGY, CAPONE, DAVID CHOE, SNOOP DOGG, THE DOORS) for a car that has pictures of
// them, as nfsu2.xyz has them (nfsu2-web runtime/vinylcat.c; src/lib/winapi/revived/roam/vinylcat_vita.c).
#include <freeroam.h>
#include <native/common.h>

extern "C"
{
extern uint8_t* nfsu2_guest_base;
void vinylcat_after_sponsor(uint32_t scr);
}

namespace ug2
{

void sub_545920_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_545920(win32::WinApplication* app, x86::CPU& cpu)
{
    const x86::reg32 scr = cpu.ecx, category = argument(cpu, 0);
    sub_545920_guest(app, cpu);
    const x86::reg32 Sponsor = 0x16;
    if (category != Sponsor || cpu.terminate)
        return;
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
    const x86::CPU saved = cpu;
    {
        freeroam::GuestScope scope(app, cpu);
        vinylcat_after_sponsor(scr);
    }
    cpu = saved;
}

}

}
