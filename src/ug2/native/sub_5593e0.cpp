// IceSelectionScreen::Setup 0x5593E0 (thiscall): NFSU2 Unlimiter's IceSelectionScreen_Setup with EnableExtraCustomization.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_5593e0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_495460(win32::WinApplication* app, x86::CPU& cpu);
void sub_4954e0(win32::WinApplication* app, x86::CPU& cpu);
void sub_495520(win32::WinApplication* app, x86::CPU& cpu);
void sub_4a5b10(win32::WinApplication* app, x86::CPU& cpu);
void sub_4c18b0(win32::WinApplication* app, x86::CPU& cpu);
void sub_4c1860(win32::WinApplication* app, x86::CPU& cpu);
void sub_53ab30(win32::WinApplication* app, x86::CPU& cpu);
void sub_575620(win32::WinApplication* app, x86::CPU& cpu);
void sub_53aa80(win32::WinApplication* app, x86::CPU& cpu);
void sub_539fb0(win32::WinApplication* app, x86::CPU& cpu);
void sub_53a9d0(win32::WinApplication* app, x86::CPU& cpu);
void sub_53aac0(win32::WinApplication* app, x86::CPU& cpu);
void sub_556930(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);
void sub_6103f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_50b8a0(win32::WinApplication* app, x86::CPU& cpu);
void sub_547090(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

const reg32 IceMode = 0x838998, HudMode = 0x83898c, One = 0x3f800000, Title = 0x42adb44c;
const reg32 TrunkOverlayA = 0xa2285688, TrunkOverlayB = 0xc318ff76;

class Setup
{
public:
    Setup(win32::WinApplication* app, x86::CPU& cpu) : app(app), cpu(cpu), screen(cpu.ecx), package(rc::ld32(screen + 4)) {}

    bool run();

private:
    // The screen's method +0x18: AddMenuOption.
    bool addOption(reg32 option) { return callVirtual(app, cpu, screen, 0x18, { option }); }

    bool allocate(reg32 size, reg32* block)
    {
        if (!call(app, cpu, sub_575620, { size }))
            return false;
        *block = cpu.eax;
        return true;
    }

    // IceSelectionThing::IceSelectionThing 0x53A9D0, its +0x54 word, then AddMenuOption.
    bool selection(reg32 slot, const char* icon, const char* text, reg32 word, bool addEmpty = false)
    {
        reg32 option = 0;
        if (!allocate(0x5c, &option))
            return false;
        if (!option)
            return !addEmpty || addOption(0);
        if (!call(app, cpu, sub_53a9d0, { slot, hash(icon), hash(text), 0, 1, rc::ld32(IceSideBarOverlayName) }, option))
            return false;
        rc::st32(option + 0x54, word);
        return addOption(option);
    }

    bool animLoaded(bool* loaded)
    {
        if (!callVirtual(app, cpu, rc::ld32(FECarConfigRef), 8, {}) || !call(app, cpu, sub_4a5b10, { cpu.eax }))
            return false;
        *loaded = (cpu.eax & 0xff) != 0;
        return true;
    }

    // The trunk audio screens' common start.
    bool trunkScreen(reg32 visibility, const char* help)
    {
        Guest set = visibility ? sub_495520 : sub_4954e0;
        if (!call(app, cpu, set, { package, TrunkOverlayA }) || !call(app, cpu, set, { package, TrunkOverlayB }) ||
            !call(app, cpu, sub_495460, { package, Title, hash("TRUNK_AUDIO_TITLE") }))
            return false;
        bool loaded = false;
        if (!animLoaded(&loaded) || (loaded && !call(app, cpu, sub_4c1860, { 1, 1, One })))
            return false;
        rc::st8(screen + 360, 1);
        rc::st32(screen + 0x28, hash(help));
        return true;
    }

    // CarCustomizeManager_IsTrunkAudioSlotAvailable of gCarCustomizeManager.
    bool trunkSlotAvailable(reg32 slot, bool* available)
    {
        const reg32 part = rc::ld32(CarCustomizeManager + 4 * (356 + 34));
        if (!part)
        {
            *available = false;
            return true;
        }
        if (!call(app, cpu, sub_61b500, { hash("NUMSLOTS"), 0 }, part))
            return false;
        if (cpu.eax)
        {
            *available = slot <= 34 + cpu.eax;
            return true;
        }
        if (!call(app, cpu, sub_6103f0, { slot }, CarCustomizeManager))
            return false;
        *available = (cpu.eax & 0xff) != 0;
        return true;
    }

    bool mainMenu(int type);

    win32::WinApplication* app;
    x86::CPU& cpu;
    const reg32 screen, package;
};

bool Setup::mainMenu(int type)
{
    const CarFiles files(type);
    bool loaded = false;
    if (!animLoaded(&loaded))
        return false;
    if (loaded)
    {
        if (!call(app, cpu, sub_4c18b0, { 1 }))
            return false;
        if (cpu.eax)
        {
            if (!call(app, cpu, sub_4c18b0, { 0 }))
                return false;
            if (!cpu.eax && !call(app, cpu, sub_4c1860, { 0, 0, One }))
                return false;
        }
        else if (!call(app, cpu, sub_4c1860, { 1, 0, One }))
            return false;
    }
    rc::st32(screen + 0x28, hash("HELP_CARSPECIALTIES_SHOP_MAIN"));
    if (rc::ld32(HudMode) != 1 &&
        !call(app, cpu, sub_53ab30, { 163, hash("VISUAL_PART_CUSTOM_HUDS"), hash("UI_ICE_GAUGES"), 0xffffffff,
                                      unlimiter::guestText("UI_CustomHUDOverlay.fng") }, screen))
        return false;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: [Specialties] of the car's file over _General.ini's
    if (files.on("Specialties", "Neon", 1))
    {
        reg32 option = 0;
        if (!allocate(0x60, &option))
            return false;
        if (option)
        {
            if (!call(app, cpu, sub_53aa80, { 7, 158, hash("VISUAL_PART_NEON"), hash("UI_ICE_NEON") }, option) ||
                !call(app, cpu, sub_539fb0, {}))
                return false;
            rc::st8(option + 34, uint8_t(cpu.eax));
            rc::st8(option + 35, 1);
            if (!addOption(option))
                return false;
        }
    }
    struct Entry { const char* key; reg32 slot; const char* icon; const char* text; reg32 word; };
    static const Entry Before[] = {
        { "WindowTint", 153, "VISUAL_PART_WINDOW_TINTING", "UI_ICE_TINT", 0xffffffff },
        { "HeadlightColor", 159, "VISUAL_PART_HEAD_LIGHT_COLOR", "UI_ICE_HEADLIGHTS", 0xffffffff },
        { "NosPurge", 162, "VISUAL_PART_NOS_PURGE", "UI_ICE_NOS_PURGE", 0xffffffff },
        { "Hydraulics", 161, "VISUAL_PART_HYDRAULICS", "UI_ICE_HYDRAULICS", 0xffffffff },
    };
    for (const Entry& e : Before)
        if (files.on("Specialties", e.key, 1) && !selection(e.slot, e.icon, e.text, e.word))
            return false;
    if (files.on("Specialties", "TrunkAudio", 1))
    {
        reg32 option = 0;
        if (!allocate(0x60, &option))
            return false;
        if (option && (!call(app, cpu, sub_53aac0, {}, option) || !addOption(option)))
            return false;
    }
    static const Entry After[] = {
        { "Spinners", 29, "VISUAL_PART_SPINNERS", "UI_ICE_SPINNERS", 0xffffffff },
        { "SplitHoods", 9, "VISUAL_PART_SPLIT_HOODS", "UI_ICE_HOOD", 0 },
        { "Doors", 160, "VISUAL_PART_SCISSOR_DOORS", "UI_ICE_DOORS", 2 },
    };
    for (const Entry& e : After)
        if (files.on("Specialties", e.key, 1) && !selection(e.slot, e.icon, e.text, e.word))
            return false;
    if (files.on("Specialties", "LicensePlate", 0) &&
        !selection(33, "VISUAL_PART_LICENSE_PLATES", "UI_ICE_LICENSE_PLATES", 0xffffffff))
        return false;
    return call(app, cpu, sub_4954e0, { package, TrunkOverlayA }) && call(app, cpu, sub_4954e0, { package, TrunkOverlayB });
}

bool Setup::run()
{
    int type = 0;
    if (!tuningCarType(app, cpu, &type) ||
        !call(app, cpu, sub_495460, { package, Title, hash("CUSTOMIZE_TITLE_INTERIORS_SHOP") }))
        return false;
    switch (rc::ld32(IceMode))
    {
    case 0:
        if (!mainMenu(type))
            return false;
        break;
    case 2:
        if (!trunkScreen(1, "HELP_CARSPECIALTIES_SHOP_TRUNKLAYOUT_SELECT"))
            return false;
        {
            reg32 option = 0;
            if (!allocate(0x5c, &option))
                return false;
            if (option)
            {
                if (!call(app, cpu, sub_53a9d0, { 34, hash("AUDIO_ICON_CONFIGURE_TRUNK_LAYOUT"),
                                                  hash("UI_ICE_TRUNK_AUDIO_LAYOUT_SELECTION"), 0, 1,
                                                  rc::ld32(IceSideBarOverlayName) }, option))
                    return false;
                rc::st32(option + 0x54, 0xffffffff);
                if (!addOption(option) || !call(app, cpu, sub_556930, {}, screen))
                    return false;
            }
        }
        break;
    case 3:
        if (!trunkScreen(0, "HELP_CARSPECIALTIES_SHOP_TRUNKLAYOUT_OR_COMPONENTS_SELECT"))
            return false;
        {
            reg32 option = 0;
            if (!allocate(0x60, &option))
                return false;
            if (option && (!call(app, cpu, sub_53aa80, { 4, 35, hash("AUDIO_ICON_COMPONENTS"),
                                                         hash("UI_ICE_TRUNK_AUDIO_COMPONENTS") }, option) ||
                           !addOption(option)))
                return false;
        }
        if (!selection(34, "AUDIO_ICON_CONFIGURE_TRUNK_LAYOUT", "UI_ICE_TRUNK_AUDIO_LAYOUT_SELECTION", 0xffffffff, true))
            return false;
        break;
    case 4:
    case 5:
        if (!trunkScreen(0, "HELP_CARSPECIALTIES_SHOP_AUDIOCOMPONENTS_SELECT"))
            return false;
        for (reg32 slot = 35; slot <= 46; ++slot)
        {
            bool available = false;
            if (!trunkSlotAvailable(slot, &available))
                return false;
            if (available &&
                !selection(slot, "VISUAL_PART_TRUNK_AUDIO", "UI_ICE_TRUNK_AUDIO_COMPONENT", 0xffffffff, true))
                return false;
        }
        break;
    default:
        break;
    }
    if (!call(app, cpu, sub_50b8a0, { package }) || !callVirtual(app, cpu, screen + 0x4c, 0x20, { cpu.eax }))
        return false;
    return call(app, cpu, sub_547090, { 0 }, screen);
}

}

void sub_5593e0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_5593e0_guest(app, cpu);
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: IceSelectionScreen_Setup
    if (Setup(app, cpu).run())
        cpu.esp += 4;
}

}

}
