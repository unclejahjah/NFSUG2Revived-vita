// ChooseRimBrand::Setup 0x546520 (thiscall): NFSU2 Unlimiter's ChooseRimBrand_Setup with _RimBrands.ini's brands.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_546520_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_5463b0(win32::WinApplication* app, x86::CPU& cpu);
void sub_6102f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_50b8a0(win32::WinApplication* app, x86::CPU& cpu);
void sub_50b8c0(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

bool lastButton(win32::WinApplication* app, x86::CPU& cpu, reg32 package, reg32* button)
{
    if (!call(app, cpu, sub_50b8a0, { package }))
        return false;
    *button = cpu.eax;
    return true;
}

bool setup(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 menu = cpu.ecx, package = rc::ld32(menu + 4), scroller = menu + 0x4c;
    if (!call(app, cpu, sub_5463b0, { hash("STOCK"), hash("VISUAL_RIMS_BRAND_STOCK"), hash("RIMS_BRAND_STOCK") }, menu))
        return false;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: Brand0..BrandN; deviation: names as text, not formats
    const unlimiter::ModIni ini(unlimiter::RimBrandsFile);
    const int count = ini.readInteger("RimBrands", "NumberOfRimBrands", -1);
    for (int i = 0; i <= count; ++i)
    {
        const std::string section = "Brand" + std::to_string(i);
        const std::string name = ini.readString(section.c_str(), "BrandName", "");
        const std::string icon = ini.readString(section.c_str(), "Texture", "");
        const std::string text = ini.readString(section.c_str(), "String", "");
        if (!call(app, cpu, sub_5463b0, { hash(name), hash(icon), hash(text) }, menu))
            return false;
    }
    if (!call(app, cpu, sub_6102f0, { 29 }, CarCustomizeManager))
        return false;
    const reg32 part = cpu.eax;
    reg32 button = 0;
    if (part)
    {
        if (!call(app, cpu, sub_61b500, { hash("BRAND_NAME"), 0 }, part))
            return false;
        const reg32 brand = cpu.eax;
        if (brand)
        {
            if (!lastButton(app, cpu, package, &button))
                return false;
            if (!button && !call(app, cpu, sub_50b8c0, { package, brand }))
                return false;
        }
    }
    if (!lastButton(app, cpu, package, &button))
        return false;
    if (button)
    {
        // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: deviation: the game's node layout (mod's DWORD* bug)
        reg32 node = rc::ld32(menu + 0x50);
        for (int i = 1; i <= count + 1; ++i)
        {
            const reg32 entry = node ? node - 4 : 0;
            if (entry == menu + 0x4c)
                break;
            if (!lastButton(app, cpu, package, &button))
                return false;
            if (rc::ld32(entry + 0x48) == button)
            {
                if (!callVirtual(app, cpu, scroller, 0x20, { reg32(i) }))
                    return false;
                break;
            }
            node = rc::ld32(entry + 4);
        }
    }
    else if (!callVirtual(app, cpu, scroller, 0x20, { 0 }))
        return false;
    return callVirtual(app, cpu, menu, 0x10, {});
}

}

void sub_546520(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization || unlimiter::rimBrandCount() == -1)
    {
        sub_546520_guest(app, cpu);
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: ChooseRimBrand_Setup
    if (setup(app, cpu))
        cpu.esp += 4;
}

}

}
