/* hiddenraces.c -- the career's hidden races on the map like the others, as MaxHwoy's Show Hidden Races Mod
 * (nfsmods.xyz/mod/1583) and nfsu2.xyz's Show Hidden Races have them: from nfsu2-web's runtime/hiddenraces.c
 * (th0mk/nfsu2-web @9e02302, MIT), on the Vita port with scripts/NFSU2FreeRoam.ini's HiddenRaces (Vita Settings,
 * Mods: Show hidden races; off at first) in place of settings.ini's show_hidden_races.
 *
 * GLOBAL\GlobalB's career chunk holds the races ([0x8383E0] x [0x8383E4], 0x88 bytes: +0x7F hidden) and the 6 stages
 * ([0x83841C] x [0x838418], 0x50 bytes: +0x30..+0x34 the most circuits, sprints, drags, drifts and Street X races open
 * at once, 1 to 4).  33 races are hidden: STAGE_0_CIRCUIT_0 and S2_H_* to S5_H_*.  The mod clears +0x7F on all 33 and
 * sets each stage's 5 caps to 8, so the races once hidden join the pick without taking others off the map.  Here the
 * same in memory, once the tables are loaded (a profile keeps none of it: with the setting off again a career is as it
 * was; races open stay open).  Called every frame from free roam's frame hook (roam_vita.cpp), free roam with others on
 * or off. */
#include "mp/cpu.h"
#include <stdint.h>
#include <string.h>
#include <strings.h>

const char *roam_opt(const char *name);   /* roam_vita.cpp: the .ini's value for nfsu2-web's environment name */
void roam_log(const char *fmt, ...);

#define G_RACES         0x008383e0u   /* the races, RACE_SZ each, [G_NRACES] of them */
#define G_NRACES        0x008383e4u
#define G_STAGES        0x0083841cu   /* the stages, STAGE_SZ each, [G_NSTAGES] of them */
#define G_NSTAGES       0x00838418u
#define RACE_SZ         0x88u
#define STAGE_SZ        0x50u
#define R_HIDDEN        0x7fu         /* race: 1 hidden */
#define S_CAPS          0x30u         /* stage: 5 caps, a signed byte each */
#define CAP             8

static int g_on = -1;
static uint32_t g_done;               /* the race table changed */

static int committed(uint32_t a, uint32_t n){ return a && n && mem_is_committed(a) && mem_is_committed(a + n - 1u); }

void hiddenraces_frame(void){
    if (g_on < 0){
        const char *v = roam_opt("NFSU2_SHOW_HIDDEN_RACES");
        g_on = v && (!strcmp(v, "1") || !strcasecmp(v, "on") || !strcasecmp(v, "true"));
    }
    if (!g_on || !nfsu2_guest_base) return;
    uint32_t races = MR32(G_RACES), nr = MR32(G_NRACES), stages = MR32(G_STAGES), ns = MR32(G_NSTAGES);
    if (!races || races == g_done || nr > 1024u || ns > 16u || !committed(races, nr * RACE_SZ) || !committed(stages, ns * STAGE_SZ))
        return;
    int n = 0, caps = 0;
    for (uint32_t i = 0; i < nr; i++)
        if (MR8(races + i * RACE_SZ + R_HIDDEN)){ MR8(races + i * RACE_SZ + R_HIDDEN) = 0; n++; }
    for (uint32_t s = 0; s < ns; s++)
        for (uint32_t k = 0; k < 5u; k++){
            uint32_t a = stages + s * STAGE_SZ + S_CAPS + k;
            int8_t v = (int8_t)MR8(a);                    /* -1: no cap */
            if (v >= 0 && v < CAP){ MR8(a) = CAP; caps++; }
        }
    g_done = races;
    roam_log("[career] show hidden races: %d of %u races out of hiding, %d of the %u stages' caps raised to %d",
             n, nr, caps, ns, CAP);
}
