#ifndef MODS_EU_CARS_H_
#define MODS_EU_CARS_H_

// The EU cars that EU Car Content needs: one file list for the game's check and the launcher's download.

namespace ug2 { namespace eucars {

const char* const Cars[] = { "CORSA", "PEUGOT106" };
// The files every racing car folder has: GEOMETRY.BIN is named in GLOBALB.BUN, the rest are CARS\%s\... paths in
// SPEED2.EXE.
const char* const CarFiles[] = { "GEOMETRY.BIN", "TEXTURES.BIN", "VINYLS.BIN", "PARTS_ANIMATIONS.bin" };

}}

namespace ug2 { namespace mods {

struct Download;
// Extra Options' download (launcher).
Download euCarsDownload();

}}

#endif
