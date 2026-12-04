#ifndef UG2_GARAGE_H_
#define UG2_GARAGE_H_

#include <lib/winapp.h>

// nfsu2.xyz's career garage (garage.cpp): 10 car slots, and Trade Car in the garage's car select.

namespace ug2 { namespace garage {

// The help bar's fill (native sub_54e6e0, before the game's): Trade Car on the garage's car select.
void beforeHelpBar(x86::CPU& cpu);
// Every frame (freeroam::frame): slots 6-10 written beside a profile the game has saved.
void frame();

}}

#endif /* !UG2_GARAGE_H_ */
