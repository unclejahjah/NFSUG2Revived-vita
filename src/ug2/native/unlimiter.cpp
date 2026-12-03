// NFSU2 Unlimiter 3.1.1.1337's caves and hooks, called where MOD_SWITCHES (tools/recompiler/games/ug2.py) redirects a call.

#include "../unlimiter.h"
#include <native/common.h>
#include <cstring>
#include <strings.h>

namespace ug2
{

void sub_4022c0(win32::WinApplication* app, x86::CPU& cpu);
void sub_4fe110(win32::WinApplication* app, x86::CPU& cpu);
void sub_513c50(win32::WinApplication* app, x86::CPU& cpu);
void sub_570a30(win32::WinApplication* app, x86::CPU& cpu);
void sub_4ffc90(win32::WinApplication* app, x86::CPU& cpu);
void sub_500b80(win32::WinApplication* app, x86::CPU& cpu);
void sub_610130(win32::WinApplication* app, x86::CPU& cpu);
void sub_575620(win32::WinApplication* app, x86::CPU& cpu);
void sub_60c850(win32::WinApplication* app, x86::CPU& cpu);
void sub_60c8a0(win32::WinApplication* app, x86::CPU& cpu);
void sub_60c8f0(win32::WinApplication* app, x86::CPU& cpu);
void sub_52b370(win32::WinApplication* app, x86::CPU& cpu);
void sub_517f80(win32::WinApplication* app, x86::CPU& cpu);
void sub_518140(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

namespace
{

typedef x86::reg32 reg32;
typedef void (*Guest)(win32::WinApplication*, x86::CPU&);

const reg32 Garage = 0x838438, GarageCount = 0x83843c;

// Guest call with stack words; restores esp (callees may not).
bool call(win32::WinApplication* app, x86::CPU& cpu, Guest callee, std::initializer_list<reg32> words)
{
    const reg32 saved = cpu.esp;
    for (const reg32* w = words.end(); w != words.begin();)
    {
        cpu.esp -= 4;
        rc::st32(cpu.esp, *--w);
    }
    cpu.esp -= 4;
    callee(app, cpu);
    cpu.esp = saved;
    return !cpu.terminate;
}

// bStringHash 0x43DB50.
reg32 stringHash(const std::string& text)
{
    reg32 hash = 0xffffffff;
    for (unsigned char c : text)
        hash = hash * 33 + c;
    return hash;
}

std::string guestString(reg32 address)
{
    std::string text;
    for (; text.size() < 256; ++address)
    {
        const char c = char(rc::ld8(address));
        if (!c)
            break;
        text += c;
    }
    return text;
}

const reg32 FEGroupVtable = 0x79b8e8;

// FEPackage::FindObjectByHash 0x517F80 (thiscall).
bool findObject(win32::WinApplication* app, x86::CPU& cpu, reg32 package, const std::string& name, reg32* object)
{
    cpu.ecx = package;
    if (!call(app, cpu, sub_517f80, { stringHash(name) }))
        return false;
    *object = cpu.eax;
    return true;
}

// The clones of one _FNGFixes.ini section, as CloneObjectstoShowMoreItemsInMenu makes them.
bool cloneObjects(win32::WinApplication* app, x86::CPU& cpu, const unlimiter::ModIni& ini, const char* fix,
                  reg32 package)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Fixes] FNGFix: deviation: the prefix is text, the mod's sprintf takes it as a format
    const int objects = ini.readInteger(fix, "NumberOfObjects", -1);
    const std::string prefix = ini.readString(fix, "ObjectPrefix", "");
    reg32 target = 0;
    int i = 1;
    for (; i <= objects; ++i)
    {
        if (!findObject(app, cpu, package, prefix + std::to_string(i), &target))
            return false;
        if (!target)
        {
            --i;
            if (!findObject(app, cpu, package, prefix + std::to_string(i), &target))
                return false;
            break;
        }
    }
    if (target)
    {
        for (int j = 1; i + j <= objects; ++j)
        {
            cpu.ecx = target;
            cpu.ip = rc::ld32(rc::ld32(target) + 4);
            const reg32 saved = cpu.esp;
            cpu.esp -= 4;
            rc::st32(cpu.esp, 0);
            ::native::callGuest(app, cpu, cpu.ip);
            cpu.esp = saved;
            if (cpu.terminate)
                return false;
            const reg32 clone = cpu.eax;
            rc::st32(clone + 0x10, stringHash(prefix + std::to_string(i + j)));
            rc::st32(clone + 0x58, 0);
            rc::st32(clone + 8, target);
            rc::st32(clone + 4, rc::ld32(target + 4));
            rc::st32(target + 4, clone);
            rc::st32(package + 0x48, rc::ld32(package + 0x48) + 1);
            if (rc::ld32(clone) == FEGroupVtable)
            {
                const int children = int32_t(rc::ld32(clone + 0x60));
                reg32 child = rc::ld32(clone + 0x64), targetChild = rc::ld32(target + 0x64);
                const reg32 last = rc::ld32(clone + 0x68);
                for (int c = 1; c <= children; ++c)
                {
                    if (!child)
                        continue;
                    rc::st32(child + 0x10, rc::ld32(targetChild + 0x10));
                    const std::string childPrefix = ini.readString(fix, ("Child" + std::to_string(c)).c_str(), "");
                    if (!childPrefix.empty())
                        rc::st32(child + 0x10, stringHash(childPrefix + std::to_string(i + j)));
                    if (child == last)
                        break;
                    child = rc::ld32(child + 4);
                    targetChild = rc::ld32(targetChild + 4);
                }
            }
            target = clone;
        }
    }
    cpu.ecx = package;
    return call(app, cpu, sub_518140, {});
}

}

// Cave at 0x6227C8, CarRenderInfo::Render's cabin neon check (replaces jle 0x622D2F).
void unlimiterCabinNeonCheck(win32::WinApplication*, x86::CPU& cpu)
{
    const bool greater = !cpu.flags.zf && cpu.flags.sf == cpu.flags.of;
    if (greater)
        return;
    // NFSU2 Unlimiter 3.1.1.1337 [Fixes] CabinNeonFix: CabinNeonFixCodeCave1; deviation: no cabin neon part is level 0
    cpu.eax = rc::ld32(rc::ld32(cpu.esi + 4) + 0x800);
    const uint8_t level = cpu.eax ? uint8_t(rc::ld8(cpu.eax + 5) >> 5) : 0;
    cpu.ecx = (cpu.ecx & 0xffffff00u) | level;
    if (!level)
        cpu.ip = 0x622d2f;
}

// Cave at 0x622BD9: the cabin neon colour, then mov eax, [esp+0xEC].
void unlimiterCabinNeonColour(win32::WinApplication*, x86::CPU& cpu)
{
    const reg32 self = cpu.esi, esp = cpu.esp;
    const x86::Float factor = cpu.fpu.st(0);
    // NFSU2 Unlimiter 3.1.1.1337 [Fixes] CabinNeonFix: CabinNeonFixCodeCave2, bytes 0x368..0x36F to [esi+0x370]
    reg32 sums[4];
    for (int k = 0; k < 4; ++k)
    {
        const reg32 scaled = rc::ld8(self + 0x36c + reg32(k));
        rc::st32(esp + 0x5c, scaled);
        const x86::Float product = x86::Float(x86::sreg32(scaled)) * factor;
        const x86::reg64 r = x86::reg64(x86::truncInteger64(double(product)));
        cpu.edx = reg32(r >> 32);
        sums[k] = reg32(r);
        if (k < 3)
            sums[k] += rc::ld8(self + 0x368 + reg32(k));
    }
    rc::st32(esp + 0xd8, sums[0]);
    rc::st32(esp + 0x190, sums[1]);
    rc::st32(esp + 0x1f0, sums[2]);
    const reg32 last = rc::ld8(self + 0x36b) + (rc::ld32(esp + 0xd4) + sums[3]);
    auto clamp = [](reg32 v) -> reg32 { return int32_t(v) <= 0 ? 0 : int32_t(v) > 0xfe ? 0xfe : v; };
    const reg32 a = clamp(rc::ld32(esp + 0xd8));
    rc::st32(esp + 0xc0, a);
    const reg32 b = clamp(rc::ld32(esp + 0x190));
    rc::st32(esp + 0xd8, b);
    const reg32 c = clamp(rc::ld32(esp + 0x1f0));
    const reg32 d = clamp(last);
    rc::st32(self + 0x370, (((((d << 8) | c) << 8) | b) << 8) | a);
    cpu.edx = c;
    cpu.ecx = a;
    cpu.eax = rc::ld32(esp + 0xec);
}

namespace
{

const reg32 ZeroToSixtyFactors = 0x7fc120, ZeroToHundredFactors = 0x7fc1d8;
const float LongestTime = 32768.0f; // above the loop's time after 999,999 steps of 1/60 s

// A stat the loop's done test counts as set.
bool statSet(reg32 at)
{
    return double(x86::Float(rc::ldf32a(at))) != 0.0;
}

// A timing stat set, or only ever rewritten as +0.
bool timingSettled(reg32 at, reg32 factors, reg32 type)
{
    if (statSet(at))
        return true;
    const reg32 factor = factors + type * 4;
    volatile float longest = LongestTime;
    x86::Float time = x86::Float(longest);
    time *= x86::Float(x86::Float(rc::ldf32a(factor)));
    const float product = float(time);
    reg32 bits;
    memcpy(&bits, &product, 4);
    return rc::ld32(at) == 0 && !(rc::ld32(factor) & 0x80000000u) && bits == 0;
}

}

// Cave at 0x5B0981: ComputeMiscStats' not-done path (xor al, al).
void unlimiterMiscStatsLoop(win32::WinApplication*, x86::CPU& cpu)
{
    const reg32 stats = cpu.esi, type = rc::ld32(stats);
    cpu.eax &= 0xffffff00u;
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] ComputeMiscStats: deviation (performance only): the loop's last step at once when only +0 can follow
    if (statSet(stats + 0x1c) && statSet(stats + 0x20) && timingSettled(stats + 0x14, ZeroToSixtyFactors, type) &&
        timingSettled(stats + 0x18, ZeroToHundredFactors, type))
    {
        cpu.edx = 0xf423f;
        cpu.ip = 0x5b0994;
    }
}

// Cave at 0x6253ED: the licence plate follows the trunk (replaces the switch on the car type).
void unlimiterLinkLicensePlate(win32::WinApplication*, x86::CPU& cpu)
{
    const reg32 type = cpu.eax;
    const int game = type <= 0x19 && rc::ld8(0x630dbc + type) == 0;
    // NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] LinkLicensePlateToTrunk: LinkLicensePlateToTrunkCodeCave
    if (!unlimiter::carRenderInfo(int32_t(type), unlimiter::LinkLicensePlateToTrunk, game))
        cpu.ip = 0x6259fe;
}

// HasSunroof 0x60C850 (cdecl: car type).
void unlimiterHasSunroof(win32::WinApplication* app, x86::CPU& cpu)
{
    const int type = int32_t(argument(cpu, 0));
    sub_60c850(app, cpu);
    // NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] HasSunroof: HasSunroofCodeCave returns 1 or 0
    cpu.eax = unlimiter::carRenderInfo(type, unlimiter::HasSunroof, int32_t(cpu.eax)) ? 1 : 0;
}

// ShowTrunkUnderInFE 0x60C8F0 (cdecl: car type).
void unlimiterShowTrunkUnder(win32::WinApplication* app, x86::CPU& cpu)
{
    const int type = int32_t(argument(cpu, 0));
    sub_60c8f0(app, cpu);
    // NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] ShowTrunkUnderInFE: the value as read
    cpu.eax = reg32(unlimiter::carRenderInfo(type, unlimiter::ShowTrunkUnderInFE, int32_t(cpu.eax)));
}

// RemoveCentreBrakeWithCustomSpoiler 0x60C8A0 (cdecl: car type).
void unlimiterRemoveCentreBrake(win32::WinApplication* app, x86::CPU& cpu)
{
    const int type = int32_t(argument(cpu, 0));
    sub_60c8a0(app, cpu);
    // NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] RemoveCentreBrakeWithCustomSpoiler: the cave's branch on the value
    cpu.eax = reg32(unlimiter::carRenderInfo(type, unlimiter::RemoveCentreBrakeWithCustomSpoiler, int32_t(cpu.eax)));
}

// FEPackage::Startup 0x52B370 (thiscall, ret 4), then the clones.
void unlimiterFngFix(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 package = cpu.ecx;
    sub_52b370(app, cpu);
    if (cpu.terminate)
        return;
    const reg32 result = cpu.eax;
    // NFSU2 Unlimiter 3.1.1.1337 [Fixes] FNGFix: UnlimiterData\_FNGFixes.ini, NumberOfFNGFixes -1 when missing
    const unlimiter::ModIni ini(unlimiter::FngFixesFile);
    const int fixes = ini.readInteger("FNGFixes", "NumberOfFNGFixes", -1);
    if (fixes == -1)
        return;
    const std::string name = guestString(rc::ld32(package + 0xc));
    for (int fix = 1; fix <= fixes; ++fix)
    {
        const std::string section = "FNG" + std::to_string(fix);
        if (strcasecmp(name.c_str(), ini.readString(section.c_str(), "FNGName", "").c_str()))
            continue;
        if (!cloneObjects(app, cpu, ini, section.c_str(), package))
            return;
    }
    cpu.eax = result;
}

// The per-car initialiser 0x4022C0 (ret) of LoaderCarInfo's car loop.
void unlimiterCarInfo(win32::WinApplication* app, x86::CPU& cpu)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] DoUnlimiterStuffCodeCave: once per load, before the loop's first bound
    if (cpu.ecx == rc::ld32(unlimiter::CarTypeInfoArray) + 0x110)
        unlimiter::carInfoLoaded();
    sub_4022c0(app, cpu);
}

// The part attribute lookup 0x4FE110 of LoaderCarInfo's part loop.
void unlimiterParts(win32::WinApplication* app, x86::CPU& cpu)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] DoUnlimiterStuffCodeCave2: once per load, at the first part
    if (cpu.ecx == rc::ld32(unlimiter::CarPartPartsTable))
        unlimiter::partsLoaded();
    sub_4fe110(app, cpu);
}

// BuildCarList 0x513C50 as the mod patches it (thiscall, ret 4).
void unlimiterCarLotList(win32::WinApplication* app, x86::CPU& cpu)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] car lot: deviation: the 256 ones are reset at every call
    uint8_t lot[256];
    memset(lot, 1, sizeof(lot));
    const reg32 self = cpu.ecx, list = argument(cpu, 0);
    if (int32_t(rc::ld32(GarageCount)) > 0)
    {
        int32_t index = 0;
        for (reg32 entry = 0;; entry += 0xc)
        {
            if (int32_t(entry) >= 0 && index < int32_t(rc::ld32(GarageCount)))
            {
                const reg32 car = entry + rc::ld32(Garage);
                if (car)
                {
                    if (!call(app, cpu, sub_570a30, {}))
                        return;
                    const reg32 key = rc::ld32(car + (cpu.eax ? 8 : 4));
                    if (!call(app, cpu, sub_4ffc90, { key }))
                        return;
                    const reg32 found = cpu.eax;
                    if (found)
                    {
                        cpu.ecx = self;
                        if (!call(app, cpu, sub_500b80, { rc::ld32(found + 8) }))
                            return;
                        if (!(cpu.eax & 0xff))
                        {
                            if (!call(app, cpu, sub_610130, { rc::ld32(car) }))
                                return;
                            const reg32 type = rc::ld32(cpu.eax + 0x840);
                            // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] CarLotFixCodeCaveWrite: CarLotUnlockData[type] = 0
                            if (type < sizeof(lot))
                                lot[type] = 0;
                        }
                    }
                }
            }
            if (!(++index < int32_t(rc::ld32(GarageCount))))
                break;
        }
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] Car Type Unlimiter: the bound the count byte at 0x513D1D gives
    const int32_t bound = int8_t(rc::ld8(unlimiter::CarLotBound));
    for (int32_t type = 0;; )
    {
        // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] CarLotFixCodeCaveRead: CarLotUnlockData[type]
        if (lot[type & 0xff])
        {
            if (!call(app, cpu, sub_575620, { 0xc }))
                return;
            const reg32 node = cpu.eax;
            if (node)
                rc::st32(node + 8, reg32(type));
            const reg32 last = rc::ld32(list + 4);
            rc::st32(last, node);
            rc::st32(list + 4, node);
            rc::st32(node + 4, last);
            rc::st32(node, list);
        }
        if (!(++type < bound))
            break;
    }
    cpu.esp += 8;
}

// Translated 0x513C50 while its 46-byte array holds every car.
void unlimiterCarLot(win32::WinApplication* app, x86::CPU& cpu)
{
    if (unlimiter::carCount() <= int(unlimiter::StockCars))
        sub_513c50(app, cpu);
    else
        unlimiterCarLotList(app, cpu);
}

}

}
