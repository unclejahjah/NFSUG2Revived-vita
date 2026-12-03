/* phone.h -- the phone's pages of ours (phone_vita.c, in the game's Cingular SMS screen): what roam_game.c lists */
#ifndef NFSU2_VITA_PHONE_H
#define NFSU2_VITA_PHONE_H
#include <stdint.h>
enum { PHONE_FRIENDS = 0, PHONE_NEARBY = 1, PHONE_RACES = 2, PHONE_PAGES = 3 };
enum { PHONE_TINT_GREEN = 0, PHONE_TINT_AMBER = 6, PHONE_TINT_MINT = 3, PHONE_TINT_BLUE = 2 };   /* the envelope's colours (0x4974A0) */
typedef struct {
    char     text[96];
    char     name[33];            /* the player's (Friends, Nearby): Square messages them */
    uint8_t  tint, open;          /* the envelope's colour, and open (1) or closed */
    uint32_t host, lobby, race;   /* X joins this lobby (host 0: nothing to join) */
} PhoneRow;
/* roam_game.c: page's rows now (at most max), 0 with free roam with others off */
int roam_game_phone_rows(int page, PhoneRow *rows, int max);
#endif
