#ifndef UG2_NITROGAS_H_
#define UG2_NITROGAS_H_

// nitro_accelerates: the game's nitro event also sends its throttle event at full, whatever the controls are.

#include <cstdint>

namespace win32 { class WinApplication; }
namespace x86 { struct CPU; }

namespace ug2 { namespace nitrogas {

struct Throttle
{
    uint8_t player = 0;     // last throttle event value
    bool    nitro = false;  // held

    uint8_t value() const { return nitro ? 0xFF : player; }
};

// Reads nitro_accelerates; off hooks nothing.
void install(win32::WinApplication& app);
// Per frame: lets go when the game drops its nitro listener.
void frame(win32::WinApplication* app, x86::CPU& cpu);

}}

#endif /* !UG2_NITROGAS_H_ */
