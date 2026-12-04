// The strings of Binary 2.8.3's mainkeys/underground2.txt the Bayview's Best install needs (docs/bayview.md).
#include "bayview_install.h"

namespace ug2 { namespace bayview {

const std::vector<const char*>& listKeys()
{
    static const std::vector<const char*> keys = {
        "ARC_WINDOWHIGHLIGHTS_A_Y_NR2",     // a GlobalB texture Nikki names from the list, not its own name field
    };
    return keys;
}

}}
