#ifndef UG2_CAREERXYZ_H_
#define UG2_CAREERXYZ_H_

#include <lib/winapp.h>

// nfsu2.xyz's career changes (careerxyz.cpp): unique parts after Caleb, the pause menu's Save.

namespace ug2 { namespace careerxyz {

// Before guest code runs.
void configure(win32::WinApplication& app);
// menu_entry.cpp's AddOption hook, after the game's add: Save after the pause menu's Return to Explore Mode.
void afterAddOption(win32::WinApplication* app, x86::CPU& cpu, x86::reg32 menu, x86::reg32 item);
// Every frame (freeroam::frame).
void frame();
bool saving();

}}

#endif /* !UG2_CAREERXYZ_H_ */
