/* phone.h -- the phone's pages of ours (phone_vita.c, in the game's Cingular SMS screen): what roam_game.c lists */
#ifndef NFSU2_VITA_PHONE_H
#define NFSU2_VITA_PHONE_H
#include <stdint.h>
enum { PHONE_FRIENDS = 0, PHONE_NEARBY = 1, PHONE_RACES = 2, PHONE_TRACKS = 3, PHONE_PAGES = 4 };
/* a row's status dot (in place of the game's envelope): green free roam / an open lobby, amber in a race lobby, grey in
 * the menus / a full lobby, a grey ring not here */
enum { PHONE_DOT_GREEN = 0, PHONE_DOT_AMBER = 1, PHONE_DOT_GREY = 2, PHONE_DOT_RING = 3, PHONE_DOT_NONE = 4 };
typedef struct {
    char     text[96];
    char     name[33];            /* the player's (Friends, Nearby): Square messages them */
    uint8_t  dot, open;           /* its status dot (PHONE_DOT_*), and read (1) or not (the game's) */
    uint32_t host, lobby, race;   /* X joins this lobby (host 0: nothing to join) */
} PhoneRow;
/* roam_game.c: page's rows now (at most max), 0 with free roam with others off */
int roam_game_phone_rows(int page, PhoneRow *rows, int max);
/* travel_vita.c: the Tracks page (the race tracks' maps): its rows, Cross on row k, whether the page is there */
int travel_rows(PhoneRow *rows, int max);
int travel_phone(int k, char *why, int n);
int travel_page_on(void);
#endif
