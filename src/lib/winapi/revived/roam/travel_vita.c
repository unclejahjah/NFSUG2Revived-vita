/* travel_vita.c -- Tracks: career free roam on the race tracks' own maps (the phone's Tracks page), as nfsu2.xyz has
 * it (nfsu2-web runtime/travel.c, MIT; its page menu's Tracks, F9).
 *
 * The career's drag strips, drift arenas, Street X tracks and Speedways are maps of their own beside the city's
 * (GLOBALB's track table: region L4RB the drags 42xx, L4RC the drifts 43xx, L4RF Street X 46xx, L4RG the URL's 47xx),
 * each with a track numbered xx00 and its free-roam data (TRACKS/ROUTESL4Rx/PathsFreeRoam.bin), as the city's 4000
 * has; the game only ever races on them.  A trip is free roam loaded again: the race status's event 10 (SwitchTrack)
 * runs the flow step (0x581820), which calls free roam's setup (0x540780: native sub_540780 calls travel_presetup
 * before it and travel_setup after it, which writes the trip's track over its 4000), and the step's second region
 * compare then finds another region and loads it whole: a Loading screen.  Back to the city the same way, at the
 * place the car left.  Between two spots of one map (the Airport Circuit and Bayview Speedway share one) the step
 * would take its short way, which leaves the car where it is, so the region compares say "another region" for that
 * trip (native sub_43dc30 asks travel_full).
 *
 * On a track's map: the career's kept spot is the city's place the car left (every frame, and the pause menu's Save
 * asks travel_city: a save made there loads in the city, as in the stock game); the World Map stays shut (native
 * sub_500b60 for the call at 0x602EEA says "no map"); no tuners come for outruns (native sub_41ace0); free roam with
 * others meets the players at the same spot only (roam_game.c room_at through rh_travel_room).
 *
 * A trip goes only while the car drives alone in career free roam: a car of its own (not the prologue), no outrun,
 * race lobby or race's trip, no timed career task (Career +0xC08), not on an event's or a shop's marker.  The phone's
 * Cross asks for it (travel_phone) and the trip starts once the phone is closed and the world runs again.
 * Not here (nfsu2-web's, which need its page): trips to a friend.  Logs: "[travel]". */
#include "mp/cpu.h"
#include "mp/guest.h"
#include "mp/game.h"
#include "phone.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

void roam_log(const char *fmt, ...);
long autotest_frame(void);
const char *autotest_top_fng(void);
int mprace_car_ok(void);          /* mp/mprace.c: the career has a car of its own */
int roam_game_alone(void);        /* roam_game.c: no outrun, race lobby or race's trip of ours under way */
void roam_game_jumped(void);      /* roam_game.c: friends' cars are ghosts until they are clear of ours */

#define G_PLAYER1       0x008900acu   /* the players' list: [0] player 1 (Player*: +4 its car) */
#define PL_MARKER       0x9acu        /* Player: the event's or shop's marker Engage would enter, 0 none */
#define C_TIMED         0xc08u        /* Career: the other event being run (a cover shoot, a delivery: a clock), 0 none */
#define CAR_PLACE       0x60u
#define CAR_HEADING     0x40cu
#define CITY            4000u         /* free roam's track: the city */
#define GOING_FRAMES    600           /* frames in the world with no load for a trip: it never started, given up */
#define ASK_FRAMES      300           /* frames an ask waits for the world to run again (the phone closing) */

/* where a trip goes: the track's map (its xx00), the room's key (a layout's number, roam_game.c), the start line
 * (nfsu2-web's: the layout's Paths start, or a little up its route where the start is under a roof or a net) */
static const struct { uint16_t track, key; const char *name, *row; float x, y, z; uint16_t heading; } SPOTS[] = {
    { 4700, 4711, "the Airport Circuit", "Airport Circuit (URL)",         2454.3f,   -272.7f, -10.0f, 0xbf04 },
    { 4700, 4701, "Bayview Speedway",    "Bayview Speedway (URL)",       -1987.4f,  -2040.1f,  35.6f, 0x6b33 },
    { 4300, 4311, "the Stadium",         "Stadium (drift)",              -1174.5f,   -617.1f,   7.6f, 0x81a7 },
    { 4300, 4301, "the Parkade",         "Parkade (drift)",                877.6f,   -425.4f,  23.1f, 0x57c0 },
    { 4200, 4201, "Bayview Bridge",      "Bayview Bridge (drag)",          994.6f,     36.4f,   3.2f, 0x6630 },
    { 4200, 4211, "Central Station",     "Central Station (drag)",        1440.5f,  -1388.1f,   1.5f, 0x9010 },
    { 4200, 4221, "South Runway",        "South Runway (drag)",           2454.6f,  -1498.5f, -10.0f, 0x4000 },
    { 4600, 4601, "Industrial Park",     "Industrial Park (Street X)",    -356.3f,   -244.4f,   1.1f, 0xfeb3 },
    { 4600, 4605, "the Parkade",         "Parkade (Street X)",           -1556.1f,  -2006.7f,  33.2f, 0xa1f4 },
};
#define NSPOTS ((int)(sizeof SPOTS / sizeof SPOTS[0]))

/* why a trip cannot go now: the chat log's words */
enum { WHY_OK, WHY_NOT_HERE, WHY_NO_CAR, WHY_BUSY, WHY_TIMED, WHY_MARKER, WHY_GOING, WHY_THERE };
static const char *const WHY[] = { "", "Tracks: only while driving in career free roam",
                                   "Tracks: not before you have a car of your own",
                                   "Tracks: not during an outrun or a race lobby", "Tracks: not during a timed job",
                                   "Tracks: not on an event or shop marker", "Tracks: a trip is on its way",
                                   "Tracks: you're there already" };

static struct {
    int spot;                     /* the spot the car is at: 0 the city, k SPOTS[k - 1] */
    int going;                    /* a trip on its way: its spot + 1 (1 the city), 0 none */
    int loaded;                   /* ...free roam's setup ran for it (travel_setup): the world after it is the trip's */
    int full;                     /* ...to the map loaded now: the flow step loads it in full (travel_full) */
    long going_at;                /* ...its last frame out of the world: GOING_FRAMES in the world, given up */
    float city[3]; uint16_t city_h; int city_ok;   /* the city's place the car left */
    int ask; long ask_at;         /* the phone's ask: spot + 1, 0 none; when */
} T;

static uint32_t player_car(void){ uint32_t p = guest_rd32(G_PLAYER1); return p ? guest_rd32(p + 4u) : 0; }
static int track_map(uint32_t track){ for (int i = 0; i < NSPOTS; i++) if (SPOTS[i].track == track) return 1; return 0; }
/* a career's free roam on a track's map now (its world, or its menus over it) */
static int on_track(void){
    return nfsu2_guest_base && MR32(G_GAMEMODE) == 1u && MR32(G_FLOW) != 3u && track_map(MR32(G_RACEPARAMS));
}
static int spot_on(uint32_t track, uint32_t car){
    int best = 0; float bd = 1e30f;
    for (int i = 0; i < NSPOTS; i++){
        if (SPOTS[i].track != track) continue;
        float dx = MRF32(car + CAR_PLACE) - SPOTS[i].x, dy = MRF32(car + CAR_PLACE + 4u) - SPOTS[i].y, d = dx * dx + dy * dy;
        if (d < bd){ bd = d; best = i + 1; }
    }
    return best;
}
static const char *spot_name(int k){ return k ? SPOTS[k - 1].name : "the city"; }

/* roam_game.c (rh_travel_room): the room's key of the spot the car is at, 0 the city */
uint32_t travel_room(void){ return T.spot >= 1 && T.spot <= NSPOTS ? SPOTS[T.spot - 1].key : 0u; }

/* why a trip cannot go now, WHY_OK it can; menu: a menu over the world is fine (the phone's ask) */
static int why_not(int menu){
    if (T.going) return WHY_GOING;
    uint32_t race = guest_rd32(G_RACE), pl = guest_rd32(G_PLAYER1), car = player_car(), track = MR32(G_RACEPARAMS);
    if (MR32(G_FLOW) != 6u || MR32(G_GAMEMODE) != 1u || MR32(G_RACETYPE) || MR32(G_CAREER_RACE) || !pl || !car ||
        !race || (track != CITY && !track_map(track))) return WHY_NOT_HERE;
    if (!menu){
        const char *top = autotest_top_fng();
        if (!top || strcasecmp(top, "HUD_SingleRace.fng") || MR32(race) != 4u) return WHY_NOT_HERE;
    }
    if (MR32(race + 0x24u) != 1u || !roam_game_alone()) return WHY_BUSY;      /* (two racers: an outrun) */
    if (!mprace_car_ok()) return WHY_NO_CAR;
    if (MR32(G_CAREER + C_TIMED)) return WHY_TIMED;
    if (guest_ok(pl + PL_MARKER, 3u) && MR32(pl + PL_MARKER)) return WHY_MARKER;
    return WHY_OK;
}

/* the trip to spot k (0 the city): free roam loaded again, its start there (written by travel_presetup, just before
 * free roam's setup reads it: a trip that never starts changes nothing) */
static void go(int k, long f){
    uint32_t car = player_car(), track = MR32(G_RACEPARAMS);
    if (track == CITY){                               /* leaving the city: where to come back */
        for (uint32_t i = 0; i < 3u; i++) T.city[i] = MRF32(car + CAR_PLACE + 4u * i);
        T.city_h = MR16(car + CAR_HEADING); T.city_ok = 1;
    }
    if (!T.city_ok){ roam_log("[travel] f=%ld a trip to %s: no city place kept", f, spot_name(k)); return; }
    T.going = k + 1; T.going_at = f; T.loaded = 0;
    T.full = k && SPOTS[k - 1].track == track;        /* (the map loaded now: loaded in full) */
    uint32_t a[2] = { 10u, 0u };
    gcall_main(0, FN_POSTEVENT, MR32(G_RACESTATUS), 2, a);
    roam_log("[travel] f=%ld to %s (track %u)%s: free roam loads there", f, spot_name(k), k ? SPOTS[k - 1].track : CITY,
             T.full ? ", the map loaded again" : "");
}

/* the phone's Cross on Tracks row k (0 the city): 1 the trip is asked (it starts once the phone is shut), 0 not now
 * (why: the chat log's words) */
int travel_phone(int k, char *why, int n){
    if (k < 0 || k > NSPOTS) return 0;
    int w = k == T.spot && !T.going ? WHY_THERE : why_not(1);
    if (w){ snprintf(why, (size_t)n, "%s", WHY[w]); return 0; }
    T.ask = k + 1; T.ask_at = autotest_frame();
    roam_log("[travel] f=%ld the phone: a trip to %s asked", T.ask_at, spot_name(k));
    return 1;
}
/* the phone's Tracks rows: the city, then the spots; the one the car is at green */
int travel_rows(PhoneRow *rows, int max){
    int n = 0;
    for (int k = 0; k <= NSPOTS && n < max; k++, n++){
        PhoneRow *r = &rows[n];
        memset(r, 0, sizeof *r);
        snprintf(r->text, sizeof r->text, "%s%s", k ? SPOTS[k - 1].row : "Bayview (the city)", k == T.spot ? "  -  you're here" : "");
        r->dot = k == T.spot ? PHONE_DOT_GREEN : PHONE_DOT_GREY;
        r->open = 1;
    }
    return n;
}
/* the phone's Tracks page: in a career (its free roam) */
int travel_page_on(void){ return nfsu2_guest_base && MR32(G_GAMEMODE) == 1u && !MR32(G_RACETYPE) && !MR32(G_CAREER_RACE); }

/* the career's kept spot: the city's place */
static void keep_city(void){
    for (uint32_t i = 0; i < 3u; i++) MRF32(G_CAREER + C_SPOT + 4u * i) = T.city[i];
    MR16(G_CAREER + C_SPOT_HEADING) = T.city_h;
}
/* ug2/careerxyz.cpp (the pause menu's Save): on a race track's map, the city's place the car left, 1; else 0 */
int travel_city(float p[3], uint16_t *h){
    if (!T.city_ok || !on_track()) return 0;
    memcpy(p, T.city, sizeof T.city); *h = T.city_h;
    return 1;
}
/* native sub_540780 (free roam's setup), before the game's, which reads the place: a trip's start, or for free roam
 * loaded again by the game's own way while on a track's map the city's */
void travel_presetup(void){
    long f = autotest_frame();
    if (T.going){
        int k = T.going - 1;
        float p[3]; uint16_t h;
        if (k){ p[0] = SPOTS[k - 1].x; p[1] = SPOTS[k - 1].y; p[2] = SPOTS[k - 1].z; h = SPOTS[k - 1].heading; }
        else { memcpy(p, T.city, sizeof p); p[2] += 0.5f; h = T.city_h; }
        for (uint32_t i = 0; i < 3u; i++) MRF32(G_START_POS + 4u * i) = p[i];
        MR16(G_START_HEAD) = h; MR8(G_START_KEEP) = 1;
        roam_log("[travel] f=%ld the start at %.1f %.1f %.1f heading 0x%04x", f, (double)p[0], (double)p[1], (double)p[2], h);
        return;
    }
    if (!T.city_ok || !on_track()) return;
    keep_city();
    MR8(G_START_KEEP) = 1;
    roam_log("[travel] f=%ld free roam loads again from a track's map by the game's own way: the city's place", f);
}
/* ...after the game's (it wrote track 4000): the trip's track */
void travel_setup(void){
    if (!T.going) return;
    T.loaded = 1;
    if (T.going >= 2) MR32(G_RACEPARAMS) = SPOTS[T.going - 2].track;
}
/* native sub_43dc30 (the flow step's region compares): a trip to the map loaded now loads it in full; last: the
 * step's second compare, after which it is spent */
int travel_full(int last){
    if (!T.going || !T.full) return 0;
    if (last) T.full = 0;
    return 1;
}

/* native sub_500b60 for the World Map's key (the call at 0x602EEA): on a track's map, no map (it is the city's) */
int travel_no_map(void){ return on_track(); }
/* native sub_41ace0 (an outrun due?): on a track's map never: the tuners stay in the city */
int travel_no_outruns(void){ return on_track(); }

/* roam_vita.cpp, every frame (the game's thread) */
void travel_frame(void){
    if (!nfsu2_guest_base) return;
    long f = autotest_frame();
    uint32_t flow = MR32(G_FLOW), track = MR32(G_RACEPARAMS), car = player_car();
    int career = MR32(G_GAMEMODE) == 1u, world = flow == 6u && career && !MR32(G_RACETYPE) && car;
    /* the front end (the pause menu's Quit, a load): the career leaves free roam for good, with the city's place */
    if (flow == 3u && (T.spot || T.going || T.city_ok)){
        if (T.city_ok && (T.spot || T.going || track_map(track))){
            keep_city();
            roam_log("[travel] f=%ld the menus: the career keeps the city's place %.1f %.1f %.1f", f,
                     (double)T.city[0], (double)T.city[1], (double)T.city[2]);
        }
        T.spot = T.going = T.loaded = T.full = 0; T.city_ok = 0; T.ask = 0;
    }
    if (T.going && !world) T.going_at = f;            /* (loading: the wait counts in the world only) */
    if (world && T.going && T.loaded){
        uint32_t want = T.going == 1 ? CITY : SPOTS[T.going - 2].track;
        if (track == want){
            T.spot = T.going - 1; T.going = 0;
            roam_game_jumped();
            roam_log("[travel] f=%ld at %s (track %u), the car at %.1f %.1f %.1f", f, spot_name(T.spot), track,
                     (double)MRF32(car + CAR_PLACE), (double)MRF32(car + CAR_PLACE + 4u), (double)MRF32(car + CAR_PLACE + 8u));
        }
    }
    if (T.going && world && f - T.going_at > GOING_FRAMES){
        roam_log("[travel] f=%ld the trip to %s never started: given up", f, spot_name(T.going - 1));
        T.going = T.loaded = T.full = 0;
    }
    if (world && !T.going){
        int k = track_map(track) ? spot_on(track, car) : 0;
        if (T.spot != k && !(k && T.spot && SPOTS[T.spot - 1].track == track)){
            roam_log("[travel] f=%ld %s", f, k ? "on a track's map: at its spot nearest the car" : "back in the city (the game's own way)");
            T.spot = k;
        }
    }
    if (world && on_track() && T.city_ok && !T.going) keep_city();   /* (a trip's start goes in the same fields) */
    /* the phone's ask: once the phone is shut and the world runs */
    if (T.ask){
        int k = T.ask - 1, w = why_not(0);
        if (!w){ T.ask = 0; if (k != T.spot) go(k, f); }
        else if (w != WHY_NOT_HERE || f - T.ask_at > ASK_FRAMES){
            roam_log("[travel] f=%ld the trip to %s: not now (%s)", f, spot_name(k), WHY[w]);
            T.ask = 0;
        }
    }
}
