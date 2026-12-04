/* plates_vita.c -- our license plate's text for free roam's HELLO (roam_core.c, core 17, RC_HF_PLATE): the other
 * players see it on our car, as nfsu2.xyz's License plate (Settings, Online) is seen.  scripts/NFSU2FreeRoam.ini's Plate
 * (Vita Settings, Free Roam: License plate), up to 8 letters and digits, taken in capitals; none: the game's own plate.
 * As nfsu2-web's runtime/plates.c take(): one that is not capitals and digits, or reads as a slur (names.h), is none.
 * The drawing, after nfsu2-web's runtime/plates.c (MIT): our car wears it out in the world, and in the front end the
 * car shown when it is of the type we drive (the garage, the shops); friends' cars in free roam wear theirs (their
 * HELLO's, roam_game.c plates_peers).  Never in a race over the network: every car wears the game's plate there.
 * The game's plate is one texture, LICENSE_PLATE (128x64 DXT1), named in each car model's texture table, shared by
 * every car of the model: while a car with a plate of its own is drawn (0x620AE0, showoff.c: plates_begin/_end), each
 * of its models going into the render lists (0x5C5930, src/ug2/native/sub_5c5930.cpp: plates_model) has its
 * LICENSE_PLATE entry pointed at that plate's TextureInfo, and back right after.  A plate's TextureInfo is a copy of
 * the game's with pixels of its own (plate_image.c, A8R8G8B8) and the game's texture made from them (0x5CE170), one
 * per text, PLATE_SLOTS at most; one no car wanted for FREE_FRAMES goes (its texture released, its memory freed).
 * Built in only where the .ini's Plate is set or a friend's car has one: with neither, nothing here runs. */
#include "roam_core.h"
#include "names.h"
#include "plate_image.h"
#include "mp/cpu.h"
#include "mp/guest.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

const char *roam_opt(const char *name);   /* roam_vita.cpp */
void roam_log(const char *fmt, ...);

static int  g_plate_read;
static char g_plate[RC_PLATE_MAX + 1];
int  roam_host_ini_value(const char *key, char *out, int n);   /* roam_vita.cpp: the .ini's [FreeRoam] key, read now */
void roam_game_plate_changed(const char *plate);             /* roam_game.c: the HELLOs carry the new one */

static void plate_take(const char *v){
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
    memcpy(g_plate, t, n);
    g_plate[n] = 0;
    roam_log("[plates] ours: %s", n ? g_plate : "the game's own");
}
const char *roam_host_plate_mine(void){
    if (!g_plate_read){ g_plate_read = 1; plate_take(roam_opt("NFSU2_LICENSE_PLATE")); }
    return g_plate;
}
/* src/ug2/options_menu.cpp: the Plate row changed (the Car Shop's Stance page, Vita Settings): the .ini's again, now */
void plates_reload(void){
    char v[32] = "";
    roam_host_ini_value("Plate", v, (int)sizeof v);
    g_plate_read = 1;
    char was[RC_PLATE_MAX + 1]; memcpy(was, g_plate, sizeof was);
    plate_take(v);
    if (strcmp(was, g_plate)) roam_game_plate_changed(g_plate);
}

/* ---- the drawing ------------------------------------------------------------------------------------------------ */
long autotest_frame(void);
#define GPTR(a)         (nfsu2_guest_base + (uint32_t)(a))
#define G_FLOW          0x008654a4u   /* 3 the front end, 6 in the world */
#define G_NET_HOST      0x00866a14u
#define G_NET_CLIENT    0x008669f4u
#define G_NET_ONLINE    0x0089cf69u
#define FN_NEW          0x00575620u   /* cdecl (size): operator new */
#define FN_FREE         0x00575630u   /* cdecl (p): operator delete */
#define FN_TEXINFO      0x004901d0u   /* cdecl (hash, default, 0) -> the TextureInfo loaded of that name */
#define FN_TEX_CREATE   0x005ce170u   /* thiscall TextureInfo: its D3D texture from +0x70's pixels */
#define PLATE_HASH      0x029a22f7u   /* bStringHash("LICENSE_PLATE") */
#define PL_CAR          4u
#define RI_CAR          0u            /* a car's render info: its car, +4 its ride (+0 the car type) */
#define RI_RIDE         4u
#define TI_SZ           0x7cu
#define TI_NAME         0x08u
#define TI_HASH         0x24u
#define TI_BYTES        0x38u
#define TI_PAL          0x3cu
#define TI_LEVEL0       0x40u
#define TI_W            0x44u
#define TI_H            0x46u
#define TI_LOG_W        0x48u
#define TI_LOG_H        0x49u
#define TI_KIND         0x4au
#define TI_LEVELS       0x4eu
#define TI_SELF         0x6cu
#define TI_PIXELS       0x70u
#define TI_PALETTE      0x74u
#define KIND_ARGB       0x20u
#define PLAT_SZ         0x20u
#define PLAT_FORMAT     0x14u
#define PLAT_TEX        0x18u
#define PLAT_LIST       0x1cu
#define FMT_DXT1        0x31545844u
#define FMT_ARGB        21u
#define SOLID_COUNT     0x19u
#define SOLID_TABLE     0x2cu
#define FRIENDS         64            /* roam_game.c's slots */
#define PLATE_SLOTS     (FRIENDS + 2)
#define UPLOADS_PER_FRAME 1           /* (the Vita: one texture made a frame) */
#define REUSE_FRAMES    3
#define FREE_FRAMES     900           /* about 30 s at 30 fps */
#define RETRY_FRAMES    60

int plates_fe_car_ours(uint32_t ride);   /* stance_vita.c: the front end's car is of the type we drive */

typedef struct { char text[RC_PLATE_MAX + 1]; uint32_t ti; int ready; long wanted, retry; } Slot;
static Slot g_slot[PLATE_SLOTS];
static struct { uint32_t car; char text[RC_PLATE_MAX + 1]; int slot; } g_friend[FRIENDS];
static int g_mine_slot = -1;
static long g_frame;
static uint32_t g_drawing;
static uint8_t g_stock[PLATE_W * PLATE_H * 4];
static uint32_t g_stock_px;
static uint8_t g_px[PLATE_BYTES];

void plates_friend(int k, uint32_t car, const char *text){
    if (k < 0 || k >= FRIENDS) return;
    g_friend[k].car = car && text && text[0] ? car : 0;
    snprintf(g_friend[k].text, sizeof g_friend[k].text, "%s", g_friend[k].car ? text : "");
}
void plates_forget(void){
    for (int k = 0; k < FRIENDS; k++){ g_friend[k].car = 0; g_friend[k].text[0] = 0; g_friend[k].slot = -1; }
}
static int network_race(void){
    return MR8(G_NET_ONLINE) || (int32_t)MR32(G_NET_CLIENT) > 0 || (int32_t)MR32(G_NET_HOST) > 0;
}
static int find(const char *text){
    for (int i = 0; i < PLATE_SLOTS; i++) if (g_slot[i].ti && g_slot[i].text[0] && !strcmp(g_slot[i].text, text)) return i;
    return -1;
}
static const uint8_t *stock(uint32_t src){
    uint32_t px = guest_rd32(src + TI_PIXELS), plat = guest_rd32(src);
    if (!px || !guest_ok(px, PLATE_W * PLATE_H / 2u - 1u) || MR16(src + TI_W) != PLATE_W || MR16(src + TI_H) != PLATE_H
        || !guest_ok(plat, PLAT_SZ) || MR32(plat + PLAT_FORMAT) != FMT_DXT1) return 0;
    if (px != g_stock_px){ plate_dxt1(GPTR(px), PLATE_W, PLATE_H, g_stock); g_stock_px = px; }
    return g_stock;
}
/* slot i's TextureInfo and texture, new, for text: 1 done */
static int make(int i, const char *text){
    Slot *s = &g_slot[i];
    uint32_t a[3] = { PLATE_HASH, 0, 0 }, src = gcall_main(0, FN_TEXINFO, 0, 3, a);
    if (!guest_ok(src, TI_SZ) || !guest_ok(guest_rd32(src), PLAT_SZ)) return 0;
    if (!plate_image(text, strlen(text), stock(src), g_px)) return 0;
    uint32_t size = TI_SZ + PLAT_SZ + 64u + PLATE_BYTES, ti = gcall_main(0, FN_NEW, 0, 1, &size);
    if (!ti || !guest_ok(ti, size)) return 0;
    uint32_t pl = ti + TI_SZ, pix = (pl + PLAT_SZ + 63u) & ~63u;
    memcpy(GPTR(ti), GPTR(src), TI_SZ); memcpy(GPTR(pl), GPTR(guest_rd32(src)), PLAT_SZ);
    MR32(pl) = MR32(pl + 4u) = 0;
    MR32(pl + PLAT_TEX) = MR32(pl + PLAT_LIST) = 0;
    MR32(pl + PLAT_FORMAT) = FMT_ARGB;
    char nm[24]; snprintf(nm, sizeof nm, "PLATE_%02d", i);
    for (uint32_t q = 0; q < 24u; q++) MR8(ti + TI_NAME + q) = q < strlen(nm) ? (uint8_t)nm[q] : 0;
    MR32(ti) = pl; MR32(ti + TI_SELF) = ti; MR32(ti + TI_PIXELS) = pix; MR32(ti + TI_PALETTE) = 0;
    MR32(ti + TI_HASH) = 0x504c0000u + (uint32_t)i;
    MR32(ti + TI_BYTES) = PLATE_BYTES; MR32(ti + TI_PAL) = 0; MR32(ti + TI_LEVEL0) = PLATE_W * PLATE_H * 4;
    MR16(ti + TI_W) = PLATE_W; MR16(ti + TI_H) = PLATE_H;
    MR8(ti + TI_LOG_W) = 7; MR8(ti + TI_LOG_H) = 6;
    MR8(ti + TI_KIND) = KIND_ARGB; MR8(ti + TI_LEVELS) = PLATE_MIPS;
    memcpy(GPTR(pix), g_px, PLATE_BYTES);
    s->ti = ti;
    gcall_main(0, FN_TEX_CREATE, ti, 0, 0);
    if (!MR32(pl + PLAT_TEX)){ roam_log("[plates] f=%ld slot %d (%s): the game made no texture", autotest_frame(), i, text); return 0; }
    snprintf(s->text, sizeof s->text, "%s", text);
    s->ready = 1;
    return 1;
}
/* slot i gone: its platform record off the game's list of textures (0x5CE170 put it there), its texture released
 * (the D3D object's Release until none holds it), its block freed */
static void drop(int i){
    Slot *s = &g_slot[i];
    uint32_t pl = s->ti ? guest_rd32(s->ti) : 0, tex = pl ? guest_rd32(pl + PLAT_TEX) : 0;
    if (pl && guest_ok(guest_rd32(pl), 7) && guest_ok(guest_rd32(pl + 4u), 7)){
        uint32_t next = MR32(pl), before = MR32(pl + 4u);
        MR32(before) = next; MR32(next + 4u) = before;
        MR32(pl) = MR32(pl + 4u) = 0;
    }
    for (int n = 0; tex && n < 8; n++){
        uint32_t release = guest_rd32(guest_rd32(tex) + 8u);
        if (!release || !gcall_main(0, release, 0, 1, &tex)) break;
    }
    if (pl) MR32(pl + PLAT_TEX) = 0;
    roam_log("[plates] f=%ld slot %d (%s) freed", autotest_frame(), i, s->text[0] ? s->text : "none");
    if (s->ti) gcall_main(0, FN_FREE, 0, 1, &s->ti);
    memset(s, 0, sizeof *s);
}
static int want(const char *text, int *uploads){
    int i = find(text);
    if (i >= 0 && g_slot[i].ready && guest_rd32(guest_rd32(g_slot[i].ti) + PLAT_TEX)){ g_slot[i].wanted = g_frame; return i; }
    if (*uploads >= UPLOADS_PER_FRAME) return -1;
    if (i >= 0) drop(i);                      /* (its texture lost) */
    i = -1;
    for (int k = 0; k < PLATE_SLOTS; k++){
        Slot *s = &g_slot[k];
        if (g_frame < s->retry || (s->ti && g_frame - s->wanted < REUSE_FRAMES)) continue;
        if (i < 0 || (!s->ti && g_slot[i].ti) || (!!s->ti == !!g_slot[i].ti && s->wanted < g_slot[i].wanted)) i = k;
    }
    if (i < 0) return -1;
    (*uploads)++;
    if (g_slot[i].ti) drop(i);
    if (!make(i, text)){
        if (g_slot[i].ti){ drop(i); }
        g_slot[i].retry = g_frame + RETRY_FRAMES; return -1;
    }
    g_slot[i].wanted = g_frame; g_slot[i].retry = 0;
    roam_log("[plates] f=%ld slot %d: %s", autotest_frame(), i, text);
    return i;
}
/* each frame, from freeroam::frame (guest calls on its CPU) */
void plates_frame(void){
    g_frame++;
    const char *mine = roam_host_plate_mine();
    int uploads = 0, flow = (int)MR32(G_FLOW), net = network_race(), any = 0;
    for (int k = 0; k < FRIENDS && !any; k++) any = g_friend[k].car != 0;
    for (int i = 0; i < PLATE_SLOTS && !any; i++) any = g_slot[i].ti != 0;
    if (!mine[0] && !any){ g_mine_slot = -1; return; }
    g_mine_slot = mine[0] && !net && (flow == 6 || flow == 3) ? want(mine, &uploads) : -1;
    for (int k = 0; k < FRIENDS; k++)
        g_friend[k].slot = g_friend[k].car && !net && flow == 6 ? want(g_friend[k].text, &uploads) : -1;
    for (int i = 0; i < PLATE_SLOTS; i++)
        if (g_slot[i].ti && g_frame - g_slot[i].wanted > FREE_FRAMES) drop(i);
}
/* showoff.c's 0x620AE0: the car of render info ri drawn now; what was drawing before, back after (plates_end) */
uint32_t plates_vita_begin(uint32_t ri){
    uint32_t before = g_drawing, car = guest_ok(ri, 7) ? MR32(ri + RI_CAR) : 0;
    g_drawing = 0;
    if (!guest_ok(ri, 7)) return before;
    int slot = -1;
    if (MR32(G_FLOW) == 3u){ if (plates_fe_car_ours(MR32(ri + RI_RIDE))) slot = g_mine_slot; }
    else if (!car) return before;
    else if (car == guest_rd32(guest_rd32(SPLIT_PLAYERS_INDEX) + PL_CAR)) slot = g_mine_slot;
    else for (int k = 0; k < FRIENDS; k++) if (g_friend[k].car == car){ slot = g_friend[k].slot; break; }
    if (slot >= 0 && g_slot[slot].ready) g_drawing = g_slot[slot].ti;
    return before;
}
void plates_vita_end(uint32_t before){ g_drawing = before; }
/* src/ug2/native/sub_5c5930.cpp: a model (item) into the render lists; keep says what to put back after */
void plates_model(uint32_t item, uint32_t keep[2]){
    keep[0] = 0;
    if (!g_drawing || !guest_ok(item, 0x10u)) return;
    uint32_t solid = MR32(item + 0xcu);
    if (!guest_ok(solid, SOLID_TABLE + 3u)) return;
    uint32_t n = MR8(solid + SOLID_COUNT), table = MR32(solid + SOLID_TABLE);
    if (!n || !guest_ok(table, n * 8u - 1u)) return;
    for (uint32_t k = 0; k < n; k++){
        if (MR32(table + 8u * k) != PLATE_HASH) continue;
        keep[0] = table + 8u * k + 4u; keep[1] = MR32(keep[0]);
        MR32(keep[0]) = g_drawing;
        return;
    }
}
