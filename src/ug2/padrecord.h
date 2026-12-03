#ifndef UG2_PADRECORD_H_
#define UG2_PADRECORD_H_

// pad_record (DEV_TOOLS): menu presses as boot_steps tokens anchored to screens (record_steps.txt), then the drive as
// pad_script lines (record_pad.txt), counted as the pad_script replay counts.

#include <cstdint>
#include <string>

namespace ug2 { namespace padrecord {

void configure();
// Once per rendered frame in the front-end hook.
void menuFrame(uint32_t frame, const std::string& bootScreen, const std::string& screen);
// Once per padbind frame; driving: the race map is active in game state 6.
void driveFrame(bool driving);

}}

#endif
