// CarCustomizeManager::GetLayoutPart 0x521940 (thiscall, ret 8): NFSU2 Unlimiter's, with quarter panel kit layouts.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"
#include <cstdio>

namespace ug2
{

void sub_521940_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_60fee0(win32::WinApplication* app, x86::CPU& cpu);
void sub_6102f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_50f060(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b980(win32::WinApplication* app, x86::CPU& cpu);
void sub_61ba30(win32::WinApplication* app, x86::CPU& cpu);
void sub_61ba50(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

bool layoutPart(win32::WinApplication* app, x86::CPU& cpu, reg32* result)
{
    const reg32 manager = cpu.ecx;
    reg32 slot = argument(cpu, 0);
    const reg32 layout = argument(cpu, 1);
    *result = 0;
    if (int32_t(slot) < 52 || int32_t(slot) > 62)
        return true;
    if (!call(app, cpu, sub_60fee0, { slot }))
        return false;
    const int32_t partId = int32_t(cpu.eax);
    int type = 0;
    if (!tuningCarType(app, cpu, &type) || !call(app, cpu, sub_6102f0, { 6 }, manager + 0x940))
        return false;
    const reg32 wide = cpu.eax;
    if (!call(app, cpu, sub_6102f0, { 24 }, manager + 0x940))
        return false;
    const reg32 quarter = cpu.eax;
    if (wide && rc::ld8(wide + 5) >> 5)
    {
        if (!call(app, cpu, sub_50f060, { slot }))
            return false;
        slot = cpu.eax;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: CarCustomizeManager_GetLayoutPart, <car>_KITnn_ quarters
    if (quarter)
    {
        const std::string car = unlimiter::carTypeName(type);
        for (int i = 1; i <= 99; ++i)
        {
            char kit[64];
            snprintf(kit, sizeof(kit), "%s_KIT%02d_", car.c_str(), i);
            const reg32 partial = hash(kit);
            if (rc::ld32(quarter) != hash("QUARTER", partial))
                continue;
            const char* side = slot == 57 ? "DECAL_LEFT_QUARTER_RECT_" : slot == 58 ? "DECAL_RIGHT_QUARTER_RECT_" : nullptr;
            if (!side)
                continue;
            const std::string name = std::string(side) + (layout == 1 ? "MEDIUM" : "SMALL");
            if (!call(app, cpu, sub_61b980, { reg32(type), slot, hash(name, partial), 0, 0xffffffff }, CarPartDB))
                return false;
            *result = cpu.eax;
            return true;
        }
    }
    if (!call(app, cpu, sub_61ba30, { reg32(type), slot, 0, 0xffffffff }, CarPartDB))
        return false;
    reg32 i = 1;
    for (reg32 part = cpu.eax; part; part = cpu.eax)
    {
        if (int32_t(int8_t(rc::ld8(part + 4))) == partId)
        {
            if (i == layout)
            {
                *result = part;
                return true;
            }
            ++i;
        }
        if (!call(app, cpu, sub_61ba50, { part, reg32(type), slot, 0, 0xffffffff }, CarPartDB))
            return false;
    }
    return true;
}

}

void sub_521940(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_521940_guest(app, cpu);
        return;
    }
    reg32 part = 0;
    if (layoutPart(app, cpu, &part))
    {
        cpu.eax = part;
        cpu.esp += 12;
    }
}

}

}
