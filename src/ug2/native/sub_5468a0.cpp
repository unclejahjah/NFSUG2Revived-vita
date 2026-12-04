// RimsBrowser::RefreshHeader 0x5468A0 (thiscall): NFSU2 Unlimiter's RimsBrowser_RefreshHeader (HideBrandName).

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_5468a0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_51f7e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_538080(win32::WinApplication* app, x86::CPU& cpu);
void sub_610000(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b4e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_4ffa80(win32::WinApplication* app, x86::CPU& cpu);
void sub_50e960(win32::WinApplication* app, x86::CPU& cpu);
void sub_537be0(win32::WinApplication* app, x86::CPU& cpu);
void sub_537b80(win32::WinApplication* app, x86::CPU& cpu);
void sub_514280(win32::WinApplication* app, x86::CPU& cpu);
void sub_4954e0(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

bool unlimiterRimBrandFlag(x86::reg32 brand, const char* key);

using namespace unl;

namespace
{

const reg32 LanguageHash = 0x4732da07, InnerRadius = 0xeb0101e2, BrandNameHash = 0x839bbc, Cost = 0x380b632;

bool refresh(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 browser = cpu.ecx;
    if (!call(app, cpu, sub_51f7e0, {}, browser + 0x150) ||
        !call(app, cpu, sub_538080, { 1, rc::ld32(browser + 0x210), cpu.eax }, browser + 0x1b4))
        return false;
    reg32 part = rc::ld32(rc::ld32(rc::ld32(browser + 0x58) + 0x4c) + 8);
    if (!call(app, cpu, sub_610000, {}, part))
        return false;
    reg32 name = cpu.eax;
    if (!call(app, cpu, sub_61b4e0, { LanguageHash }, part))
        return false;
    if (cpu.eax & 0xff)
    {
        if (!call(app, cpu, sub_61b500, { LanguageHash, 0 }, part) || !call(app, cpu, sub_4ffa80, { cpu.eax }))
            return false;
        name = cpu.eax;
    }
    const reg32 brand = rc::ld32(BrandNameHash);
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: HideBrandName of _RimBrands.ini drops the brand
    if (unlimiterRimBrandFlag(brand, "HideBrandName"))
    {
        if (!call(app, cpu, sub_537be0, { rc::ld32(browser + 0x134), unlimiter::guestText("%s"), name }))
            return false;
    }
    else
    {
        if (!call(app, cpu, sub_50e960, { brand }, CarCustomizeManager0) ||
            !call(app, cpu, sub_537be0, { rc::ld32(browser + 0x134), unlimiter::guestText("%s %s"), cpu.eax, name }))
            return false;
    }
    if (rc::ld32(browser + 0x154) == browser + 0x154)
        return true;
    part = rc::ld32(rc::ld32(browser + 0x15c) + 0x2c);
    if (!call(app, cpu, sub_61b4e0, { LanguageHash }, part))
        return false;
    const bool hasLanguage = cpu.eax & 0xff;
    const reg32 package = rc::ld32(browser + 4);
    if (!call(app, cpu, sub_61b500, { InnerRadius, 0 }, part))
        return false;
    const reg32 inner = reg32(int32_t(int8_t(cpu.eax)));
    // The game's own bug, kept: with LANGUAGEHASH the hash goes to %s.
    if (!(hasLanguage ? call(app, cpu, sub_61b500, { LanguageHash, 0 }, part) : call(app, cpu, sub_610000, {}, part)))
        return false;
    if (!call(app, cpu, sub_537b80, { package, 0xd28b9316, unlimiter::guestText("%s %d\""), cpu.eax, inner }))
        return false;
    if (rc::ld32(FEDatabase) == 1)
        return call(app, cpu, sub_514280, { 29, part }, ThePlayerCareer) &&
               call(app, cpu, sub_537b80, { package, Cost, unlimiter::guestText("%d"), cpu.eax });
    return call(app, cpu, sub_4954e0, { package, Cost });
}

}

void sub_5468a0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization || unlimiter::rimBrandCount() == -1)
    {
        sub_5468a0_guest(app, cpu);
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: RimsBrowser_RefreshHeader
    if (refresh(app, cpu))
        cpu.esp += 4;
}

}

}
