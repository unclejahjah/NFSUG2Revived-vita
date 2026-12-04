// GetPartsList 0x5449C0 (cdecl): NFSU2 Unlimiter's GetPartsList, with its part count fix.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_5449c0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_60fee0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61ba30(win32::WinApplication* app, x86::CPU& cpu);
void sub_61ba50(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_50f0d0(win32::WinApplication* app, x86::CPU& cpu);
void sub_52a010(win32::WinApplication* app, x86::CPU& cpu);
void sub_575620(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

bool unlimiterIsRimAvailable(win32::WinApplication* app, x86::CPU& cpu, int type, x86::reg32 part, x86::reg32 brand,
                             bool* available);

using namespace unl;

namespace
{

enum Kind { None, Body, Rims, Decals, Paints, Vinyls };

Kind kindOf(int32_t slot)
{
    switch (slot)
    {
    case 0: case 1: case 2: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 14: case 15: case 16:
    case 23: case 24: case 32: case 47: case 48: case 49: case 50: case 51:
        return Body;
    case 29: case 30:
        return Rims;
    case 52: case 53: case 54: case 55: case 56: case 57: case 58:
        return Decals;
    case 64: case 65: case 66: case 67:
        return Vinyls;
    case 63: case 164: case 165: case 166:
        return Paints;
    default:
        return slot >= 68 && slot <= 92 ? Paints : None;
    }
}

bool partsList(win32::WinApplication* app, x86::CPU& cpu, reg32* count)
{
    const int32_t slot = int32_t(argument(cpu, 0));
    const reg32 list = argument(cpu, 1), filter = argument(cpu, 2);
    *count = 0;
    const reg32 unknown = rc::ld32(0x8389b0);
    int type = 0;
    if (!tuningCarType(app, cpu, &type) || !call(app, cpu, sub_60fee0, { reg32(slot) }))
        return false;
    const int32_t partId = int32_t(cpu.eax);
    if (!call(app, cpu, sub_61ba30, { reg32(type), reg32(slot), 0, 0xffffffff }, CarPartDB))
        return false;
    reg32 part = cpu.eax;
    const Kind kind = kindOf(slot);
    if (kind == None)
        return true;
    auto unlocked = [&](bool* yes) {
        if (!call(app, cpu, sub_50f0d0, {}) || !call(app, cpu, sub_52a010, { cpu.eax, reg32(slot), part, unknown }))
            return false;
        *yes = (cpu.eax & 0xff) != 0;
        return true;
    };
    auto append = [&]() {
        if (!call(app, cpu, sub_575620, { 0x10 }))
            return false;
        const reg32 node = cpu.eax;
        if (node)
        {
            rc::st32(node + 8, part);
            rc::st32(node + 12, 0);
            const reg32 tail = rc::ld32(list + 4);
            rc::st32(tail, node);
            rc::st32(list + 4, node);
            rc::st32(node + 4, tail);
            rc::st32(node, list);
            ++*count;
        }
        return true;
    };
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: GetPartsList by slot kind
    while (part)
    {
        const bool sameId = int32_t(int8_t(rc::ld8(part + 4))) == partId;
        const reg32 style = rc::ld8(part + 5) & 0x1f;
        bool take = false;
        switch (kind)
        {
        case Body:
        {
            if (!call(app, cpu, sub_61b500, { hash("CARBONFIBRE"), 0 }, part))
                return false;
            const reg32 carbon = cpu.eax ? 666 : 0;
            if (sameId && filter == carbon)
            {
                if (!unlocked(&take))
                    return false;
                take = take && (slot != 9 || style != 5);
            }
            break;
        }
        case Rims:
            if (sameId && !unlimiterIsRimAvailable(app, cpu, type, part, filter, &take))
                return false;
            break;
        case Decals:
            take = true;
            break;
        case Paints:
            if (sameId)
            {
                if (!call(app, cpu, sub_61b500, { hash("BRAND_NAME"), 0 }, part))
                    return false;
                take = cpu.eax == filter;
            }
            break;
        case Vinyls:
            if (sameId && style == filter)
            {
                if (!unlocked(&take))
                    return false;
                take = take && style != 22;
            }
            break;
        case None:
            break;
        }
        if (take && !append())
            return false;
        if (!call(app, cpu, sub_61ba50, { part, reg32(type), reg32(slot), 0, 0xffffffff }, CarPartDB))
            return false;
        part = cpu.eax;
    }
    return true;
}

}

void sub_5449c0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_5449c0_guest(app, cpu);
        return;
    }
    reg32 count = 0;
    if (partsList(app, cpu, &count))
    {
        cpu.eax = count;
        cpu.esp += 4;
    }
}

}

}
