// RidePhysicsInfo::RebuildPhysicsInfo 0x5B4DC0 (thiscall, ret 0xC): NFSU2 Unlimiter's, track width from part attributes.

#include "unlimiter_guest.h"
#include "../mods_runtime.h"

namespace ug2
{

void sub_5b4dc0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_61b500(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

using namespace unl;

namespace
{

float asFloat(reg32 value)
{
    float f;
    memcpy(&f, &value, 4);
    return f;
}

// Tire offsets of the RideInfo 16 bytes before the physics.
bool tireOffsets(win32::WinApplication* app, x86::CPU& cpu, reg32 physics, float* front, float* rear)
{
    const reg32 ride = physics - 16;
    const reg32 fender = rc::ld32(ride + 4 * (356 + 23)), quarter = rc::ld32(ride + 4 * (356 + 24));
    const reg32 wide = rc::ld32(ride + 4 * (356 + 6));
    auto read = [&](reg32 part, const char* key, float* out) {
        if (!call(app, cpu, sub_61b500, { hash(key), 0 }, part))
            return false;
        *out = asFloat(cpu.eax);
        return true;
    };
    *front = *rear = 0;
    if (wide && rc::ld8(ride + 2104 + 6) == 1)
        return read(wide, "FRONT_TIRE_OFFSET", front) && read(wide, "REAR_TIRE_OFFSET", rear);
    if (fender && rc::ld8(ride + 2104 + 23) == 1 && !read(fender, "FRONT_TIRE_OFFSET", front))
        return false;
    return !(quarter && rc::ld8(ride + 2104 + 24) == 1 && !read(quarter, "REAR_TIRE_OFFSET", rear));
}

}

void sub_5b4dc0(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 physics = cpu.ecx, type = rc::ld32(physics);
    if (!modrt::unlExtraCustomization || type == 0xffffffff)
    {
        sub_5b4dc0_guest(app, cpu);
        return;
    }
    float front = 0, rear = 0;
    if (!tireOffsets(app, cpu, physics, &front, &rear))
        return;
    cpu.ecx = physics;
    if (front == 0 && rear == 0)
    {
        sub_5b4dc0_guest(app, cpu);
        return;
    }
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: deviation: the game's 0x5B4DC0 on offset car data
    const reg32 info = rc::ld32(unlimiter::CarTypeInfoArray) + type * unlimiter::CarTypeInfoSize + 0x110;
    static const int Index[8] = { 11, 12, 23, 24, 35, 36, 47, 48 };
    reg32 saved[8];
    for (int k = 0; k < 8; ++k)
    {
        const reg32 at = info + 4 * reg32(Index[k]);
        saved[k] = rc::ld32(at);
        const float offset = k < 4 ? front : rear;
        const bool add = k == 0 || k == 1 || k == 6 || k == 7;
        rc::stf32(at, add ? rc::ldf32(at) + offset : rc::ldf32(at) - offset);
    }
    sub_5b4dc0_guest(app, cpu);
    for (int k = 0; k < 8; ++k)
        rc::st32(info + 4 * reg32(Index[k]), saved[k]);
}

}

}
