// CustomizeNeonMenu::Setup 0x548010 (thiscall): NFSU2 Unlimiter's own menu with EnableExtraCustomization.

#include "../mods_runtime.h"
#include "../unlimiter.h"
#include <native/common.h>

namespace ug2
{

void sub_548010_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_53bc90(win32::WinApplication* app, x86::CPU& cpu);
void sub_50b8a0(win32::WinApplication* app, x86::CPU& cpu);
void sub_4954e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_495460(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

namespace
{

typedef x86::reg32 reg32;
typedef void (*Guest)(win32::WinApplication*, x86::CPU&);

bool call(win32::WinApplication* app, x86::CPU& cpu, Guest callee, std::initializer_list<reg32> words)
{
    const reg32 saved = cpu.esp;
    for (const reg32* w = words.end(); w != words.begin();)
    {
        cpu.esp -= 4;
        rc::st32(cpu.esp, *--w);
    }
    cpu.esp -= 4;
    callee(app, cpu);
    cpu.esp = saved;
    return !cpu.terminate;
}

reg32 hash(const char* text)
{
    reg32 h = 0xffffffff;
    for (const unsigned char* c = reinterpret_cast<const unsigned char*>(text); *c; ++c)
        h = h * 33 + *c;
    return h;
}

const reg32 TopOrFullScreenRide = 0x8371b0;

}

void sub_548010(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_548010_guest(app, cpu);
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: CustomizeNeonMenu_Setup, per-car [Specialties]
    const reg32 menu = cpu.ecx, package = rc::ld32(menu + 4);
    const std::string car = unlimiter::carTypeName(int32_t(rc::ld32(TopOrFullScreenRide)));
    const unlimiter::ModIni carIni(unlimiter::CarDataFolder + car + ".ini"), general(unlimiter::GeneralFile);
    auto option = [&](const char* key) {
        return carIni.readInteger("Specialties", key, general.readInteger("Specialties", key, 1)) != 0;
    };
    auto add = [&](reg32 slot, const char* icon, const char* text) {
        cpu.ecx = menu;
        return call(app, cpu, sub_53bc90, { slot, hash(icon), hash(text), 0xffffffff });
    };
    rc::st32(menu + 0x28, hash("HELP_CARSPECIALTIES_NEON_SELECT"));
    if (!add(154, "NEON_ICON_BASE", "UI_ICE_NEON_UNDERCAR"))
        return;
    if (option("EngineNeon") && !add(155, "NEON_ICON_ENGINE", "UI_ICE_NEON_ENGINE"))
        return;
    if (option("CabinNeon") && (!add(156, "NEON_ICON_CABIN", "UI_ICE_NEON_CABIN") ||
                                !add(158, "NEON_ICON_CABIN_CONFIGURE", "UI_ICE_NEON_CABIN_LAYOUT")))
        return;
    if (option("TrunkNeon") && !add(157, "NEON_ICON_TRUNK", "UI_ICE_NEON_TRUNK"))
        return;
    if (!call(app, cpu, sub_50b8a0, { package }))
        return;
    const reg32 last = cpu.eax, scroller = menu + 0x4c;
    cpu.ecx = scroller;
    const reg32 saved = cpu.esp;
    cpu.esp -= 4;
    rc::st32(cpu.esp, last);
    ::native::callGuest(app, cpu, rc::ld32(rc::ld32(scroller) + 0x20));
    cpu.esp = saved;
    if (cpu.terminate)
        return;
    if (!call(app, cpu, sub_4954e0, { package, 0x5978fc5f }))
        return;
    if (!call(app, cpu, sub_495460, { package, 0x42adb44c, hash("CUSTOMIZE_TITLE_INTERIORS_SHOP") }))
        return;
    cpu.esp += 4;
}

}

}
