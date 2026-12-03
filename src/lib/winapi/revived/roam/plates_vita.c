/* plates_vita.c -- our license plate's text for free roam's HELLO (roam_core.c, core 17, RC_HF_PLATE): the other
 * players see it on our car, as nfsu2.xyz's License plate (Settings, Online) is seen.  scripts/NFSU2FreeRoam.ini's Plate
 * (Vita Settings, Free Roam: License plate), up to 8 letters and digits, taken in capitals; none: the game's own plate.
 * As nfsu2-web's runtime/plates.c take(): one that is not capitals and digits, or reads as a slur (names.h), is none.
 * Only the text: drawing plates on the cars (ours and friends') needs plates.c's overrides of the cars' drawing, not
 * here yet. */
#include "roam_core.h"
#include "names.h"
#include <ctype.h>
#include <string.h>

const char *roam_opt(const char *name);   /* roam_vita.cpp */
void roam_log(const char *fmt, ...);

const char *roam_host_plate_mine(void){
    static int read;
    static char mine[RC_PLATE_MAX + 1];
    if (read) return mine;
    read = 1;
    const char *v = roam_opt("NFSU2_LICENSE_PLATE");
    char t[RC_PLATE_MAX + 2] = {0};
    size_t n = 0;
    for (; v && v[n] && n <= RC_PLATE_MAX; n++) t[n] = (char)toupper((unsigned char)v[n]);
    t[n] = 0;
    if (n > RC_PLATE_MAX || !rc_plate_ok(t, (uint32_t)n)){
        if (n) roam_log("[plates] Plate: not a plate (letters and digits, at most %d): the game's own", RC_PLATE_MAX);
        n = 0;
    } else if (n && name_plate_blocked(t)){
        roam_log("[plates] Plate: not allowed: the game's own");
        n = 0;
    }
    memcpy(mine, t, n);
    mine[n] = 0;
    if (n) roam_log("[plates] ours: %s", mine);
    return mine;
}
