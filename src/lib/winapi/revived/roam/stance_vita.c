/* stance_vita.c -- a car's stance on the Vita port (after nfsu2-web's runtime/stance.c, MIT, its drawing part): the
 * wheels' camber, front and rear, how far they stand out, and the tires' width, as the car is drawn; the car drives as
 * in the original game.  Yours are set per car, as in the browser: in the Car Shop's page (Customize, Body Shop, Stance
 * after Rims: src/ug2/menu_entry.cpp) for the car you drive (the career's, else Quick Race's), kept as the browser keeps
 * them, in the profile's MODPARTS.DAT beside it (so they go with the cloud saves both ways), and shown on that car out in the world while the .ini's Stance (Vita Settings, Mods) is on;
 * a car with none of its own is drawn as the game draws it.  A friend's come with their car's record in free roam
 * (roam_core.c RC_EXT_STANCE), and nfsu2.xyz's players' per car stances show on their cars here too.  While the Body
 * Shop or the page is open the front end's car is drawn with its stance (stance_fe_preview); elsewhere in the front end
 * (the main menu, the garage) a car of ours shown is drawn with its own (fe_car).
 * The same page's Hood row takes a car's hood off (kind-5 entries beside the stances; the drawing at the end): its engine
 * shows, here and on the other players' screens in free roam.
 *
 * The game (v1.2 NA), in the car's drawing 0x620AE0 (thiscall render info, 12 arguments, ret 0x30):
 *   - Front camber: the angle is int(7.0 [0x7A6754] * f * 65536) / 360, f = [0x7A6750] when that is not 0 (a tweak,
 *     0 in the game), else from the car's suspension parts.  Each front wheel's matrix of arguments 5 and 7 (4 x 0x40
 *     each) is turned by it about the car's forward axis.  Nothing tilts the rear wheels.
 *   - The render info: +0x400 each wheel's sideways place (2 floats, the left's below 0), +0x420 each wheel's tire
 *     width (m; the tire's model scaled to it).
 * Here the three constants are ours for the call, the rear wheels' matrices are turned the same way before it, and
 * the places and widths are ours: each put back after (showoff.c's 0x620AE0 calls stance_draw_begin/_end). */
#include "so_vita.h"
#include "stance.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

const char *roam_opt(const char *name);
int roam_host_ini_value(const char *key, char *out, int n);   /* roam_vita.cpp: the .ini's [FreeRoam] key, read now */

#define G_CAMBER_F     0x007a6750u   /* float: the camber's factor where not 0 (the game: 0, the parts decide) */
#define G_CAMBER_DEG   0x007a6754u   /* float: the camber at factor 1, degrees (7.0) */
#define G_CAMBER_K     0x007a6758u   /* float: 0.03, times [0x7A6750] (a shift of the front wheels with the tweak) */
#define CD_ARG_WHEELS  0x14u         /* the drawing's arguments 5 and 7 (esp at its entry: the return address) */
#define CD_ARG_WHEELS2 0x1cu
#define WHEEL_MX       0x40u
#define RI_CAR         0u            /* render info: its car */
#define RI_RIDE        4u            /* ... its ride (the game's camber from its suspension parts) */
#define RI_WHEEL_Y     0x400u        /* ... each wheel's sideways place, two floats (the car's left: below 0) */
#define RI_TIRE_W      0x420u        /* ... each wheel's tire width, m */

static int g_mine_on = 0; static long g_mine_read = -1000; static int g_mine_stale = 1;
static int g_fe_preview = 0;
static StanceV g_friend[STANCE_FRIENDS]; static uint32_t g_friend_car[STANCE_FRIENDS];
static int16_t g_friend_rh[STANCE_FRIENDS], g_friend_rhr[STANCE_FRIENDS];   /* friends' ride heights front and rear, mm
                                                                               * (RC_EXT_STANCE's 8th and 9th bytes, 2 mm units) */

/* the .ini's Stance changed (Vita Settings, the Car Shop's page): read again at the next car drawn */
void stance_reload(void){ g_mine_stale = 1; }
/* the front end's car drawn with the player's stance (on: the Body Shop or its Stance page is open) */
void stance_fe_preview(int on){
    if (on != g_fe_preview) fprintf(stderr, "[stance] f=%ld the front end's car: %s\n", autotest_frame(), on ? "its stance" : "the game's");
    g_fe_preview = on;
}

static int16_t clamp16(int v, int lo, int hi){ return (int16_t)(v < lo ? lo : v > hi ? hi : v); }
int stance_ok(const StanceV *v){
    return v->fc >= STANCE_CAMBER_MIN && v->fc <= STANCE_CAMBER_MAX && v->rc >= STANCE_CAMBER_MIN && v->rc <= STANCE_CAMBER_MAX
        && v->fo >= STANCE_OFFSET_MIN && v->fo <= STANCE_OFFSET_MAX && v->ro >= STANCE_OFFSET_MIN && v->ro <= STANCE_OFFSET_MAX
        && v->tw >= STANCE_TIRE_MIN && v->tw <= STANCE_TIRE_MAX;
}

/* ---- the player's cars (as the browser's stance.c, player 1 only) ------------------------------------------------ */
#define G_CAREER_CAR    0x00863480u   /* the career car's handle */
#define G_QR_CAR        0x0083aab8u   /* the car's handle in Quick Race, LAN, Online */
#define G_PROFILE_NAME  0x0083a9e0u   /* player 1's profile: +0 its name (32 bytes), +0x20 1: one is loaded */
#define G_FECARS        0x0083ad90u   /* player 1's front-end cars: +0x9BD8 the 91 records' table */
#define FC_TABLE        0x9bd8u
#define FC_TABLE_N      91u
#define R_HANDLE        0x08u         /* a car record: its handle */
#define R_TYPE          0x20u         /* ... its car type */
#define G_FE_RIDE       0x008392c0u   /* the front end's ride of the car */
#define RIDE_COILOVERS  0x363u        /* ride: the two suspension parts the game's camber comes from (0x59A420) */
#define RIDE_PLATES     0x364u
#define GAME_CAMBER     7.0f          /* [0x7A6754] */
#define R_PARTS         0x18u         /* ... its parts: +8 its car type, +0xC + 4 x slot each of the 170 slots' key */
#define N_SLOTS         0xaau
/* MODPARTS.DAT beside the profile (the browser's modpacks.c, the same file): 'N2MP', version 1, count, its write
 * counter, then count entries of 8 words, the last its kind: 3 the head {'MPHD', the name's hash, the counter, the
 * payload's cars' fingerprint (2 words), 0, 0, 3}, 4 a car's stance {handle, car type, front | rear camber << 16,
 * front | rear offset << 16, tires' width, the car's fingerprint (2 words), 4}, 0 a mod part (kept as it is) */
#define MP_FILE         "MODPARTS.DAT"
#define MP_MAGIC        0x504d324eu   /* "N2MP" */
#define HEAD_MAGIC      0x4448504du   /* "MPHD" */
#define K_HEAD          3u
#define MP_MAX          1024
int roam_host_profile_file(const char *profile, const char *file, char *out, int n);   /* roam_vita.cpp */

/* ok: its car checked (its parts as when it was saved, as the browser checks a car's stance at a profile's load) */
typedef struct { uint32_t handle, type; StanceV v; uint64_t fp; int ok; } Entry;
static struct { Entry e[STANCE_CARS]; int n; char name[33]; int loaded; } g_cars;   /* the profile's of name */
static struct { int open; uint32_t handle, type; StanceV v; float game_fc; int nohood, nowing, rh, rhr; } M;    /* the page's car, while open */
/* a car's look past its stance (the page's Hood row): kind-5 entries in the same MODPARTS.DAT {handle, car type, flags
 * (LOOK_NOHOOD: its hood off), 0, 0, the car's fingerprint (2 words), 5}; the browser's modpacks.c keeps a kind it does
 * not know as it is.  Only cars with a flag set have one. */
#define LOOK_KIND       5u
#define LOOK_NOHOOD     1u
#define LOOK_NOWING     2u            /* its wing (spoiler, ride slot 0xC) off (Jah 2026-12-02, as nfsu2.xyz's stance) */
#define LOOK_FLAGS      (LOOK_NOHOOD | LOOK_NOWING)
/* word 3: its front ride height, mm (int16 in the low half; below 0 lower), word 4 its rear's: the body moved (and
 * pitched, the two apart), the wheels where they were */
#define RIDE_H_MIN      (-100)
#define RIDE_H_MAX      60
typedef struct { uint32_t handle, type, flags; int16_t rh, rhr; uint64_t fp; int ok; } Look;
static struct { Look e[STANCE_CARS]; int n; } g_looks;

static uint32_t driven(void){ return MR32(G_GAMEMODE) == 1u ? MR32(G_CAREER_CAR) : MR32(G_QR_CAR); }
uint32_t garage_find(uint32_t db, uint32_t h);   /* src/ug2/garage.cpp: the table's, then garage slots 6-10 */
static uint32_t record(uint32_t h){
    uint32_t r = h ? garage_find(G_FECARS, h) : 0;
    return r && guest_ok(r, R_TYPE + 4u) ? r : 0;
}
/* record r is of car type `type` (a ride's +0: the car type's index).  The front end's records are of two classes
 * (SPEED2.EXE): vtable 0x79AADC (the 20 at FECars +0x544, 0x434 bytes each) keeps the car type's index at +0x18
 * (0x503A60 answers its hash from it); vtable 0x79B12C (the ones at +0x5954, 0x7F8 bytes each) keeps the car type's
 * name hash (CarTypeInfo +0xD0) at +0x20 (0x503B00 answers it, 0x503AE0 looks it up with 0x610130).  The old test
 * compared +0x20 with the index, which never held for either class: no front end car (the main menu's, the garage's)
 * was ever drawn with its stance or with its hood off. */
#define VT_REC_INDEX    0x0079aadcu
#define VT_REC_HASH     0x0079b12cu
#define G_CARTYPES      0x008a1cccu   /* CarTypeInfo[] (0x890 bytes each), +0xD0 the name's hash */
static int record_is_type(uint32_t r, uint32_t type){
    if (!r || !guest_ok(r, R_TYPE + 4u) || type >= 256u) return 0;
    uint32_t vt = MR32(r), types = MR32(G_CARTYPES);
    if (vt == VT_REC_INDEX) return MR32(r + 0x18u) == type;
    uint32_t ti = types ? types + type * 0x890u : 0, h = ti && guest_ok(ti, 0xd4u) ? MR32(ti + 0xd0u) : 0;
    if (vt == VT_REC_HASH) return h && MR32(r + R_TYPE) == h;
    return MR32(r + R_TYPE) == type || (h && MR32(r + R_TYPE) == h) || MR32(r + 0x18u) == type;   /* (another class) */
}
/* player 1's profile now: its name, whether or not +0x20 says one is loaded (with that flag's "none" test15's stances
 * were likely kept in memory only, never written); "Default" with no name at all */
static const char *profile(void){
    static char nm[33];
    int n = 0;
    for (; n < 32; n++){
        char ch = (char)MR8(G_PROFILE_NAME + (uint32_t)n);
        if (!ch) break;
        nm[n] = ch >= ' ' && ch <= '~' && ch != '[' && ch != ']' ? ch : '_';
    }
    nm[n] = 0;
    if (!n) snprintf(nm, sizeof nm, "Default");
    return nm;
}

/* the browser's car fingerprint (modpacks.c car_fp): its car type and its 170 parts' keys */
static uint64_t car_fp(uint32_t r){
    uint64_t h = 0xcbf29ce484222325ull;
    for (uint32_t o = 8u; o < 0xcu + 4u * N_SLOTS; o++){ h ^= MR8(r + R_PARTS + o); h *= 0x100000001b3ull; }
    return h;
}
/* the head's name: bStringHash of the name in capitals (modpacks.c name_hash) */
static uint32_t name_hash(const char *s){
    uint32_t h = 0xffffffffu;
    for (; *s; s++) h = h * 33u + (uint8_t)((*s >= 'a' && *s <= 'z') ? *s - 32 : *s);
    return h;
}
static int mp_path(const char *name, char *out, int n){ return name[0] && roam_host_profile_file(name, MP_FILE, out, n); }

/* a MODPARTS file: its entries but the head (w), its write counter and its head; 1 read, 0 none, -1 not one we read */
static uint32_t g_w[MP_MAX][8];
static int mp_read(const char *path, int *n, uint32_t *count, uint32_t head[8]){
    *n = 0; *count = 0; memset(head, 0, 8 * sizeof *head);
    FILE *in = fopen(path, "rb");
    if (!in) return 0;
    uint32_t hd[4] = { 0 };
    int ok = fread(hd, sizeof hd, 1, in) == 1 && hd[0] == MP_MAGIC && hd[1] == 1u && hd[2] <= MP_MAX + 1u, got = 0;
    for (uint32_t i = 0; ok && i < hd[2]; i++){
        uint32_t w[8];
        ok = fread(w, sizeof w, 1, in) == 1 && (w[7] || w[2] < N_SLOTS);
        if (ok && w[7] == K_HEAD && w[0] == HEAD_MAGIC && !got){ got = 1; memcpy(head, w, sizeof w); continue; }
        if (ok && *n == MP_MAX) ok = 0;
        if (ok) memcpy(g_w[(*n)++], w, sizeof w);
    }
    ok = ok && fgetc(in) == EOF;
    fclose(in);
    if (!ok){ *n = 0; return -1; }
    *count = hd[3] > head[2] ? hd[3] : head[2];
    return 1;
}
/* the profile's cars' stances from its MODPARTS.DAT (none without) */
static void load_profile(const char *name){
    g_cars.n = 0; g_cars.loaded = 1; g_looks.n = 0;
    snprintf(g_cars.name, sizeof g_cars.name, "%s", name);
    char path[512]; uint32_t count, head[8]; int n = 0;
    if (!mp_path(name, path, (int)sizeof path)){ fprintf(stderr, "[stance] profile %s: no save folder\n", name); return; }
    int r = mp_read(path, &n, &count, head);
    for (int i = 0; i < n && g_cars.n < STANCE_CARS; i++){
        const uint32_t *w = g_w[i];
        if (w[7] == LOOK_KIND && w[0] && ((w[2] & LOOK_FLAGS) || (int16_t)(w[3] & 0xffffu) || (int16_t)(w[4] & 0xffffu)) && g_looks.n < STANCE_CARS){
            Look *l = &g_looks.e[g_looks.n++];
            memset(l, 0, sizeof *l);
            l->handle = w[0]; l->type = w[1]; l->flags = w[2] & LOOK_FLAGS; l->fp = (uint64_t)w[5] | (uint64_t)w[6] << 32;
            l->rh = clamp16((int16_t)(w[3] & 0xffffu), RIDE_H_MIN, RIDE_H_MAX);
            l->rhr = clamp16((int16_t)(w[4] & 0xffffu), RIDE_H_MIN, RIDE_H_MAX);
            continue;
        }
        if (w[7] != STANCE_KIND || !w[0] || w[4] > 0xffffu) continue;
        Entry *e = &g_cars.e[g_cars.n];
        memset(e, 0, sizeof *e);
        e->handle = w[0]; e->type = w[1];
        e->v.fc = (int16_t)(w[2] & 0xffffu); e->v.rc = (int16_t)(w[2] >> 16);
        e->v.fo = (int16_t)(w[3] & 0xffffu); e->v.ro = (int16_t)(w[3] >> 16); e->v.tw = (uint16_t)w[4];
        e->fp = (uint64_t)w[5] | (uint64_t)w[6] << 32;
        if (stance_ok(&e->v)) g_cars.n++;
    }
    fprintf(stderr, "[stance] profile %s: %s %s, %d car%s with a stance of its own, %d with the hood off\n", name, path,
            r > 0 ? "read" : r < 0 ? "NOT one we read (left as it is)" : "not there", g_cars.n, g_cars.n == 1 ? "" : "s", g_looks.n);
}
/* the car record of entry e if it is that car: of its handle and car type.  Its parts' fingerprint is only logged
 * when it differs: Jah's test34 (2026-12-04) had stances "reset themselves", a car's parts saved as they were not
 * matching after a profile's load (or parts bought without a save after the page closed), so the browser's rule (a
 * changed car's stance waits) lost them; a car of the same handle and car type is taken as that car. */
static uint32_t checked_car(uint32_t handle, uint32_t type, uint64_t fp, int *ok){
    uint32_t r = record(handle);
    if (!r || MR32(r + R_TYPE) != type || !guest_ok(r, R_PARTS + 0xcu + 4u * N_SLOTS)) return 0;
    if (!*ok){
        *ok = 1;
        if (car_fp(r) != fp)
            fprintf(stderr, "[stance] car %08x: its parts are not as saved with its stance: kept anyway\n", handle);
    }
    return r;
}
static uint32_t entry_car(Entry *e){ return checked_car(e->handle, e->type, e->fp, &e->ok); }
static uint32_t look_car(Look *l){ return checked_car(l->handle, l->type, l->fp, &l->ok); }
/* the profile's MODPARTS.DAT again: its other entries as they were (mod parts, a later page's kinds), each stance of a
 * car of ours as it is now (its fingerprint now), those of cars not here as they were */
static void save_profile(const char *why){
    if (!g_cars.loaded) return;
    char path[512], part[530]; uint32_t count = 0, head[8]; int n = 0;
    if (!mp_path(g_cars.name, path, (int)sizeof path)){ fprintf(stderr, "[stance] profile %s: no save folder, not written\n", g_cars.name); return; }
    int r = mp_read(path, &n, &count, head);
    if (r < 0){ fprintf(stderr, "[stance] %s is not one we read: not written over\n", path); return; }
    static uint32_t out[MP_MAX + 1][8];
    int m = 0, ours = 0;
    for (int i = 0; i < n; i++){
        const uint32_t *w = g_w[i];
        if (w[7] == STANCE_KIND){
            int mine_now = 0;
            for (int k = 0; k < g_cars.n; k++) if (g_cars.e[k].handle == w[0]) mine_now = 1;
            if (mine_now || record(w[0])) continue;      /* ours now, or a car here with none (set back to the game's) */
        }
        if (w[7] == LOOK_KIND){                          /* (the same for the hood's) */
            int mine_now = 0;
            for (int k = 0; k < g_looks.n; k++) if (g_looks.e[k].handle == w[0]) mine_now = 1;
            if (mine_now || record(w[0])) continue;
        }
        memcpy(out[m++], w, sizeof out[0]);
    }
    for (int k = 0; k < g_cars.n && m < MP_MAX; k++){
        Entry *e = &g_cars.e[k];
        uint32_t c = entry_car(e);
        if (c) e->fp = car_fp(c);
        uint32_t *w = out[m++];
        w[0] = e->handle; w[1] = e->type;
        w[2] = (uint16_t)e->v.fc | (uint32_t)(uint16_t)e->v.rc << 16;
        w[3] = (uint16_t)e->v.fo | (uint32_t)(uint16_t)e->v.ro << 16;
        w[4] = e->v.tw; w[5] = (uint32_t)e->fp; w[6] = (uint32_t)(e->fp >> 32); w[7] = STANCE_KIND;
        ours++;
    }
    int looks = 0;
    for (int k = 0; k < g_looks.n && m < MP_MAX; k++){
        Look *l = &g_looks.e[k];
        uint32_t c = look_car(l);
        if (c) l->fp = car_fp(c);
        uint32_t *w = out[m++];
        w[0] = l->handle; w[1] = l->type; w[2] = l->flags; w[3] = (uint16_t)l->rh; w[4] = (uint16_t)l->rhr;
        w[5] = (uint32_t)l->fp; w[6] = (uint32_t)(l->fp >> 32); w[7] = LOOK_KIND;
        ours++; looks++;
    }
    if (!m && r == 0) return;                              /* (nothing to keep and no file: none made) */
    count++;
    if (head[0] != HEAD_MAGIC){ memset(head, 0, 8 * sizeof *head); head[0] = HEAD_MAGIC; head[7] = K_HEAD; }
    head[1] = name_hash(g_cars.name); head[2] = count;
    uint32_t hd[4] = { MP_MAGIC, 1u, (uint32_t)m + 1u, count };
    snprintf(part, sizeof part, "%s.part", path);
    FILE *f = fopen(part, "wb");
    int ok = f && fwrite(hd, sizeof hd, 1, f) == 1 && fwrite(head, 8 * sizeof *head, 1, f) == 1;
    for (int i = 0; ok && i < m; i++) ok = fwrite(out[i], sizeof out[0], 1, f) == 1;
    if (f) ok = fclose(f) == 0 && ok;
    /* (the Vita renames over no file: the old one goes first) */
    if (ok && rename(part, path) != 0){ remove(path); ok = rename(part, path) == 0; }
    if (!ok) remove(part);
    fprintf(stderr, "[stance] %s (%s): %d car%s' stance%s, %d hood%s off, %d other entr%s: %s\n", path, why, ours - looks,
            ours - looks == 1 ? "" : "s", ours - looks == 1 ? "" : "s", looks, looks == 1 ? "" : "s", m - ours,
            m - ours == 1 ? "y" : "ies", ok ? "written" : "the write FAILED");
}
/* the cars of the profile now */
static void cars_now(void){
    const char *p = profile();
    if (!g_cars.loaded || strcasecmp(g_cars.name, p)) load_profile(p);
}
static Entry *entry(uint32_t h){
    if (!h) return 0;
    cars_now();
    for (int i = 0; i < g_cars.n; i++) if (g_cars.e[i].handle == h) return &g_cars.e[i];
    return 0;
}
static Look *look(uint32_t h){
    if (!h) return 0;
    cars_now();
    for (int i = 0; i < g_looks.n; i++) if (g_looks.e[i].handle == h) return &g_looks.e[i];
    return 0;
}
/* car h has its hood off (the page's Hood row), as saved: that car as it was then */
static int look_nohood(uint32_t h){
    Look *l = look(h);
    return l && (l->flags & LOOK_NOHOOD) && look_car(l);
}
/* ... its wing off (the Wing row), its ride height (mm, 0 the game's) */
static int look_nowing(uint32_t h){
    Look *l = look(h);
    return l && (l->flags & LOOK_NOWING) && look_car(l);
}
static int look_rh(uint32_t h){
    Look *l = look(h);
    return l && look_car(l) ? l->rh : 0;
}
static int look_rhr(uint32_t h){
    Look *l = look(h);
    return l && look_car(l) ? l->rhr : 0;
}

/* the game has written a save file (menu_entry.cpp): the cars' fingerprints as they are now in MODPARTS.DAT, as the
 * browser writes it with each save of the profile */
void stance_saved(void){
    if (g_cars.loaded && (g_cars.n || g_looks.n)) save_profile("the game saved");
}

/* the .ini's Stance, read again now and then (Vita Settings may change it) */
static int mine_on(void){
    long f = autotest_frame();
    if (g_mine_stale || f - g_mine_read >= 90 || f < g_mine_read){
        g_mine_read = f; g_mine_stale = 0;
        char on[8] = "";
        roam_host_ini_value("Stance", on, (int)sizeof on);
        /* (no value: the .ini not there, or being written over by Vita Settings at that moment: as it was) */
        int now = on[0] ? on[0] == '1' : g_mine_on;
        if (now != g_mine_on) fprintf(stderr, "[stance] f=%ld your cars' stances: %s\n", f, now ? "on" : "off");
        g_mine_on = now;
    }
    return g_mine_on;
}
/* the player's own: the page's while it is open, else the driven car's (its car type as set: not a car traded since) */
static const StanceV *mine(void){
    long f = autotest_frame();
    int on = mine_on();
    if (M.open) return &M.v;
    if (!on) return 0;
    uint32_t h = driven();
    Entry *e = entry(h);
    const StanceV *v = e && entry_car(e) ? &e->v : 0;
    static uint32_t said_h = 1; static int said_v = -1;
    if (h != said_h || (v != 0) != said_v){
        said_h = h; said_v = v != 0;
        fprintf(stderr, "[stance] f=%ld the car driven %08x: %s\n", f, h, v ? "its stance" : e ? "its stance waits (not that car as saved)" :
                record(h) ? "none of its own" : "no record of it");
    }
    return v;
}

int career_fe_active(const char *name);   /* mp_vita.c */
/* a car lot is up (the career's, online's): the cars shown there are the dealer's, never ours, even of our car type
 * (Jah 2026-12-04: a lot's car of the same type showed his stance).  Looked up once a frame. */
static int car_lot_up(void){
    static long at = -1; static int up;
    long f = autotest_frame();
    if (f != at){ at = f; up = career_fe_active("UI_CareerCarLot.fng") || career_fe_active("UI_OLCarLot.fng"); }
    return up;
}
/* the front end's car of ride `ride` (the main menu's, the garage's, ...) when it is one of the player's with a stance of
 * its own: the career's or Quick Race's car of that car type (the driven one first).  So the main menu shows the car
 * as it drives, not only the Body Shop.  The car lots' and dealers' cars are of the game's records, never these, and in a car lot
 * no car is drawn with it (car_lot_up). */
static const StanceV *fe_car(uint32_t ride){
    if (!mine_on() || !guest_ok(ride, 4u) || car_lot_up()) return 0;
    uint32_t type = MR32(ride), d = driven();
    uint32_t hs[3] = { d, MR32(G_CAREER_CAR), MR32(G_QR_CAR) };
    const StanceV *v = 0; uint32_t got = 0;
    for (int i = 0; i < 3 && !v; i++){
        if (!hs[i] || (i && hs[i] == d)) continue;
        Entry *e = entry(hs[i]);
        uint32_t r = e ? entry_car(e) : 0;
        if (record_is_type(r, type)){ v = &e->v; got = hs[i]; }
    }
    static uint32_t said_type = 0xffffffffu, said_h = 1;
    if (type != said_type || got != said_h){
        said_type = type; said_h = got;
        fprintf(stderr, "[stance] f=%ld the front end's car (type %08x): %s %08x\n", autotest_frame(), type,
                v ? "the stance of car" : "the game's; no car of ours with a stance of that type", got);
    }
    return v;
}

/* options_menu.cpp (the Car Shop's Stance page): the car we drive is of the car type named `name` (CarTypeInfo +0, as
 * "COROLLA"): 1, else 0 (no car) */
int stance_driven_named(const char *name){
    uint32_t r = record(driven()), types = MR32(G_CARTYPES);
    if (!r || !types) return 0;
    for (uint32_t i = 0; i < 64u; i++){
        uint32_t ti = types + i * 0x890u;
        if (!guest_ok(ti, 0x10u)) break;
        if (!strncasecmp((const char *)(nfsu2_guest_base + ti), name, 16)) return record_is_type(r, i);
    }
    return 0;
}

/* plates_vita.c: the front end's car (its ride) is of the type of the car we drive (the garage, the shops show it) */
int plates_fe_car_ours(uint32_t ride){
    return guest_ok(ride, 4u) && !car_lot_up() && record_is_type(record(driven()), MR32(ride));
}

/* ---- the Car Shop's page (menu_entry.cpp, options_menu.cpp's Car rows) ------------------------------------------- */
static float game_camber(uint32_t ride){
    if (!guest_ok(ride, RIDE_PLATES + 1u)) return 0;
    return GAME_CAMBER * (0.5f * (MR8(ride + RIDE_COILOVERS) != 0) + 0.5f * (MR8(ride + RIDE_PLATES) != 0));
}
/* the page opens on the car driven: its stance, else the game's look (its front camber from its suspension) */
void stance_menu_open(void){
    M.handle = driven();
    uint32_t r = record(M.handle);
    M.type = r ? MR32(r + R_TYPE) : 0;
    M.game_fc = game_camber(G_FE_RIDE);
    Entry *e = entry(M.handle);
    int own = e && entry_car(e);
    if (own) M.v = e->v;
    else { memset(&M.v, 0, sizeof M.v); M.v.fc = (int16_t)lroundf(M.game_fc * 10); M.v.tw = 100; }
    M.nohood = look_nohood(M.handle);
    M.nowing = look_nowing(M.handle);
    M.rh = look_rh(M.handle);
    M.rhr = look_rhr(M.handle);
    M.open = 1;
    fprintf(stderr, "[stance] profile %s, the car %08x (type %08x): camber %d/%d, offset %d/%d mm, tires %u %% (%s), hood %s\n",
            g_cars.name, M.handle, M.type, M.v.fc, M.v.rc, M.v.fo, M.v.ro, M.v.tw, own ? "its own" : "the game's",
            M.nohood ? "off" : "on");
}
/* ... and closes: the car keeps the values, or none of its own when they are the game's look */
void stance_menu_close(void){
    if (!M.open) return;
    M.open = 0;
    if (!M.handle || !record(M.handle)){ fprintf(stderr, "[stance] the page's car has no record: not kept\n"); return; }
    StanceV stock = { (int16_t)lroundf(M.game_fc * 10), 0, 0, 0, 100 };
    int same = !memcmp(&M.v, &stock, sizeof stock);
    Entry *e = entry(M.handle);
    if (same){
        if (e){ int i = (int)(e - g_cars.e); memmove(e, e + 1, sizeof *e * (size_t)(g_cars.n - 1 - i)); g_cars.n--; }
    } else {
        if (!e && g_cars.n < STANCE_CARS) e = &g_cars.e[g_cars.n++];
        uint32_t r = record(M.handle);
        if (e){ e->handle = M.handle; e->type = M.type; e->v = M.v; e->fp = car_fp(r); e->ok = 1; }
    }
    Look *l = look(M.handle);
    if (!M.nohood && !M.nowing && !M.rh && !M.rhr){
        if (l){ int i = (int)(l - g_looks.e); memmove(l, l + 1, sizeof *l * (size_t)(g_looks.n - 1 - i)); g_looks.n--; }
    } else {
        if (!l && g_looks.n < STANCE_CARS) l = &g_looks.e[g_looks.n++];
        if (l){
            l->handle = M.handle; l->type = M.type; l->flags = (M.nohood ? LOOK_NOHOOD : 0u) | (M.nowing ? LOOK_NOWING : 0u);
            l->rh = (int16_t)M.rh; l->rhr = (int16_t)M.rhr; l->fp = car_fp(record(M.handle)); l->ok = 1;
        }
    }
    save_profile("the Stance page closed");
    fprintf(stderr, "[stance] the car %08x: %s, hood %s, wing %s, ride height %+d/%+d mm\n", M.handle,
            same ? "the game's stance" : "a stance of its own", M.nohood ? "off" : "on", M.nowing ? "off" : "on", M.rh, M.rhr);
}
/* a row's value as text (the .ini's units: degrees, mm, per cent), and a new one */
static int16_t *field(const char *key, int *tenths){
    *tenths = 0;
    if (!strcmp(key, "FrontCamber")){ *tenths = 1; return &M.v.fc; }
    if (!strcmp(key, "RearCamber")){ *tenths = 1; return &M.v.rc; }
    if (!strcmp(key, "FrontOffset")) return &M.v.fo;
    if (!strcmp(key, "RearOffset")) return &M.v.ro;
    if (!strcmp(key, "TireWidth")) return (int16_t *)&M.v.tw;
    return 0;
}
int stance_menu_get(const char *key, char *out, int n){
    if (!strcmp(key, "Hood") && n > 1){ snprintf(out, (size_t)n, "%d", M.nohood); return 1; }
    if (!strcmp(key, "Wing") && n > 1){ snprintf(out, (size_t)n, "%d", M.nowing); return 1; }
    if (!strcmp(key, "RideHeight") && n > 1){ snprintf(out, (size_t)n, "%d", M.rh); return 1; }
    if (!strcmp(key, "RideHeightRear") && n > 1){ snprintf(out, (size_t)n, "%d", M.rhr); return 1; }
    int t; int16_t *v = field(key, &t);
    if (!v || n <= 0) return 0;
    if (t) snprintf(out, (size_t)n, "%g", *v * 0.1);
    else snprintf(out, (size_t)n, "%d", key[0] == 'T' ? (int)*(uint16_t *)v : (int)*v);
    return 1;
}
void stance_menu_set(const char *key, const char *value){
    if (!strcmp(key, "Hood")){ if (value) M.nohood = value[0] == '1'; return; }
    if (!strcmp(key, "Wing")){ if (value) M.nowing = value[0] == '1'; return; }
    if (!strcmp(key, "RideHeight")){ if (value) M.rh = clamp16((int)strtol(value, 0, 10), RIDE_H_MIN, RIDE_H_MAX); return; }
    if (!strcmp(key, "RideHeightRear")){ if (value) M.rhr = clamp16((int)strtol(value, 0, 10), RIDE_H_MIN, RIDE_H_MAX); return; }
    int t; int16_t *v = field(key, &t);
    if (!v || !value) return;
    float x = strtof(value, 0);
    if (t) *v = clamp16((int)lroundf(x * 10.f), STANCE_CAMBER_MIN, STANCE_CAMBER_MAX);
    else if (key[0] == 'T') *(uint16_t *)v = (uint16_t)clamp16((int)lroundf(x), STANCE_TIRE_MIN, STANCE_TIRE_MAX);
    else *v = clamp16((int)lroundf(x), STANCE_OFFSET_MIN, STANCE_OFFSET_MAX);
}

/* ---- friends' (roam_game.c, RC_EXT_STANCE) ---------------------------------------------------------------------- */
static int rh_mine(void);
static int rhr_mine(void);
int stance_wire_mine(int16_t v[7]){
    const StanceV *s = mine();
    int rh = rh_mine(), rhr = rhr_mine();
    if (!s && !rh && !rhr) return 0;
    /* (a ride height with no stance of its own: sent with the game's look, its front camber from its suspension) */
    uint32_t car = guest_rd32(guest_rd32(SPLIT_PLAYERS_INDEX) + PL_CAR), ride = car && guest_ok(car, 0x14u) ? guest_rd32(car + 0x10u) : 0;
    StanceV stock = { (int16_t)lroundf(game_camber(ride) * 10), 0, 0, 0, 100 };
    if (!s) s = &stock;
    v[0] = s->fc; v[1] = s->rc; v[2] = s->fo; v[3] = s->ro; v[4] = (int16_t)s->tw; v[5] = (int16_t)rh; v[6] = (int16_t)rhr;
    return 1;
}
void stance_wire_car(int k, uint32_t car, int has, const int16_t v[7]){
    static StanceV said[STANCE_FRIENDS]; static uint8_t said_on[STANCE_FRIENDS];
    if (k < 0 || k >= STANCE_FRIENDS) return;
    g_friend_car[k] = car && has ? car : 0;
    if (!g_friend_car[k]) return;
    g_friend_rh[k] = clamp16(v[5], RIDE_H_MIN, RIDE_H_MAX); g_friend_rhr[k] = clamp16(v[6], RIDE_H_MIN, RIDE_H_MAX);
    StanceV *f = &g_friend[k];
    f->fc = clamp16(v[0], STANCE_CAMBER_MIN, STANCE_CAMBER_MAX); f->rc = clamp16(v[1], STANCE_CAMBER_MIN, STANCE_CAMBER_MAX);
    f->fo = clamp16(v[2], STANCE_OFFSET_MIN, STANCE_OFFSET_MAX); f->ro = clamp16(v[3], STANCE_OFFSET_MIN, STANCE_OFFSET_MAX);
    f->tw = (uint16_t)clamp16(v[4], STANCE_TIRE_MIN, STANCE_TIRE_MAX);
    if (said_on[k] && !memcmp(&said[k], f, sizeof *f)) return;
    said[k] = *f; said_on[k] = 1;
    fprintf(stderr, "[stance] f=%ld slot %d's car: camber %d/%d, offset %d/%d mm, tires %u %%\n", autotest_frame(), k,
            f->fc, f->rc, f->fo, f->ro, f->tw);
}
void stance_forget(void){ memset(g_friend_car, 0, sizeof g_friend_car); }

/* ---- the drawing ------------------------------------------------------------------------------------------------- */
static struct {
    int      on;
    uint32_t mx[8];                  /* the wheels' matrices turned: argument 5's and 7's, wheels 0 to 3 */
    float    keep_mx[8][12];
    uint32_t ri;
    float    keep_y[8], keep_w[4];
} D;

/* the stance the car of render info ri is drawn with, 0: the game's (out in the world; in the front end only the
 * Car Shop's car, while stance_fe_preview has it) */
static const StanceV *of_drawn(uint32_t ri){
    uint32_t car = guest_rd32(ri + RI_CAR);
    /* the front end: the Body Shop and its page, the car driven (or the page's values); elsewhere (the main menu, the
     * garage) the car shown when it is one of ours with a stance of its own */
    if (MR32(G_FLOW) != 6u) return g_fe_preview ? mine() : fe_car(guest_rd32(ri + RI_RIDE));
    if (!car) return 0;
    if (car == guest_rd32(guest_rd32(SPLIT_PLAYERS_INDEX) + PL_CAR)) return mine();
    for (int k = 0; k < STANCE_FRIENDS; k++) if (g_friend_car[k] == car) return &g_friend[k];
    return 0;
}

/* m (row-major 4x4, rows 0..2 its rotation) = m x Rx(a), as 0x5BACF0 turns the front wheels */
static void turn(uint32_t m, float a, float keep[12]){
    float r[12];
    for (int k = 0; k < 12; k++) keep[k] = r[k] = MRF32(m + 4u * (uint32_t)k);
    float cs = cosf(a), sn = sinf(a);
    for (int row = 0; row < 3; row++){
        float y = r[row * 4 + 1], z = r[row * 4 + 2];
        MRF32(m + 4u * (uint32_t)(row * 4 + 1)) = y * cs - z * sn;
        MRF32(m + 4u * (uint32_t)(row * 4 + 2)) = y * sn + z * cs;
    }
}

void stance_draw_begin(CPU *c){
    D.on = 0;
    uint32_t ri = c->ecx;
    if (!guest_ok(ri, RI_TIRE_W + 0x10u)) return;
    const StanceV *s = of_drawn(ri);
    if (!s) return;
    D.on = 1; D.ri = ri;
    for (int k = 0; k < 8; k++){
        float y = D.keep_y[k] = MRF32(ri + RI_WHEEL_Y + 4u * (uint32_t)k), o = (k < 4 ? s->fo : s->ro) * 0.001f;
        MRF32(ri + RI_WHEEL_Y + 4u * (uint32_t)k) = y + (y < 0 ? -o : o);
    }
    for (int k = 0; k < 4; k++){ D.keep_w[k] = MRF32(ri + RI_TIRE_W + 4u * (uint32_t)k); MRF32(ri + RI_TIRE_W + 4u * (uint32_t)k) = D.keep_w[k] * s->tw * 0.01f; }
    /* The cambers, as turns of the wheels' matrices before the call. The browser sets the front's through the camber
     * constants at 0x7A6750; those are in .rdata, which the Vita's translation folds into the code (--fold-rdata), so
     * writing them changes nothing and the game turns the front wheels by its own camber (its suspension parts': 0, 3.5
     * or 7 degrees) whatever the stance. So the front wheels are turned here by the difference, and the game's turn
     * after it (M x Rx(a), the same axis) makes it the stance's: wheel 0 by +, wheel 1 by - (as the game). The rear
     * wheels, which the game never tilts, by the stance's camber: wheel 2 by -, wheel 3 by +. */
    const float rad = 3.14159265f / 180.0f;
    float front = (s->fc * 0.1f - game_camber(guest_rd32(ri + RI_RIDE))) * rad, rear = s->rc * 0.1f * rad;
    uint32_t w[2] = { guest_rd32(c->esp + CD_ARG_WHEELS), guest_rd32(c->esp + CD_ARG_WHEELS2) };
    for (int set = 0; set < 2; set++){
        int ok = guest_ok_bytes(w[set], 4u * WHEEL_MX);
        for (int i = 0; i < 4; i++){
            float a = i < 2 ? front : rear;
            uint32_t m = ok && fabsf(a) > 1e-5f ? w[set] + WHEEL_MX * (uint32_t)i : 0;
            D.mx[set * 4 + i] = m;
            if (m) turn(m, i == 0 || i == 3 ? a : -a, D.keep_mx[set * 4 + i]);
        }
    }
}
void stance_draw_end(void){
    if (!D.on) return;
    D.on = 0;
    for (int k = 0; k < 8; k++) MRF32(D.ri + RI_WHEEL_Y + 4u * (uint32_t)k) = D.keep_y[k];
    for (int k = 0; k < 4; k++) MRF32(D.ri + RI_TIRE_W + 4u * (uint32_t)k) = D.keep_w[k];
    for (int k = 0; k < 8; k++){
        if (!D.mx[k]) continue;
        for (int j = 0; j < 12; j++) MRF32(D.mx[k] + 4u * (uint32_t)j) = D.keep_mx[k][j];
    }
}

/* ---- the hood off (the page's Hood row) --------------------------------------------------------------------------
 * The car's drawing 0x620AE0 draws each ride slot's models from the render info's table (+0x17A8: 63 slots x 2 rows
 * x 4 LODs), and a slot with none is skipped.  The hood is three slots, the part animations' part 0 (GLOBALB's table
 * 0x34608, by slot and row): 9 HOOD, 25 HOOD_UNDER and 52 DECAL_HOOD.  The engine (slot 13, <CAR>_KIT00_ENGINE_A ...)
 * is drawn only while the hood is open (0x6304C4: the hood's state from 0x433CD0 not closed), lit by how far it is
 * open (0x434610 at 0x620BEA, 0x6304DD): the cover shoot's and the show-off's open hood.
 * So a car with its hood off is drawn with those three slots' models out of the table for the call (put back after:
 * the ride and the save keep the hood part, the Body Shop's hoods are as before), and with its hood open as far as
 * it goes, part 0 answered by our natives of 0x433CD0 and 0x434610 (src/ug2/showoff_hooks.cpp) while hood_open_forced:
 * the engine shows, lit as the car.  Without a bank of part animations for the car type (a race, the front end) the
 * game's 0x434610 would read through none: ours answers without one.
 * Other players: roam_game.c leaves those three slots out of our car's record and sends the hood open (RC_OPEN_HOOD),
 * so every game on nfsu2.xyz (the PC plugin, the browser, the Vita) builds our car with no hood part and opens its
 * hood: no code of theirs needed.  Here a friend's car whose ride has no hood part (slot 9 empty) but an engine model
 * is drawn the same way, with or without its open bit. */
#define RI_MODELS      0x17a8u        /* render info: eModel* [63 slots][2 rows][4 LODs] */
#define RIDE_SLOT(s)   (0x590u + 4u * (s))
static const uint32_t k_hood_slots[3] = { 9u, 25u, 52u };
#define ENGINE_SLOT    13u
static struct { int on; uint32_t ri; int hid; uint32_t keep[3][8]; } H;
static int g_hood_forced;

/* the player's car with its hood off: the page's value while it is open, else the car driven's */
static int nohood_mine(void){ return M.open ? M.nohood : look_nohood(driven()); }
/* the front end's car of ride `ride` (the main menu, the garage): one of ours of that car type with its hood off */
static int nohood_fe(uint32_t ride){
    if (!guest_ok(ride, 4u) || car_lot_up()) return 0;
    uint32_t type = MR32(ride), hs[3] = { driven(), MR32(G_CAREER_CAR), MR32(G_QR_CAR) };
    for (int i = 0; i < 3; i++){
        Look *l = look(hs[i]);
        uint32_t r = l && (l->flags & LOOK_NOHOOD) ? look_car(l) : 0;
        if (record_is_type(r, type)) return 1;
    }
    return 0;
}
/* roam_game.c: our car's record and state for the others (its hood slots left out, its hood sent open) */
int nohood_wire_mine(void){ return nohood_mine(); }
/* roam_probe.cpp's texture list (0x631E20): ride is the player's car with its hood off, so its engine's texture is
 * on its list (the game names none: it never opens a hood out in a race) */
int nohood_ride_mine(uint32_t ride){
    if (!guest_ok(ride, 4u) || !nohood_mine()) return 0;
    uint32_t r = record(driven());
    return record_is_type(r, MR32(ride));
}
/* src/ug2/showoff_hooks.cpp's natives: the drawn car's hood is open, part 0 of 0x433CD0 and 0x434610 */
int hood_open_forced(void){ return g_hood_forced; }

/* the hood off for the car of render info ri as drawn now: 1 ours (the hood's models out for the call), 2 a car with
 * no hood part (a friend's: only the engine shown), 0 the game's */
static int hood_off_drawn(uint32_t ri){
    uint32_t car = guest_rd32(ri + RI_CAR), ride = guest_rd32(ri + RI_RIDE);
    if (MR32(G_FLOW) != 6u){
        /* the front end: the Car Shop's page (the Body Shop's part lists show the hood, to pick one), else a car of
         * ours shown (the main menu, the garage) */
        if (g_fe_preview) return M.open ? M.nohood : look_nohood(driven());   /* (as the wing's: the preview can
                                                                                 * outlast the page) */
        return nohood_fe(ride);
    }
    if (!car) return 0;
    if (car == guest_rd32(guest_rd32(SPLIT_PLAYERS_INDEX) + PL_CAR) && nohood_mine()) return 1;
    if (guest_ok(ride, RIDE_SLOT(ENGINE_SLOT) + 4u) && !MR32(ride + RIDE_SLOT(9u)) && MR32(ride + RIDE_SLOT(ENGINE_SLOT))
        && MR32(ri + RI_MODELS + 32u * ENGINE_SLOT))
        return 2;
    return 0;
}
/* ---- the wing off and the ride height (the page's Wing and Ride height rows; Jah 2026-12-02, as nfsu2.xyz's) -----
 * The wing is ride slot 0xC (SPOILER): its models out of the render info's table for the call, as the hood's (a wing
 * that is part of the body's own model stays).  Other players: roam_game.c leaves slot 0xC out of our car's record,
 * so every game builds it with none.
 * The ride height moves the body: the drawing's argument 3 (the car's place, x y z: 0x620EBE copies it into the
 * body's matrix) by h, and each wheel's matrix of arguments 5 and 7 (the wheel's place in the car, +0x30 forward, +0x38
 * its height) by -h, so the wheels stay on the ground.  Front and rear apart: the body pitched as well, its
 * orientation (argument 4, a 4x4 matrix whose rows are the car's forward, side and up: 0x4012B0 copies it into the
 * body's) turned about its side by t = (front - rear) / the wheelbase and raised by the height at its middle, and each
 * wheel down by its own end's height. */
#define CD_ARG_PLACE   0x0cu         /* the drawing's argument 3 (esp at its entry: the return address) */
#define CD_ARG_ORIENT  0x10u         /* ... its argument 4 */
#define WING_SLOT      0xcu
static struct { int on; uint32_t ri; int wing; uint32_t keep_wing[8]; uint32_t place; float keep_z; uint32_t wmx[8];
                float keep_wz[8]; uint32_t orient; float keep_or[12]; } L;
static Look *fe_look(uint32_t ride){
    if (!guest_ok(ride, 4u) || car_lot_up()) return 0;
    uint32_t type = MR32(ride), hs[3] = { driven(), MR32(G_CAREER_CAR), MR32(G_QR_CAR) };
    for (int i = 0; i < 3; i++){
        Look *l = look(hs[i]);
        uint32_t r = l ? look_car(l) : 0;
        if (r && record_is_type(r, type)) return l;
    }
    return 0;
}
/* the player's car's ride heights: the page's while it is open, else the car driven's */
static int rh_mine(void){ return M.open ? M.rh : look_rh(driven()); }
static int rhr_mine(void){ return M.open ? M.rhr : look_rhr(driven()); }
static int nowing_mine(void){ return M.open ? M.nowing : look_nowing(driven()); }
int nowing_wire_mine(void){ return nowing_mine(); }
/* the car of render info ri as drawn now: its wing off, its ride heights front and rear (mm) */
static void look_drawn(uint32_t ri, int *nowing, int *rh, int *rhr){
    uint32_t car = guest_rd32(ri + RI_CAR), ride = guest_rd32(ri + RI_RIDE);
    *nowing = 0; *rh = 0; *rhr = 0;
    if (MR32(G_FLOW) != 6u){
        if (g_fe_preview){ *nowing = M.open ? M.nowing : look_nowing(driven()); *rh = rh_mine(); *rhr = rhr_mine(); return; }
        Look *l = fe_look(ride);
        if (l){ *nowing = (l->flags & LOOK_NOWING) != 0; *rh = l->rh; *rhr = l->rhr; }
        return;
    }
    if (!car) return;
    if (car == guest_rd32(guest_rd32(SPLIT_PLAYERS_INDEX) + PL_CAR)){ *nowing = nowing_mine(); *rh = rh_mine(); *rhr = rhr_mine(); return; }
    for (int k = 0; k < STANCE_FRIENDS; k++) if (g_friend_car[k] == car){ *rh = g_friend_rh[k]; *rhr = g_friend_rhr[k]; return; }
}
static void look_draw_begin(CPU *c){
    L.on = 0; L.wing = 0; L.place = 0; L.orient = 0;
    uint32_t ri = c->ecx;
    if (!guest_ok(ri, RI_MODELS + 63u * 32u)) return;
    int nowing, rh, rhr;
    look_drawn(ri, &nowing, &rh, &rhr);
    if (!nowing && !rh && !rhr) return;
    L.on = 1; L.ri = ri;
    if (nowing){
        L.wing = 1;
        for (uint32_t k = 0; k < 8u; k++){ uint32_t a = ri + RI_MODELS + 32u * WING_SLOT + 4u * k; L.keep_wing[k] = MR32(a); MR32(a) = 0; }
    }
    if (rh || rhr){
        const float hf = (float)rh * 0.001f, hr = (float)rhr * 0.001f;
        uint32_t place = guest_rd32(c->esp + CD_ARG_PLACE), orient = guest_rd32(c->esp + CD_ARG_ORIENT);
        uint32_t w[2] = { guest_rd32(c->esp + CD_ARG_WHEELS), guest_rd32(c->esp + CD_ARG_WHEELS2) };
        /* the wheelbase: the front wheels' and the rear's places forward (the first set's) */
        float xf = 0.f, xr = 0.f; int nf = 0, nr = 0;
        if (guest_ok_bytes(w[0], 4u * WHEEL_MX))
            for (int i = 0; i < 4; i++){ float x = MRF32(w[0] + WHEEL_MX * (uint32_t)i + 0x30u); if (x > 0.f){ xf += x; nf++; } else { xr += x; nr++; } }
        int pitch = rh != rhr && nf && nr && xf / nf - xr / nr > 0.5f;
        float t = 0.f, mid = hf;
        if (pitch){ xf /= nf; xr /= nr; t = (hf - hr) / (xf - xr); mid = hf - xf * t; }
        if (guest_ok(place, 12u)){ L.place = place; L.keep_z = MRF32(place + 8u); MRF32(place + 8u) = L.keep_z + mid; }
        if (L.place && pitch && guest_ok_bytes(orient, 0x40u)){
            const float cs = cosf(t), sn = sinf(t);
            L.orient = orient;
            for (uint32_t q = 0; q < 12u; q++) L.keep_or[q] = MRF32(orient + 4u * q);
            for (uint32_t q = 0; q < 3u; q++){
                float f = L.keep_or[q], u = L.keep_or[8u + q];
                MRF32(orient + 4u * q) = cs * f + sn * u;
                MRF32(orient + 0x20u + 4u * q) = cs * u - sn * f;
            }
        }
        for (int set = 0; set < 2; set++){
            int ok = L.place && guest_ok_bytes(w[set], 4u * WHEEL_MX);
            for (int i = 0; i < 4; i++){
                uint32_t m = ok ? w[set] + WHEEL_MX * (uint32_t)i : 0;
                L.wmx[set * 4 + i] = m;
                if (!m) continue;
                float down = pitch ? mid + MRF32(m + 0x30u) * t : mid;
                L.keep_wz[set * 4 + i] = MRF32(m + 0x38u); MRF32(m + 0x38u) = L.keep_wz[set * 4 + i] - down;
            }
        }
    }
    /* once per car and change: several cars are drawn each frame (and each in more than one pass), so one "last said"
     * logged two to four lines a frame (test38: 27,000 lines in half an hour, each to both logs) */
    static struct { uint32_t ri; int w, h, hr; } said[16]; static unsigned said_next;
    unsigned si = 0;
    while (si < 16u && said[si].ri != ri) si++;
    if (si == 16u){ si = said_next++ % 16u; said[si].ri = ri; said[si].w = -1; }
    if (nowing != said[si].w || rh != said[si].h || rhr != said[si].hr){
        said[si].w = nowing; said[si].h = rh; said[si].hr = rhr;
        fprintf(stderr, "[stance] f=%ld render info %08x: wing %s, ride height %+d/%+d mm%s%s\n", autotest_frame(), ri,
                nowing ? "off" : "on", rh, rhr, (rh || rhr) && !L.place ? " (no place argument: not moved)" : "",
                rh != rhr && L.place && !L.orient ? " (not pitched)" : "");
    }
}
static void look_draw_end(void){
    if (!L.on) return;
    if (L.wing)
        for (uint32_t k = 0; k < 8u; k++) MR32(L.ri + RI_MODELS + 32u * WING_SLOT + 4u * k) = L.keep_wing[k];
    if (L.orient) for (uint32_t q = 0; q < 12u; q++) MRF32(L.orient + 4u * q) = L.keep_or[q];
    if (L.place){
        MRF32(L.place + 8u) = L.keep_z;
        for (int k = 0; k < 8; k++) if (L.wmx[k]) MRF32(L.wmx[k] + 0x38u) = L.keep_wz[k];
    }
    L.on = 0; L.wing = 0; L.place = 0; L.orient = 0;
}

void hood_draw_begin(CPU *c){
    look_draw_begin(c);
    H.on = 0; H.hid = 0;
    uint32_t ri = c->ecx;
    if (!guest_ok(ri, RI_MODELS + 63u * 32u)) return;
    int how = hood_off_drawn(ri);
    if (!how) return;
    H.on = 1; H.ri = ri;
    if (how == 1){
        H.hid = 1;
        for (int s = 0; s < 3; s++)
            for (uint32_t k = 0; k < 8u; k++){
                uint32_t a = ri + RI_MODELS + 32u * k_hood_slots[s] + 4u * k;
                H.keep[s][k] = MR32(a); MR32(a) = 0;
            }
    }
    g_hood_forced = 1;
    static struct { uint32_t ri; int how; } said[16]; static unsigned said_next;   /* once per car and change */
    unsigned si = 0;
    while (si < 16u && said[si].ri != ri) si++;
    if (si == 16u){ si = said_next++ % 16u; said[si].ri = ri; said[si].how = -1; }
    if (how != said[si].how){
        said[si].how = how;
        fprintf(stderr, "[hood] f=%ld render info %08x: %s, engine model %s\n", autotest_frame(), ri,
                how == 1 ? "our car, its hood off" : "no hood part (another player's)",
                MR32(ri + RI_MODELS + 32u * ENGINE_SLOT) ? "there" : "NONE");
    }
}
void hood_draw_end(void){
    look_draw_end();
    if (!H.on) return;
    if (H.hid)
        for (int s = 0; s < 3; s++)
            for (uint32_t k = 0; k < 8u; k++) MR32(H.ri + RI_MODELS + 32u * k_hood_slots[s] + 4u * k) = H.keep[s][k];
    H.on = 0; H.hid = 0; g_hood_forced = 0;
}
