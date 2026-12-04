// IsRimAvailable 0x539B70 (cdecl, al): NFSU2 Unlimiter's rim brands with EnableExtraCustomization and _RimBrands.ini.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_539b70_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_50f0d0(win32::WinApplication* app, x86::CPU& cpu);
void sub_52a010(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

bool unlimiterRimBrandFlag(reg32 brand, const char* key)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: IsNoRimSize, IsNoBrandName read _RimBrands.ini each call
    const unlimiter::ModIni ini(unlimiter::RimBrandsFile);
    const int count = ini.readInteger("RimBrands", "NumberOfRimBrands", -1);
    if (count == -1)
        return false;
    for (int i = 0; i <= count; ++i)
    {
        const std::string section = "Brand" + std::to_string(i);
        if (brand == hash(ini.readString(section.c_str(), "BrandName", "")))
            return ini.readInteger(section.c_str(), key, 0) != 0;
    }
    return false;
}

bool unlimiterIsRimAvailable(win32::WinApplication* app, x86::CPU& cpu, int type, reg32 part, reg32 brand, bool* available)
{
    *available = false;
    if (!part)
        return true;
    const reg32 info = rc::ld32(unlimiter::CarTypeInfoArray) + reg32(type) * unlimiter::CarTypeInfoSize;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: IsRimAvailable, BRAND_NAME then OUTER_RADIUS
    if (!call(app, cpu, sub_61b500, { 0xebb03e66, 0 }, part))
        return false;
    if (cpu.eax != brand)
        return true;
    const reg32 radius = rc::ld8(info + 0xdc);
    if (!call(app, cpu, sub_61b500, { 0xce7d8db5, 0 }, part))
        return false;
    if (cpu.eax != radius && !unlimiterRimBrandFlag(brand, "NoRimSize") && !unlimiter::removeRimSizeRestrictions())
        return true;
    if (!call(app, cpu, sub_50f0d0, {}) || !call(app, cpu, sub_52a010, { cpu.eax, 29, part, rc::ld32(0x8389b0) }))
        return false;
    *available = (cpu.eax & 0xff) != 0;
    return true;
}

void sub_539b70(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization || unlimiter::rimBrandCount() == -1)
    {
        sub_539b70_guest(app, cpu);
        return;
    }
    bool available = false;
    if (unlimiterIsRimAvailable(app, cpu, int32_t(argument(cpu, 0)), argument(cpu, 1), argument(cpu, 2), &available))
    {
        cpu.eax = available;
        cpu.esp += 4;
    }
}

}

}
