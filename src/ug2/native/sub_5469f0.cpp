// ChooseDecalCategory::Setup 0x5469F0 (thiscall): NFSU2 Unlimiter's ChooseDecalCategory_Setup, decal slots per layout.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_5469f0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_5218b0(win32::WinApplication* app, x86::CPU& cpu);
void sub_520ff0(win32::WinApplication* app, x86::CPU& cpu);
void sub_52ff60(win32::WinApplication* app, x86::CPU& cpu);
void sub_6102f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_5453b0(win32::WinApplication* app, x86::CPU& cpu);
void sub_53bcf0(win32::WinApplication* app, x86::CPU& cpu);
void sub_545460(win32::WinApplication* app, x86::CPU& cpu);
void sub_50ca00(win32::WinApplication* app, x86::CPU& cpu);
void sub_50ca50(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

class Setup
{
public:
    Setup(win32::WinApplication* app, x86::CPU& cpu) : app(app), cpu(cpu), menu(cpu.ecx) {}
    bool run();

private:
    bool option(reg32 id, reg32 decal, reg32 icon, reg32 text, bool lock = false)
    {
        return call(app, cpu, lock ? sub_52ff60 : sub_520ff0, { id, decal, icon, text }, menu);
    }

    // A layout's decal slots, by the installed layout part.
    bool slots(reg32 layoutSlot, int fallback, reg32 first, const char* icon, const char* format)
    {
        if (!call(app, cpu, sub_5218b0, { layoutSlot }, CarCustomizeManager0))
            return false;
        int count = int32_t(cpu.eax);
        if (!count)
            count = fallback;
        for (int i = 1; i <= count; ++i)
        {
            const std::string n = std::to_string(i);
            const reg32 iconHash = icon ? hash(icon) : hash(std::string(format) + n);
            if (!option(first + reg32(i), 1, iconHash, hash("DECAL_SLOT" + n)))
                return false;
        }
        return true;
    }

    // A quarter panel's layouts; the second without widebody.
    bool panel(reg32 first, reg32 second, const char* layout2, const char* layout1)
    {
        if (!option(first, 0, hash(layout2), hash("DECAL_LAYOUT1")) || !call(app, cpu, sub_6102f0, { 6 }, CarCustomizeManager))
            return false;
        const reg32 wide = cpu.eax;
        if ((!wide || (rc::ld8(wide + 5) & 0xe0) == 0) && !option(second, 0, hash(layout1), hash("DECAL_LAYOUT2")))
            return false;
        rc::st32(menu + 0x28, hash("HELP_DECAL_SUBMENU"));
        return true;
    }

    win32::WinApplication* app;
    x86::CPU& cpu;
    const reg32 menu;
};

bool Setup::run()
{
    rc::st32(menu + 0x28, hash("HELP_GRAPHICS_SHOP_DECAL_SELECT_CATEGORY"));
    if (rc::ld32(menu + 0x50) != menu + 0x50)
        return true;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: the decal slots of the installed layout part
    bool ok = true;
    switch (rc::ld32(menu + 0x154))
    {
    case 0x20006: ok = slots(57, 1, 136, "DECAL_LREAR_QP_LAYOUT2", nullptr); break;
    case 0x20007: ok = slots(57, 2, 136, nullptr, "DECAL_LREAR_QP_L1_SLOT"); break;
    case 0x20008: ok = slots(58, 1, 144, "DECAL_RREAR_QP_LAYOUT2", nullptr); break;
    case 0x20009: ok = slots(58, 2, 144, nullptr, "DECAL_RREAR_QP_L1_SLOT"); break;
    case 0x2000a: ok = slots(52, 4, 96, nullptr, "DECAL_HOOD_L1_SLOT"); break;
    case 0x2000b: ok = slots(52, 4, 96, nullptr, "DECAL_HOOD_L2_SLOT"); break;
    case 0x10001: ok = slots(55, 6, 120, nullptr, "DECAL_LEFTDOOR_SLOT"); break;
    case 0x10002: ok = slots(56, 6, 128, nullptr, "DECAL_RIGHTDOOR_SLOT"); break;
    case 0x10003: ok = panel(0x20006, 0x20007, "DECAL_LREAR_QP_LAYOUT2", "DECAL_LREAR_QP_LAYOUT1"); break;
    case 0x10004: ok = panel(0x20008, 0x20009, "DECAL_RREAR_QP_LAYOUT2", "DECAL_RREAR_QP_LAYOUT1"); break;
    case 0x10005:
        ok = option(0x2000a, 0, hash("DECAL_HOOD_LAYOUT1"), hash("DECAL_LAYOUT1")) &&
             option(0x2000b, 0, hash("DECAL_HOOD_LAYOUT2"), hash("DECAL_LAYOUT2"));
        rc::st32(menu + 0x28, hash("HELP_DECAL_SUBMENU"));
        break;
    case 0x10006:
        ok = slots(53, 1, 104, "DECAL_ZONE_WINDSHIELD", nullptr);
        rc::st32(menu + 0x28, hash("HELP_DECAL_SUBMENU"));
        break;
    case 0x10007:
        ok = slots(54, 1, 112, "DECAL_ZONE_REARWINDOW", nullptr);
        rc::st32(menu + 0x28, hash("HELP_DECAL_SUBMENU"));
        break;
    default:
    {
        static const std::pair<reg32, const char*> Zones[] = {
            { 0x10006, "DECAL_ZONE_WINDSHIELD" }, { 0x10007, "DECAL_ZONE_REARWINDOW" }, { 0x10005, "DECAL_ZONE_HOOD" },
            { 0x10001, "DECAL_ZONE_LEFTDOOR" }, { 0x10002, "DECAL_ZONE_RIGHTDOOR" }, { 0x10003, "DECAL_ZONE_LEFTPANEL" },
            { 0x10004, "DECAL_ZONE_RIGHTPANEL" },
        };
        for (const auto& z : Zones)
            if (!(ok = option(z.first, 0, hash(z.second), hash(z.second), true)))
                break;
        break;
    }
    }
    if (!ok)
        return false;
    const reg32 last = rc::ld8(menu + reg32(int32_t(int16_t(rc::ld16(menu + 342)))) + 356);
    if (!callVirtual(app, cpu, menu + 0x4c, 0x20, { last }))
        return false;
    if (rc::ld32(FEDatabase) == 1)
    {
        if (!call(app, cpu, sub_5453b0, {}, menu) || !call(app, cpu, sub_53bcf0, {}, menu))
            return false;
    }
    else if (!call(app, cpu, sub_545460, {}, menu))
        return false;
    if (!callVirtual(app, cpu, menu, 0x10, {}))
        return false;
    const reg32 head = rc::ld32(menu + 0x50), tail = rc::ld32(menu + 0x54), current = rc::ld32(menu + 0x58);
    if (current == (head ? head - 4 : 0))
        return call(app, cpu, sub_50ca00, { rc::ld32(menu + 4 * 51) });
    if (current == (tail ? tail - 4 : 0))
        return call(app, cpu, sub_50ca00, { rc::ld32(menu + 4 * 52) });
    return call(app, cpu, sub_50ca50, { rc::ld32(menu + 4 * 51) }) && call(app, cpu, sub_50ca50, { rc::ld32(menu + 4 * 52) });
}

}

void sub_5469f0(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!modrt::unlExtraCustomization)
    {
        sub_5469f0_guest(app, cpu);
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: ChooseDecalCategory_Setup
    if (Setup(app, cpu).run())
        cpu.esp += 4;
}

}

}
