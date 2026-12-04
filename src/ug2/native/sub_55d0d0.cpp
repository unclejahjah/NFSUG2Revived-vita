// ChoosePaintScreen::ScrollPaintTypes 0x55D0D0 (thiscall, ret 4): NFSU2 Unlimiter's, with HOSE and MUFFLER paints.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_55d0d0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_51cf70(win32::WinApplication* app, x86::CPU& cpu);
void sub_548630(win32::WinApplication* app, x86::CPU& cpu);
void sub_4954e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_495520(win32::WinApplication* app, x86::CPU& cpu);
void sub_537c00(win32::WinApplication* app, x86::CPU& cpu);
void sub_55c1f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_514280(win32::WinApplication* app, x86::CPU& cpu);
void sub_542600(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

const reg32 Gloss = 0x2daab07, Metal = 0x3437a52, Pearl = 0x3797533, Hose = 0x16bdce, Muffler = 0x66350f0;

reg32 previous(reg32 type)
{
    switch (type)
    {
    case Gloss: return Muffler;
    case Metal: return Gloss;
    case Pearl: return Metal;
    case Hose: return Pearl;
    case Muffler: return Hose;
    default: return type;
    }
}

reg32 next(reg32 type)
{
    switch (type)
    {
    case Gloss: return Metal;
    case Metal: return Pearl;
    case Pearl: return Hose;
    case Hose: return Muffler;
    case Muffler: return Gloss;
    default: return type;
    }
}

bool scroll(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 screen = cpu.ecx, message = argument(cpu, 0), package = rc::ld32(screen + 4);
    const reg32 current = rc::ld32(screen + 0x174);
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: ChoosePaintScreen_ScrollPaintTypes, five paint types
    if (message == 0x5073ef13)
        rc::st32(screen + 0x174, previous(current));
    else if (message == 0xd9feec59)
        rc::st32(screen + 0x174, next(current));
    if (rc::ld32(screen + 0x174) == current)
        return true;
    const reg32 highlighted = rc::ld32(screen + 0x168);
    if (highlighted && rc::ld32(highlighted + 16) &&
        !call(app, cpu, sub_51cf70, { rc::ld32(highlighted + 16), unlimiter::guestText("Unhighlight"), 1 }))
        return false;
    if (!call(app, cpu, sub_548630, {}, screen))
        return false;
    if (rc::ld32(screen + 0x158) == screen + 0x158)
    {
        if (!call(app, cpu, sub_4954e0, { package, 0x9ba6d658 }) ||
            !call(app, cpu, sub_537c00, { package, 0x23a43844, unlimiter::guestText("SHOW"), 1 }))
            return false;
        if (rc::ld32(FEDatabase) == 1 && !call(app, cpu, sub_4954e0, { package, 0x13c45e }))
            return false;
        return callVirtual(app, cpu, screen, 0x10, {});
    }
    if (!call(app, cpu, sub_495520, { package, 0x9ba6d658 }) ||
        !call(app, cpu, sub_537c00, { package, 0x9ba6d658, unlimiter::guestText("BLINK"), 1 }) ||
        !call(app, cpu, sub_537c00, { package, 0x23a43844, unlimiter::guestText("HIDE"), 1 }))
        return false;
    if (rc::ld32(FEDatabase) == 1 && !call(app, cpu, sub_495520, { package, 0x13c45e }))
        return false;
    const reg32 chosen = rc::ld32(screen + 0x168), selected = rc::ld32(screen + 0x58);
    if (!chosen || !selected)
        return callVirtual(app, cpu, screen, 0x10, {});
    if (!call(app, cpu, sub_55c1f0, { rc::ld32(selected + 0x48), rc::ld32(chosen + 8) }, CarCustomizeManager0))
        return false;
    const reg32 object = rc::ld32(rc::ld32(screen + 0x168) + 16);
    if (object && !call(app, cpu, sub_51cf70, { object, unlimiter::guestText("Highlight"), 1 }))
        return false;
    if (!call(app, cpu, sub_514280, { rc::ld32(rc::ld32(screen + 0x58) + 0x48), rc::ld32(rc::ld32(screen + 0x168) + 8) },
              ThePlayerCareer) ||
        !call(app, cpu, sub_542600, { package, unlimiter::guestText("CASH"), unlimiter::guestText("%$d"), cpu.eax }))
        return false;
    return callVirtual(app, cpu, screen, 0x10, {});
}

}

void sub_55d0d0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_55d0d0_guest(app, cpu);
        return;
    }
    if (scroll(app, cpu))
        cpu.esp += 8;
}

}

}
