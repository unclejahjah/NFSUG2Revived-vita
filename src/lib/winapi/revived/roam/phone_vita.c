/* phone_vita.c -- the phone's pages of ours in the game's own Cingular SMS screen (UI_SMS_Mailbox.fng): Friends,
 * Nearby and Races after its Inbox, Game Tips, Special Events, Rachel and Unlocks (L/R or the D-pad's left and right),
 * each row the game's own (its envelope, tinted, and one line of text), as Jah picked from the mockups (2026-12-03,
 * previews/phone-menu/phone-A-cingular-*.png).  Cross on a row joins that player's race lobby, or that lobby, from
 * wherever you are (an invite's Join, roam_game.c mp_far_join), and the phone closes; Square (the game's Delete) on a
 * player opens the Vita keyboard for a message to them (the phone closes). Friends: the server's friends list, here or
 * not, then crew-mates here.  Only with free roam with others on.
 *
 * The game (v1.2 NA), src/ug2/phone_hooks.cpp's natives:
 *   0x4E1BF0  the screen's constructor (thiscall, 1 arg): its category scroller (+0xFC) gets one item per kind of
 *             [0x7F4438..0x7F444C) (1..5); items 0x1C bytes, vtable 0x795CB0, +0x18 the kind, the title by 0x4AEA60
 *             (thiscall item (text, 0, 0): copied).  The kind it opens on is [0x7F4434].  Ours: kinds 6, 7 and 8
 *             appended after it.
 *   0x4CC900  the message list (+0x50) rebuilt for the current category (+0x120's +0x18): an item per message of that
 *             kind (+0x18 the message: +0 its SMS entry (+3 its kind, +5 its sender: the envelope's tint, 0x4974A0),
 *             +4 read, +6 deleted, +7 has a kind).  Ours: after it, our rows as items of the same class, each with a
 *             message and entry of ours, and its end again (the list placed, the icons, Show for the rows' groups).
 *   0x4CCC10  its NotificationMessage (thiscall msg, 3 more, ret 0x10): 0x0C407210/0x406415E3 open the message,
 *             0xC519BFC0 deletes it, 0x911AB364 goes back.  Ours on our pages: the first two join, the third nothing. */
#include "mp/cpu.h"
#include "mp/guest.h"
#include "phone.h"
#include <stdio.h>
#include <string.h>

void roam_log(const char *fmt, ...);
int  roam_game_phone_on(void);
void roam_plat_lobby_input(int act, uint32_t host, uint32_t lobby, uint32_t race);
int  roam_host_message_to(const char *name);   /* roam_vita.cpp: the Vita keyboard for a message to name */
#define ROAM_LB_JOIN    4

#define FN_NEW          0x00575620u   /* cdecl (size): operator new */
#define FN_ITEM_TEXT    0x004aea60u   /* thiscall item (text, 0, 0): its text, copied */
#define FN_LIST_ADD     0x0051f2e0u   /* thiscall list (item) */
#define FN_LIST_ADDED   0x0052ea50u   /* thiscall list (item): as the rebuild does after each */
#define FN_LIST_PLACE   0x00543470u   /* thiscall list (1) */
#define FN_LIST_SHOW    0x00538500u   /* thiscall list (1) */
#define FN_ICONS        0x004b2040u   /* thiscall screen: the rows' envelopes */
#define FN_ARROWS       0x004b2190u   /* thiscall screen: the scroll arrows */
#define FN_FE_STATE     0x00537c00u   /* cdecl (package, object hash, state name, 1) */
#define VT_ITEM         0x00795cb0u
#define G_KIND_OPEN     0x007f4434u   /* the kind the screen opens on */
#define STR_SHOW        0x0078ffd0u   /* "Show" */
#define SCR_PKG         0x04u
#define SCR_LIST        0x50u
#define SCR_CUR_ROW     0x74u
#define SCR_CATS        0xfcu
#define SCR_CUR_CAT     0x120u
#define KIND0           6             /* our pages' kinds: 6 Friends, 7 Nearby, 8 Races */
#define ROWS            32
#define MSG_SZ          20u

static const char *const TITLE[PHONE_PAGES] = { "Friends", "Nearby", "Races" };
static const char *const EMPTY[PHONE_PAGES] = { "No friends yet: nose to nose in free roam, then Add friend", "Nobody else in free roam right now",
                                                "No race lobbies open right now" };
static uint32_t g_blk;                 /* ours in the game's memory: ROWS entries, ROWS messages, a text */
static PhoneRow g_rows[ROWS];
static int      g_n, g_page = -1;

static uint32_t call(uint32_t fn, uint32_t ecx, int n, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3){
    uint32_t a[4] = { a0, a1, a2, a3 };
    return gcall_main(0, fn, ecx, n, a);
}
static uint32_t block(void){
    if (g_blk) return g_blk;
    uint32_t sz = 2u * ROWS * MSG_SZ + 128u, b = call(FN_NEW, 0, 1, sz, 0, 0, 0);
    if (!b || !guest_ok(b, sz - 1u)) return 0;
    memset(nfsu2_guest_base + b, 0, sz);
    return g_blk = b;
}
#define ENTRY(i) (g_blk + (uint32_t)(i) * MSG_SZ)
#define MSG(i)   (g_blk + (uint32_t)(ROWS + (i)) * MSG_SZ)
#define TEXT     (g_blk + 2u * ROWS * MSG_SZ)

/* an item of the screen's class: data (+0x18) and its text */
static uint32_t item(uint32_t data, const char *text){
    if (!block()) return 0;
    uint32_t it = call(FN_NEW, 0, 1, 0x1cu, 0, 0, 0);
    if (!it || !guest_ok(it, 0x1bu)) return 0;
    MR32(it) = VT_ITEM; MR32(it + 0xcu) = it + 0xcu; MR32(it + 0x10u) = it + 0xcu; MR8(it + 0x14u) = 1; MR32(it + 0x18u) = data;
    guest_write_str(TEXT, text, 127u);
    call(FN_ITEM_TEXT, it, 3, TEXT, 0, 0, 0);
    return it;
}
static int page_of(uint32_t scr){
    uint32_t cur = guest_rd32(scr + SCR_CUR_CAT);
    uint32_t k = cur && guest_ok(cur, 0x1bu) ? MR32(cur + 0x18u) : 0;
    return k >= KIND0 && k < KIND0 + PHONE_PAGES ? (int)(k - KIND0) : -1;
}

/* 0x4E1BF0, before: never open on a kind of ours (the screen finds its first category by [0x7F4434] before ours are
 * there) */
void phone_screen_before(void){
    if (MR32(G_KIND_OPEN) >= KIND0) MR32(G_KIND_OPEN) = 1;
}
/* ...after: our pages after the game's */
void phone_screen_made(uint32_t scr){
    if (!roam_game_phone_on() || !guest_ok(scr, 0x1b7u)) return;
    for (int p = 0; p < PHONE_PAGES; p++){
        uint32_t it = item((uint32_t)(KIND0 + p), TITLE[p]);
        if (it) call(FN_LIST_ADD, scr + SCR_CATS, 1, it, 0, 0, 0);
    }
    roam_log("[phone] the Cingular screen: Friends, Nearby and Races added");
}
/* 0x4CC900, after: our page's rows */
void phone_rebuilt(uint32_t scr){
    int p = page_of(scr);
    if (p < 0 || !block()) return;
    g_page = p;
    g_n = roam_game_phone_rows(p, g_rows, ROWS);
    int shown = g_n ? g_n : 1;
    for (int i = 0; i < shown; i++){
        const PhoneRow *r = g_n ? &g_rows[i] : 0;
        uint32_t e = ENTRY(i), m = MSG(i);
        memset(nfsu2_guest_base + e, 0, MSG_SZ); memset(nfsu2_guest_base + m, 0, MSG_SZ);
        MR8(e + 3u) = (uint8_t)(KIND0 + p); MR8(e + 5u) = r ? r->tint : PHONE_TINT_BLUE;
        MR32(m) = e; MR8(m + 4u) = r ? r->open : 1; MR8(m + 7u) = 1;
        uint32_t it = item(m, r ? r->text : EMPTY[p]);
        if (!it) break;
        call(FN_LIST_ADD, scr + SCR_LIST, 1, it, 0, 0, 0);
        call(FN_LIST_ADDED, scr + SCR_LIST, 1, it, 0, 0, 0);
    }
    call(FN_LIST_PLACE, scr + SCR_LIST, 1, 1, 0, 0, 0);
    call(FN_LIST_SHOW, scr + SCR_LIST, 1, 1, 0, 0, 0);
    call(FN_ICONS, scr, 0, 0, 0, 0, 0);
    uint32_t pkg = MR32(scr + SCR_PKG);
    call(FN_FE_STATE, 0, 4, pkg, 0x31cf7ec2u, STR_SHOW, 1);
    call(FN_FE_STATE, 0, 4, pkg, 0x7d8c9ee7u, STR_SHOW, 1);
    call(FN_ARROWS, scr, 0, 0, 0, 0, 0);
    roam_log("[phone] %s: %d row(s)", TITLE[p], g_n);
}
/* 0x4CCC10, before: 1 the message is ours (the game's handler not run), 0 the game's; *back: run the game's with Back
 * (the phone closes) */
int phone_message(uint32_t scr, uint32_t msg, int *back){
    *back = 0;
    int p = page_of(scr);
    if (p < 0) return 0;
    int square = msg == 0xc519bfc0u;                                     /* (the game's Delete) */
    if (!square && msg != 0x0c407210u && msg != 0x406415e3u) return 0;
    uint32_t it = guest_rd32(scr + SCR_CUR_ROW), m = it ? guest_rd32(it + 0x18u) : 0;
    if (!g_blk || m < MSG(0) || m >= MSG(ROWS) || p != g_page) return 1;
    int i = (int)((m - MSG(0)) / MSG_SZ);
    if (square){
        /* Square: a typed message to that player (the Vita keyboard; friends only on the server's side) */
        if (i < g_n && g_rows[i].name[0] && roam_host_message_to(g_rows[i].name)){
            roam_log("[phone] %s row %d: a message to %s", TITLE[p], i, g_rows[i].name);
            *back = 1;
        }
        return 1;
    }
    if (i >= g_n || !g_rows[i].host){ roam_log("[phone] %s row %d: nothing to join", TITLE[p], i); return 1; }
    roam_log("[phone] %s row %d: joining lobby %08x of %08x", TITLE[p], i, g_rows[i].lobby, g_rows[i].host);
    roam_plat_lobby_input(ROAM_LB_JOIN, g_rows[i].host, g_rows[i].lobby, g_rows[i].race);
    *back = 1;
    return 1;
}
