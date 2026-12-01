#ifndef UG2_VISIBILITY_H_
#define UG2_VISIBILITY_H_

// Baked visibility (dev_visibility_tables): per race track, the scenery each spot of the track never sees, from
// visibility/<track>.vis in the game folder. Player views only.

#include <cstdint>

namespace ug2 { namespace visibility {

extern bool g_on;

// Reads dev_visibility_tables.
void configure();

// True when the table hides instance index of section sec from cull info ci's camera.
bool hidden(uint32_t sec, uint32_t index, uint32_t inst, uint32_t ci);

}}

#endif /* !UG2_VISIBILITY_H_ */
