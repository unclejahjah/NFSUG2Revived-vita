// RideInfo::UpdatePartsEnabled 0x61BCD0 (thiscall): NFSU2 Unlimiter's RideInfo_UpdatePartsEnabled, kit-named parts.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"
#include <cstdio>

namespace ug2
{

void sub_61bcd0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b4e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_60fef0(win32::WinApplication* app, x86::CPU& cpu);
void sub_50f1d0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b980(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

bool carPartsSkipUpdate(x86::CPU& cpu);   // src/ug2/carpart_cache.cpp: free roam's friend-car builds

using namespace unl;

namespace
{

const reg32 CarSlotIdNames = 0x802de8, CarPartIdNames = 0x803338, GameFlowManager = 0x8654a4;
const reg32 Parts = 4 * 356, Visible = 2104;

class Update
{
public:
    Update(win32::WinApplication* app, x86::CPU& cpu)
        : app(app), cpu(cpu), ride(cpu.ecx), type(int32_t(rc::ld32(ride))), car(unlimiter::carTypeName(type)) {}
    bool run();

private:
    reg32 part(reg32 slot) const { return rc::ld32(ride + Parts + 4 * slot); }
    void setPart(reg32 slot, reg32 value) { rc::st32(ride + Parts + 4 * slot, value); }
    void show(reg32 slot, uint8_t on) { rc::st8(ride + Visible + slot, on); }

    bool attribute(reg32 of, const char* key, reg32* value)
    {
        if (!call(app, cpu, sub_61b500, { hash(key), 0 }, of))
            return false;
        *value = cpu.eax;
        return true;
    }

    // CarPartDatabase::NewGetCarPart 0x61B980 into slot.
    bool fetch(reg32 slot, reg32 partHash)
    {
        if (!call(app, cpu, sub_61b980, { reg32(type), slot, partHash, 0, 0xffffffff }, CarPartDB))
            return false;
        setPart(slot, cpu.eax);
        return true;
    }

    reg32 named(const char* format, int n) const
    {
        char text[160];
        snprintf(text, sizeof(text), format, car.c_str(), n);
        return hash(text);
    }

    bool excludeDecals(reg32 of);
    bool under(reg32 slot, reg32 underSlot, const char* underKey, const char* showKey, reg32 showSlot);
    bool top(reg32 of);
    bool quarter(reg32 of);
    bool quarterDecal(reg32 slot, const char* medium, const char* small, reg32 partial);
    bool wideBody(reg32 of);

    win32::WinApplication* app;
    x86::CPU& cpu;
    const reg32 ride;
    const int type;
    const std::string car;
};

bool Update::excludeDecals(reg32 of)
{
    if (!call(app, cpu, sub_61b4e0, { hash("EXCLUDEDECAL") }, of))
        return false;
    if (!(cpu.eax & 0xff))
        return true;
    reg32 entry = 0;
    for (;;)
    {
        if (!call(app, cpu, sub_60fef0, { hash("EXCLUDEDECAL"), entry }, of))
            return false;
        entry = cpu.eax;
        if (!entry)
            return true;
        const reg32 id = rc::ld32(entry + 4);
        reg32 k = 0;
        for (; k < 170; ++k)
            if (hash(guestString(rc::ld32(CarPartIdNames + 8 * k + 4))) == id)
                break;
        // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: EXCLUDEDECAL; the mod's k != 69 test, replicated
        if (k != 69)
            rc::st8(ride + rc::ld32(CarSlotIdNames + 8 * k) + Visible, 0);
    }
}

bool Update::under(reg32 slot, reg32 underSlot, const char* underKey, const char* showKey, reg32 showSlot)
{
    const reg32 of = part(slot);
    if (!of)
        return true;
    reg32 value = 0;
    if (!attribute(of, underKey, &value) || !fetch(underSlot, value) || !attribute(of, showKey, &value))
        return false;
    if (value)
        show(showSlot, 1);
    return true;
}

bool Update::top(reg32 of)
{
    reg32 partial = hash(car + "_");
    if (of && rc::ld32(of) != hash("TOP", partial))
    {
        for (int i = 0; i <= 99; ++i)
        {
            partial = named("%s_STYLE%02d_", i);
            if (rc::ld32(of) == hash("TOP", partial))
                break;
            if (i == 99)
                partial = hash(car + "_");
        }
    }
    return fetch(53, hash("DECAL_FRONT_WINDOW_WIDE_MEDIUM", partial)) &&
           fetch(54, hash("DECAL_REAR_WINDOW_WIDE_MEDIUM", partial));
}

bool Update::quarterDecal(reg32 slot, const char* medium, const char* small, reg32 partial)
{
    const reg32 decal = part(slot);
    if (!decal)
        return true;
    for (int j = 0; j <= 99; ++j)
    {
        const reg32 kit = j == 0 ? hash(car + "_") : named("%s_KIT%02d_", j);
        if (rc::ld32(decal) == hash(medium, kit))
            return fetch(slot, hash(medium, partial));
        if (rc::ld32(decal) == hash(small, kit))
            return fetch(slot, hash(small, partial));
    }
    return true;
}

bool Update::quarter(reg32 of)
{
    if (!of)
        return true;
    for (int i = 0; i <= 99; ++i)
    {
        reg32 partial = named("%s_KIT%02d_", i);
        if (rc::ld32(of) != hash("QUARTER", partial))
            continue;
        if (i == 0)
            partial = hash(car + "_");
        return quarterDecal(57, "DECAL_LEFT_QUARTER_RECT_MEDIUM", "DECAL_LEFT_QUARTER_RECT_SMALL", partial) &&
               quarterDecal(58, "DECAL_RIGHT_QUARTER_RECT_MEDIUM", "DECAL_RIGHT_QUARTER_RECT_SMALL", partial);
    }
    return true;
}

bool Update::wideBody(reg32 of)
{
    static const reg32 Body[] = { 1, 2, 11, 5, 24, 23 }, Decals[] = { 55, 56, 57, 58 }, WideDecals[] = { 59, 60, 61, 62 };
    const uint8_t style = of ? rc::ld8(of + 5) : 0;
    const bool wide = of && style >> 5;
    if (wide)
    {
        const int kit = style & 0x1f;
        const reg32 partial = named("%s_WIDE%d_", kit);
        static const char* const DecalNames[] = { "DECAL_LEFT_DOOR_RECT_MEDIUM", "DECAL_RIGHT_DOOR_RECT_MEDIUM",
                                                  "DECAL_LEFT_QUARTER_RECT_MEDIUM", "DECAL_RIGHT_QUARTER_RECT_MEDIUM" };
        for (int k = 0; k < 4; ++k)
            if (!fetch(59 + reg32(k), hash(DecalNames[k], partial)))
                return false;
        const reg32 door = named("%s_KITW0%d_DOOR_", kit);
        static const char* const DoorNames[] = { "LEFT", "RIGHT", "PANEL_LEFT", "PANEL_RIGHT", "SILL_LEFT", "SILL_RIGHT" };
        for (int k = 0; k < 6; ++k)
            if (!fetch(17 + reg32(k), hash(DoorNames[k], door)))
                return false;
    }
    else
    {
        for (reg32 slot = 17; slot <= 22; ++slot)
            if (!fetch(slot, 0))
                return false;
    }
    for (reg32 slot : Body)
        show(slot, !wide);
    show(6, wide);
    for (reg32 slot : Decals)
        show(slot, !wide);
    for (reg32 slot : WideDecals)
        show(slot, wide);
    return true;
}

bool Update::run()
{
    for (reg32 i = 0; i < 0xaa; ++i)
        rc::st8(ride + Visible + i, 1);
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: RideInfo_UpdatePartsEnabled
    for (reg32 i = 0; i < 170; ++i)
    {
        const reg32 of = part(i);
        if (of && !excludeDecals(of))
            return false;
        bool ok = true;
        switch (i)
        {
        case 161:
            if (of)
                rc::st8(ride + 1409, rc::ld8(of + 5) >> 5);
            break;
        case 29:
            ok = call(app, cpu, sub_50f1d0, {});
            if (ok && (cpu.eax & 0xff))
                show(29, 0);
            break;
        case 9:
            ok = under(9, 25, "HOODUNDER", "SHOWENGINE", 13);
            break;
        case 10:
            ok = under(10, 26, "TRUNKUNDER", "SHOWTRUNK", 34);
            break;
        case 13:
            if (of && rc::ld32(GameFlowManager) == 3)
                for (reg32 slot : { 9u, 25u, 52u, 13u })
                    show(slot, 1);
            break;
        case 8:
            ok = top(of);
            break;
        case 24:
            ok = quarter(of);
            break;
        case 6:
            ok = wideBody(of);
            break;
        }
        if (!ok)
            return false;
    }
    return true;
}

}

void sub_61bcd0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (carPartsSkipUpdate(cpu))
        return;
    if (!modrt::unlExtraCustomization)
    {
        sub_61bcd0_guest(app, cpu);
        return;
    }
    if (Update(app, cpu).run())
        cpu.esp += 4;
}

}

}
