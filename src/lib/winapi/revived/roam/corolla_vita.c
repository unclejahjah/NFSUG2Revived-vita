/* corolla_vita.c -- the Corolla's factory stickers off (nfsu2.xyz's Decals entry "Factory Stickers", written anew
 * for the Vita: its code is not public), scripts/NFSU2FreeRoam.ini's CorollaStickers = 0 (Car Shop, Stance page).
 *
 * The GT-S stripe and the TWIN CAM 16 stickers are pictures in the car's badging texture, COROLLA_BADGING
 * (CARS/COROLLA/TEXTURES.BIN: 128x128 DXT3, mipmapped), with the chrome COROLLA, TOYOTA and GT-S badges below them:
 *   y 0-31          the GT-S stripe (its box and letters), the whole width
 *   y 32-51, x < 68 TWIN (right of it, the hood scoop's shading: kept)
 *   y 52-81, x < 104 CAM16 and its two lines (right of it, a black disc: kept)
 *   y 82-127        COROLLA, TOYOTA, GT-S, the exhaust tip, the fuel cap: kept
 * (read from the PC game's file, 2026-12-04).  Off: before the game makes the texture (0x5CE170, thiscall on the
 * texture's record), the stickers' texels get alpha 0 in every mip level, so the car draws none of them.  The
 * record: +0xC its name (24 bytes), +0x44/+0x46 width and height, +0x4E its mip levels, +0x70 its pixels (the
 * levels one after another), [+0] its platform info, +0x14 the format ('DXT3').  A DXT3 block is 16 bytes, its first
 * 8 the 4x4 texels' alpha, 4 bits each, a row a 16-bit word. */
#include "mp/cpu.h"
#include "mp/guest.h"
#include <stdio.h>
#include <string.h>

const char *roam_opt(const char *name);   /* roam_vita.cpp: the .ini's value for nfsu2-web's environment name */

#define TI_NAME     0x0cu
#define TI_W        0x44u
#define TI_H        0x46u
#define TI_LEVELS   0x4eu
#define TI_PIXELS   0x70u
#define PF_FORMAT   0x14u
#define FOURCC_DXT3 0x33545844u
#define SIDE        128

static int sticker(int x, int y){
    return y < 32 || (y < 52 ? x < 68 : y < 82 && x < 104);
}

void corolla_badging(uint32_t ti){
    if (!nfsu2_guest_base || !guest_ok_bytes(ti, 0x7cu)) return;
    char name[25] = {0};
    for (int i = 0; i < 24; i++) name[i] = (char)MR8(ti + TI_NAME + (uint32_t)i);
    if (strcmp(name, "COROLLA_BADGING")) return;
    const char *v = roam_opt("NFSU2_COROLLA_STICKERS");
    if (!v || strcmp(v, "0")) return;
    uint32_t pf = MR32(ti), px = MR32(ti + TI_PIXELS);
    int w = MR16(ti + TI_W), h = MR16(ti + TI_H), levels = (int8_t)MR8(ti + TI_LEVELS);
    if (!guest_ok_bytes(pf, 0x18u) || MR32(pf + PF_FORMAT) != FOURCC_DXT3 || w != SIDE || h != SIDE || levels < 1 || levels > 8){
        fprintf(stderr, "[corolla] COROLLA_BADGING is not the game's 128x128 DXT3: stickers left on\n");
        return;
    }
    uint32_t at = px, cleared = 0;
    for (int l = 0; l < levels; l++){
        int lw = SIDE >> l, bw = (lw + 3) / 4;
        uint32_t bytes = (uint32_t)(bw * bw) * 16u;
        if (!guest_ok_bytes(at, bytes)) return;
        for (int y = 0; y < lw; y++)
            for (int x = 0; x < lw; x++){
                /* the level-0 texel at the middle of this one's footprint */
                int s = 1 << l, cx = x * s + s / 2, cy = y * s + s / 2;
                if (!sticker(cx, cy)) continue;
                uint32_t blk = at + (uint32_t)((y / 4) * bw + x / 4) * 16u, row = blk + (uint32_t)(y % 4) * 2u;
                uint16_t a = MR16(row);
                a &= (uint16_t)~(0xfu << (4 * (x % 4)));
                MR16(row) = a;
                cleared++;
            }
        at += bytes;
    }
    fprintf(stderr, "[corolla] factory stickers off: %u texels of COROLLA_BADGING clear (%d levels)\n", cleared, levels);
}
