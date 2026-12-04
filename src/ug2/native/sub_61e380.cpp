// Native sub_61e380 (the rain at a place, st0): the same weather for everyone in free roam, as nfsu2.xyz
// (nfsu2-web runtime/overrides.c sub_0061e380, archived 9e02302). The game's rain formula reads the world timer
// (0x7FB718, seconds, float), which starts at 1 s with each World, so each player had their own weather. In free
// roam's world with free roam with others on (roam_game.c roam_game_shared_weather) the formula reads the device's
// UTC time mod 360 s instead, the same for everyone whose clock is right; the formula and its zones stay the game's,
// so it rains as often and as long. Solo, races, the Dyno Shop and LAN keep the game's clock.

#include <native/common.h>
#include <sys/time.h>

extern "C" int roam_game_shared_weather(void) __attribute__((weak));   // roam_game.c

namespace ug2
{

void sub_61e380_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

namespace
{

const x86::reg32 WorldSeconds = 0x007FB718;   // WorldTimer in seconds (float)
const x86::reg32 WorldTicks = 0x0086518C;     // WorldTimer, 1/4000 s: a new value each world step

float sharedSeconds()
{
    // read once a world step: the car physics asks once per car
    static x86::reg32 at = ~0u;
    static float t = 0.0f;
    const x86::reg32 tick = rc::ld32(WorldTicks);
    if (tick != at)
    {
        timeval tv;
        gettimeofday(&tv, nullptr);
        t = float(double(tv.tv_sec % 360) + double(tv.tv_usec) * 1e-6);
        at = tick;
    }
    return t;
}

}

void sub_61e380(win32::WinApplication* app, x86::CPU& cpu)
{
    if (!roam_game_shared_weather || !roam_game_shared_weather())
    {
        sub_61e380_guest(app, cpu);
        return;
    }
    const float own = rc::ldf32(WorldSeconds);
    rc::store<float>(WorldSeconds, sharedSeconds());
    sub_61e380_guest(app, cpu);
    rc::store<float>(WorldSeconds, own);
}

}

}
