// The Visual Reputation Remover's switch, shared by the game and the launcher. Its patches: applyPatches
// (src/ug2/mods_runtime.cpp), src/ug2/native/novisrep.cpp and sub_5234c0.cpp, MOD_SWITCHES.

#include "no_visual_rep.h"
#include "../setting.h"

namespace ug2 { namespace modreq {

// NFSU/NFSU2 Visual Reputation Remover 1.1 [NFSU2] RemoveVisualRep: the port's own key; the mod is always on, needs no files
MOD_SETTING(Setting, VisualRepRemover, novisrep::Name, "Visual Rating Removal", novisrep::IniPath, novisrep::Section,
            novisrep::Key)

}}
