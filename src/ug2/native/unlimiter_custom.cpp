// NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: its call switches and caves (MOD_SWITCHES, games/ug2.py).

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_5385c0(win32::WinApplication* app, x86::CPU& cpu);
void sub_545700(win32::WinApplication* app, x86::CPU& cpu);
void sub_53a620(win32::WinApplication* app, x86::CPU& cpu);
void sub_545880(win32::WinApplication* app, x86::CPU& cpu);
void sub_50b8c0(win32::WinApplication* app, x86::CPU& cpu);
void sub_50b8a0(win32::WinApplication* app, x86::CPU& cpu);
void sub_538700(win32::WinApplication* app, x86::CPU& cpu);
void sub_575620(win32::WinApplication* app, x86::CPU& cpu);
void sub_530820(win32::WinApplication* app, x86::CPU& cpu);
void sub_521ff0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_50f440(win32::WinApplication* app, x86::CPU& cpu);
void sub_50f5b0(win32::WinApplication* app, x86::CPU& cpu);
void sub_50ed90(win32::WinApplication* app, x86::CPU& cpu);
void sub_50edc0(win32::WinApplication* app, x86::CPU& cpu);
void sub_6102f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b4e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_4a5b10(win32::WinApplication* app, x86::CPU& cpu);
void sub_4c1860(win32::WinApplication* app, x86::CPU& cpu);
void sub_433cd0(win32::WinApplication* app, x86::CPU& cpu);
void sub_434610(win32::WinApplication* app, x86::CPU& cpu);
void sub_60d7f0(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

const reg32 PaintMode = 0x8389a0, VinylPart = 0x839bb8, VinylLayer = 0x8389a8, BodyShopFromRims = 0x839bc0;
const reg32 One = 0x3f800000;

// CarPart::GetAppliedAttributeUParam 0x61B500 (thiscall).
bool attribute(win32::WinApplication* app, x86::CPU& cpu, reg32 part, reg32 key, reg32* value)
{
    if (!call(app, cpu, sub_61b500, { key, 0 }, part))
        return false;
    *value = cpu.eax;
    return true;
}

// malloc (j__malloc 0x575620).
bool allocate(win32::WinApplication* app, x86::CPU& cpu, reg32 size, reg32* block)
{
    if (!call(app, cpu, sub_575620, { size }))
        return false;
    *block = cpu.eax;
    return true;
}

// IsCarPartsAnimLoadedForCar 0x4A5B10 of the FECarConfig car's name hash.
bool partsAnimLoaded(win32::WinApplication* app, x86::CPU& cpu, bool* loaded)
{
    if (!callVirtual(app, cpu, rc::ld32(FECarConfigRef), 8, {}) || !call(app, cpu, sub_4a5b10, { cpu.eax }))
        return false;
    *loaded = (cpu.eax & 0xff) != 0;
    return true;
}

// CarRenderInfo::RenderNeon 0x60D7F0, Extra Options' NeonBrightness switched off.
bool renderNeon(win32::WinApplication* app, x86::CPU& cpu, reg32 self, std::initializer_list<reg32> words)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: CarRenderInfo_RenderNeon; Unlimiter wins over NeonBrightness
    const bool neon = modrt::exoNeon;
    modrt::exoNeon = false;
    const bool ok = call(app, cpu, sub_60d7f0, words, self);
    modrt::exoNeon = neon;
    return ok;
}

float asFloat(reg32 value)
{
    float f;
    memcpy(&f, &value, 4);
    return f;
}

}

// PartSelectionScreen_SetupBodyShop, for the call of 0x545B50 (thiscall).
void unlimiterBodyShop(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 screen = cpu.ecx, package = rc::ld32(screen + 4);
    int type = 0;
    if (!tuningCarType(app, cpu, &type))
        return;
    const CarFiles files(type);
    if (!call(app, cpu, sub_5385c0, {}, screen + 0x4c))
        return;
    struct Category { const char* key; int fallback; reg32 slot; const char* texture; const char* text; reg32 textureHash; };
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: [BodyShop] of the car's file over _General.ini's
    static const Category Categories[] = {
        { "FrontBumper", 1, 1, "VISUAL_PART_FRONT_BUMPER", "VISUAL_PART_FRONT_BUMPER", 0 },
        { "RearBumper", 1, 2, "VISUAL_PART_REAR_BUMPER", "VISUAL_PART_REAR_BUMPER", 0 },
        { "Skirt", 1, 11, "VISUAL_PART_SIDE_SKIRT", "VISUAL_PART_SIDE_SKIRT", 0 },
        { "Fender", 0, 23, "VISUAL_PART_FRONT_FENDER", "VISUAL_PART_FRONT_FENDER", 0 },
        { "Quarter", 0, 24, nullptr, "VISUAL_PART_REAR_QUARTER", 0x9f135643 },
        { "Spoiler", 1, 12, "VISUAL_PART_SPOILER", "VISUAL_PART_SPOILER", 0 },
        { "Hood", 1, 9, "VISUAL_PART_HOOD", "VISUAL_PART_HOOD", 0 },
        { "Trunk", 0, 10, "VISUAL_PART_TRUNK", "VISUAL_PART_TRUNK", 0 },
        { "RoofScoops", 1, 7, "VISUAL_PART_ROOF_SCOOP", "VISUAL_PART_ROOF_SCOOP", 0 },
        { "Interior", 0, 0, "VISUAL_PART_CABIN", "VISUAL_PART_CABIN", 0 },
        { "Roof", 0, 8, "VISUAL_PART_ROOF", "VISUAL_PART_ROOF", 0 },
        { "Headlights", 1, 14, "VISUAL_PART_HEAD_LIGHTS", "VISUAL_PART_HEAD_LIGHT", 0 },
        { "Taillights", 1, 15, "VISUAL_PART_TAIL_LIGHTS", "VISUAL_PART_TAIL_LIGHT", 0 },
        { "Mirrors", 1, 32, "VISUAL_PART_SIDE_MIRRORS", "VISUAL_PART_SIDE_MIRROR", 0 },
        { "Exhaust", 1, 16, "VISUAL_PART_MUFFLERTIP", "VISUAL_PART_MUFFLER_TIP", 0 },
    };
    for (const Category& c : Categories)
    {
        if (!files.on("BodyShop", c.key, c.fallback))
            continue;
        const reg32 texture = c.texture ? hash(c.texture) : c.textureHash;
        if (!call(app, cpu, sub_545700, { c.slot, texture, hash(c.text), 0 }, screen))
            return;
    }
    if (files.on("BodyShop", "Rims", 1) &&
        !call(app, cpu, sub_53a620, { hash("VISUAL_PART_RIMS"), hash("VISUAL_PART_RIMS") }, screen))
        return;
    if (files.on("BodyShop", "CarbonFiber", 1) &&
        !call(app, cpu, sub_545880, { hash("VISUAL_PART_CARBON_FIBRE"), hash("VISUAL_PART_CARBON_FIBRE") }, screen))
        return;
    if (files.on("BodyShop", "WideBodyKits", 1) &&
        !call(app, cpu, sub_545700, { 6, hash("VISUAL_PART_WIDE_BODY_KIT"), hash("VISUAL_PART_WIDE_BODY_KIT"), 0 }, screen))
        return;
    const int attachments = files.read("BodyShop", "Attachments", 0);
    for (int i = 1; i <= attachments; ++i)
    {
        const std::string name = "VISUAL_PART_ATTACHMENT" + std::to_string(i);
        if (!call(app, cpu, sub_545700, { reg32(46 + i), hash(name), hash(name), 0 }, screen))
            return;
    }
    if (rc::ld8(BodyShopFromRims))
    {
        rc::st8(BodyShopFromRims, 0);
        if (!call(app, cpu, sub_50b8c0, { package, 29 }))
            return;
    }
    else
    {
        if (!call(app, cpu, sub_50b8a0, { package }))
            return;
        if (cpu.eax == 0xffffffff && !call(app, cpu, sub_50b8c0, { package, 1 }))
            return;
    }
    if (!call(app, cpu, sub_50b8a0, { package }) || !call(app, cpu, sub_538700, { cpu.eax }, screen + 0x4c))
        return;
    cpu.esp += 4;
}

// Cave at 0x566B7A, PartSelectionScreen::NotificationMessage's widebody warning slots.
void unlimiterWidebodyWarning(win32::WinApplication*, x86::CPU& cpu)
{
    const reg32 slot = cpu.edi;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: WidebodyWarningCodeCave, also FENDER and QUARTER
    if (slot != 1 && slot != 2 && slot != 11 && slot != 23 && slot != 24)
        cpu.ip = 0x566c10;
}

// ChoosePaintScreen::Setup's call of its category list 0x53BD50 (thiscall).
void unlimiterPaintCategories(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 screen = cpu.ecx;
    auto add = [&](reg32 slot, reg32 icon, reg32 text, bool lockable) {
        reg32 thing = 0;
        if (!allocate(app, cpu, 0x4c, &thing))
            return false;
        if (!thing)
            return true;
        reg32 locked = 0;
        if (lockable)
        {
            if (!call(app, cpu, sub_530820, { slot }, screen))
                return false;
            locked = cpu.eax & 0xff;
        }
        return call(app, cpu, sub_521ff0, { slot, icon, text, 0, locked }, thing) &&
               callVirtual(app, cpu, screen, 0x18, { thing });
    };
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: ChoosePaintScreen_BuildPaintCategoryList
    const reg32 mode = rc::ld32(PaintMode);
    if (mode == 0)
    {
        struct Entry { reg32 slot; const char* icon; const char* text; bool lockable; };
        static const Entry Entries[] = {
            { 63, "PAINT_MOD_BASE", "PAINT_BASE", true },
            { 69, "PAINT_MOD_PART_SPOILER", "PAINT_SPOILER", true },
            { 75, "PAINT_MOD_PART_ROOF", "PAINT_ROOF", true },
            { 76, "PAINT_MOD_PART_MIRROR", "PAINT_MIRROR", true },
            { 73, "PAINT_MOD_PART_RIMS", "PAINT_RIM", true },
            { 74, "PAINT_MOD_PART_RIMS", "PAINT_SPINNER", true },
            { 70, "PAINT_MOD_PART_BRAKE_CALIPERS", "PAINT_BRAKE", true },
            { 68, "PAINT_MOD_PART_ENGINE_ACCENT", "PAINT_ENGINE", true },
            { 72, "PAINT_MOD_PART_TRUNK_AUDIO", "PAINT_AUDIO", false },
            { 71, "PAINT_MOD_PART_MUFFLER_TIP", "PAINT_EXHAUST", true },
        };
        for (const Entry& e : Entries)
            if (!add(e.slot, hash(e.icon), hash(e.text), e.lockable))
                return;
    }
    else if (mode == 1)
    {
        const reg32 part = rc::ld32(VinylPart);
        if (part)
        {
            reg32 colours = 0;
            if (!attribute(app, cpu, part, hash("NUMREMAPCOLOURS"), &colours))
                return;
            for (reg32 i = 1; i <= colours; ++i)
            {
                reg32 thing = 0;
                if (!allocate(app, cpu, 0x4c, &thing))
                    return;
                if (!thing)
                    continue;
                const reg32 text = hash("PAINT_CHOOSE_VINYL_COLORS"), icon = hash("PAINT_ICON_" + std::to_string(i));
                if (!call(app, cpu, sub_50f440, { rc::ld32(VinylLayer), i }, screen))
                    return;
                if (!call(app, cpu, sub_521ff0, { cpu.eax, icon, text, 0, 0 }, thing) ||
                    !callVirtual(app, cpu, screen, 0x18, { thing }))
                    return;
            }
        }
    }
    else if (mode == 2)
    {
        reg32 thing = 0;
        if (!allocate(app, cpu, 0x4c, &thing))
            return;
        if (thing && (!call(app, cpu, sub_521ff0, { 97, hash("PAINT_ICON_1"), hash("PAINT_CHOOSE_DECAL_COLORS"), 0, 0 }, thing) ||
                      !callVirtual(app, cpu, screen, 0x18, { thing })))
            return;
    }
    if (!callVirtual(app, cpu, screen + 0x4c, 0x20, { 1 }))
        return;
    const reg32 selected = rc::ld32(screen + 0x58);
    if (selected)
    {
        if (!call(app, cpu, sub_50f5b0, { rc::ld32(selected + 0x48) }, screen))
            return;
        rc::st32(screen + 0x174, cpu.eax);
    }
    else
        rc::st32(screen + 0x174, hash("GLOSS"));
    cpu.esp += 4;
}

// ChoosePaintScreen::NotificationMessage's call of CanPaintThisPart 0x50F310 (thiscall, al).
void unlimiterCanPaintPart(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 screen = cpu.ecx;
    auto done = [&](bool result) { cpu.eax = result; cpu.esp += 4; };
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: ChoosePaintScreen_CanPaintThisPart
    if (rc::ld32(PaintMode) == 1)
        return done(true);
    const reg32 selected = rc::ld32(screen + 0x58);
    const reg32 slot = selected ? rc::ld32(selected + 0x48) : 169;
    reg32 check = 0;
    switch (slot)
    {
    case 63:
        return done(true);
    case 68:
        if (call(app, cpu, sub_50edc0, {}, CarCustomizeManager0))
            done(cpu.eax & 0xff);
        return;
    case 69: check = 12; break;
    case 70:
        if (call(app, cpu, sub_50ed90, {}, CarCustomizeManager0))
            done(cpu.eax & 0xff);
        return;
    case 71: check = 16; break;
    case 72:
    {
        // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: deviation: no trunk audio part, not paintable
        if (!call(app, cpu, sub_6102f0, { 34 }, CarCustomizeManager0 + 0x940))
            return;
        const reg32 part = cpu.eax;
        return done(part && (rc::ld8(part + 5) >> 5) > 2);
    }
    case 73:
    case 74: check = 29; break;
    case 75: check = 7; break;
    case 76: check = 32; break;
    default:
        return done(false);
    }
    if (!call(app, cpu, sub_6102f0, { check }, CarCustomizeManager))
        return;
    const reg32 part = cpu.eax;
    if (!part || (rc::ld8(part + 5) & 0xe0) == 0)
        return done(false);
    if (check == 12 || check == 7 || check == 32)
    {
        reg32 value = 0;
        if (!attribute(app, cpu, part, hash("CARBONFIBRE"), &value))
            return;
        if (!value && !attribute(app, cpu, part, 0x6509ec92, &value))
            return;
        if (value)
            return done(false);
    }
    if (selected && slot == 74)
    {
        if (call(app, cpu, sub_61b4e0, { hash("SPINNER_TEXTURE") }, part))
            done(cpu.eax & 0xff);
        return;
    }
    done(true);
}

// Cave at 0x50F5BC, GetPaintBrandHashFromCarSlotId's case table dispatch.
void unlimiterPaintBrandCase(win32::WinApplication*, x86::CPU& cpu)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: PAINT_AUDIO's case byte, 0x50F625 <- 1
    cpu.eax = rc::ld8(0x50f61c + cpu.eax);
    cpu.ip = rc::ld32(0x50f600 + 4 * cpu.eax);
}

// Cave at 0x55CCBE, StartBrowsingPaints' hood animation, also the trunk's.
void unlimiterStartBrowsingPaints(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 screen = cpu.esi, slot = cpu.edi;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: TrunkAnimCodeCave_ChoosePaintScreen_StartBrowsingPaints
    rc::st32(screen + 0x28, 0x4e4485fe);
    rc::st8(screen + 0x188, 1);
    if (slot == 0x48)
    {
        bool loaded = false;
        if (!partsAnimLoaded(app, cpu, &loaded))
            return;
        if (!loaded)
        {
            cpu.ip = 0x55ccfc;
            return;
        }
        if (!call(app, cpu, sub_4c1860, { 1, 1, One }))
            return;
        cpu.ip = 0x55cd11;
    }
    else if (slot != 0x44)
        cpu.ip = 0x55cd05;
}

// Cave at 0x55CEB0, StopBrowsingPaints' hood animation, also the trunk's.
void unlimiterStopBrowsingPaints(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 slot = cpu.eax;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: TrunkAnimCodeCave_ChoosePaintScreen_StopBrowsingPaints
    if (slot == 0x48)
    {
        bool loaded = false;
        if (!partsAnimLoaded(app, cpu, &loaded))
            return;
        if (!loaded)
        {
            cpu.ip = 0x55cee0;
            return;
        }
        if (!call(app, cpu, sub_4c1860, { 1, 0, One }))
            return;
        cpu.ip = 0x55cef5;
    }
    else if (slot != 0x44)
        cpu.ip = 0x55cee9;
}

// Cave at 0x5635FB, NotificationMessage's cannot-paint jump table dispatch.
void unlimiterCantPaintCase(win32::WinApplication*, x86::CPU& cpu)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: PushCantPaintTrunkDialogText for PAINT_AUDIO
    if (cpu.eax == 4)
    {
        cpu.ebx = 0x740e3098;
        cpu.ip = 0x5636cd;
        return;
    }
    cpu.ip = rc::ld32(0x563c3c + 4 * cpu.eax);
}

// Cave at 0x55CD4F, StartBrowsingPaints' arrows case table dispatch.
void unlimiterPaintArrowsCase(win32::WinApplication*, x86::CPU& cpu)
{
    if (!cpu.flags.cf && !cpu.flags.zf)
    {
        cpu.ip = 0x55cda0;
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: arrows for PAINT_ENGINE, PAINT_EXHAUST, PAINT_AUDIO
    cpu.edx = rc::ld8(0x55ce80 + cpu.eax);
    cpu.ip = rc::ld32(0x55ce78 + 4 * cpu.edx);
}

// FindPartCameraInfo 0x4A5510 (cdecl: slot, SUV, Hummer, part).
void unlimiterPartCameraInfo(win32::WinApplication*, x86::CPU& cpu)
{
    int32_t slot = int32_t(argument(cpu, 0));
    const reg32 suv = argument(cpu, 1), hummer = argument(cpu, 2), part = argument(cpu, 3);
    const reg32 Parts = 0x7f4608, HummerEngine = 0x7f5d00, Vinyls = 0x7f5d40, Size = 60;
    cpu.esp += 4;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: FindPartCameraInfo
    if (suv && hummer && (slot == 13 || slot == 155 || slot == 68))
    {
        cpu.eax = HummerEngine;
        return;
    }
    if (slot < 34 || slot > 46)
    {
        if (slot >= 64 && slot <= 67)
        {
            const reg32 kind = rc::ld8(part + 5) & 0x1f;
            if (kind == 20)
            {
                cpu.eax = Vinyls + Size * (7 * suv);
                return;
            }
            if (kind >= 0x16 && kind <= 0x1b)
            {
                cpu.eax = Vinyls + Size * (7 * suv - 21 + kind);
                return;
            }
            slot = 64;
        }
    }
    else
        slot = 34;
    if (slot == 10 || slot == 72)
        slot = 34;
    if (slot == 23)
        slot = 55;
    if (slot == 24)
        slot = 58;
    if (slot == 33)
        slot = 15;
    if (slot == 8)
        slot = 7;
    for (reg32 id = 0; id < 49; ++id)
        if (int32_t(rc::ld32(Parts + Size * (49 * suv + id) + 8)) == slot)
        {
            cpu.eax = Parts + Size * (49 * suv + id);
            return;
        }
    cpu.eax = 0;
}

// CarRenderInfo::CarRenderInfo's call of UpdateWheelYRenderOffset 0x61FE10 (thiscall).
void unlimiterWheelOffsets(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 self = cpu.ecx, info = rc::ld32(self + 8);
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: CarRenderInfo_UpdateWheelYRenderOffset
    if (!info)
    {
        for (reg32 i = 0; i < 0x20; i += 4)
            rc::st32(self + 0x400 + i, 0);
        cpu.esp += 4;
        return;
    }
    const reg32 ride = rc::ld32(self + 4);
    const reg32 front = ride ? rc::ld32(ride + 4 * (356 + 29)) : 0, rear = ride ? rc::ld32(ride + 4 * (356 + 30)) : 0;
    const reg32 fender = ride ? rc::ld32(ride + 4 * (356 + 23)) : 0, quarter = ride ? rc::ld32(ride + 4 * (356 + 24)) : 0;
    const reg32 wide = ride ? rc::ld32(ride + 4 * (356 + 6)) : 0;
    float frontOffset = 0, rearOffset = 0;
    reg32 value = 0;
    if (wide && rc::ld8(ride + 2104 + 6) == 1)
    {
        if (!attribute(app, cpu, wide, hash("FRONT_TIRE_OFFSET"), &value))
            return;
        frontOffset = asFloat(value);
        if (!attribute(app, cpu, wide, hash("REAR_TIRE_OFFSET"), &value))
            return;
        rearOffset = asFloat(value);
    }
    else
    {
        if (fender && rc::ld8(ride + 2104 + 23) == 1)
        {
            if (!attribute(app, cpu, fender, hash("FRONT_TIRE_OFFSET"), &value))
                return;
            frontOffset = asFloat(value);
        }
        if (quarter && rc::ld8(ride + 2104 + 24) == 1)
        {
            if (!attribute(app, cpu, quarter, hash("REAR_TIRE_OFFSET"), &value))
                return;
            rearOffset = asFloat(value);
        }
    }
    const int frontStyle = front ? rc::ld8(front + 5) >> 5 : 0, rearStyle = rear ? rc::ld8(rear + 5) >> 5 : 0;
    const float standard = rc::ldf32(0x8026c4);
    reg32 widths = self + 0x420, offsets = self + 0x400;
    for (reg32 i = 72; i < 120; i += 12)
    {
        const reg32 wheel = info + 4 * i;
        float y = -rc::ldf32(wheel + 28), wideY = -rc::ldf32(wheel + 32);
        switch (rc::ld32(info + 4 * (i + 6)))
        {
        case 0: y -= frontOffset; wideY -= frontOffset; break;
        case 1: y += frontOffset; wideY += frontOffset; break;
        case 2: y += rearOffset; wideY += rearOffset; break;
        case 3: y -= rearOffset; wideY -= rearOffset; break;
        }
        rc::stf32(offsets, y);
        rc::stf32(offsets + 4, wideY);
        if (front)
        {
            if (!attribute(app, cpu, front, hash("SPINNEROFFSET"), &value))
                return;
            rc::st32(offsets + 56, value);
            rc::st32(offsets + 60, value);
        }
        const int style = i >= 96 ? rearStyle : frontStyle;
        rc::stf32(widths, style ? rc::ldf32(wheel + 20) : standard);
        widths += 4;
        offsets += 8;
    }
    cpu.esp += 4;
}

// CarRenderInfo_RenderNeon, for the calls of 0x615A10 (thiscall, ret 0xC).
void unlimiterRenderNeon(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 self = cpu.ecx, view = argument(cpu, 0), v3 = argument(cpu, 1), m4 = argument(cpu, 2);
    const reg32 underglow = rc::ld32(0x7a6734), engine = rc::ld32(0x7a6738), cabin = rc::ld32(0x7a673c);
    const reg32 trunk = rc::ld32(0x7a6740);
    const float trunkScale = rc::ldf32(0x7a65e8), trunkAlpha = rc::ldf32(0x7a65ec);
    const float engineScale = rc::ldf32(0x7a65f8), engineAlpha = rc::ldf32(0x7a65fc);
    const reg32 ride = rc::ld32(self + 4);
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: CarRenderInfo_RenderNeon
    if (ride)
    {
        const reg32 anim = rc::ld32(self + 4 * 2897);
        const reg32 manager = anim ? rc::ld32(rc::ld32(anim + 8) + 208) : 0;
        int32_t hoodState = 1, trunkState = 1;
        if (anim)
        {
            if (!call(app, cpu, sub_433cd0, { manager, 0 }))
                return;
            hoodState = int32_t(cpu.eax);
            if (!call(app, cpu, sub_433cd0, { manager, 1 }))
                return;
            trunkState = int32_t(cpu.eax);
        }
        if (rc::ld32(ride + 4 * 510) &&
            !renderNeon(app, cpu, self, { view, v3, m4, rc::ld32(self + 4 * 2821), self + 4 * 2822,
                                          rc::ld32(self + 4 * 214), underglow, 1, One }))
            return;
        auto pair = [&](int location, reg32 part, const char* key, reg32 marker, reg32 colour, reg32 level,
                        float scale, float alpha, reg32 alphaByte) {
            float time = 0;
            if (location == 0 ? hoodState != 1 : trunkState != 1)
            {
                if (!call(app, cpu, sub_434610, { manager, reg32(location), 0 }))
                    return false;
                time = popFloat(cpu);
            }
            if (part)
            {
                reg32 value = 0;
                if (!attribute(app, cpu, part, hash(key), &value))
                    return false;
                if (value)
                    time = 1.0f;
            }
            const reg32 count = rc::ld32(self + 4 * marker), markers = self + 4 * (marker + 1);
            if (!renderNeon(app, cpu, self, { view, v3, m4, count, markers, colour, level, 0, bits(time) }))
                return false;
            const float second = scale * asFloat(level);
            const reg32 a = reg32(uint64_t(double(rc::ld8(self + alphaByte)) * alpha));
            return renderNeon(app, cpu, self, { view, v3, m4, count, markers, (colour & 0xffffff) | (a << 24),
                                                bits(second), 0, bits(time) });
        };
        if (rc::ld32(ride + 4 * 511) &&
            !pair(0, rc::ld32(ride + 4 * (356 + 9)), "SHOWENGINE", 2840, rc::ld32(self + 4 * 217), engine,
                  engineScale, engineAlpha, 871))
            return;
        if (rc::ld32(ride + 4 * 512) &&
            !renderNeon(app, cpu, self, { view, v3, m4, rc::ld32(self + 4 * 2859), self + 4 * 2860,
                                          rc::ld32(self + 4 * 220), cabin, 0, One }))
            return;
        if (rc::ld32(ride + 4 * 513) &&
            !pair(1, rc::ld32(ride + 4 * (356 + 10)), "SHOWTRUNK", 2878, rc::ld32(self + 4 * 223), trunk,
                  trunkScale, trunkAlpha, 895))
            return;
    }
    cpu.esp += 16;
}

// Cave at 0x6304C4 in 0x623080, ShowEngineAttrCodeCave.
void unlimiterShowEngine(win32::WinApplication* app, x86::CPU& cpu)
{
    cpu.eax = rc::ld32(cpu.esp + 0x30c);
    cpu.esi = rc::ld32(cpu.esp + 0x58);
    const reg32 engine = cpu.eax, self = cpu.esi;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: ShowEngineAttrCodeCave
    if (engine || !self)
        return;
    const reg32 ride = rc::ld32(self + 4);
    const reg32 hood = ride ? rc::ld32(ride + 4 * (356 + 9)) : 0;
    reg32 value = 0;
    if (hood && attribute(app, cpu, hood, hash("SHOWENGINE"), &value))
        cpu.eax = value;
    cpu.esi = self;
}

}

}
