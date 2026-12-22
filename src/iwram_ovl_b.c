/* Renderer B, ARM code in the IWRAM overlay */
#include "iwram.h"
#include "gba.h"
#include "game.h"

extern const u32 gGroundBlocks[][4];

/* the columns that scrolled into view when the map moved from old to new */
void horizon_columns_update(const struct BlockMap *map, s32 base, s32 new, s32 old)
{
    s32 width = map->width;
    const u16 *blocks;
    u16 *screen;
    const u16 *tiles, *src;
    u16 *dst;
    s32 count, x, column;
    s32 width2 = width * 2;

    count = new - old;
    if (-width2 > count)
        count += width * 4;
    if (width2 < count)
        count -= width * 4;
    blocks = map->blocks;
    screen = (u16 *)VRAM + base;
    if (count > 16)
        count = 16;
    else if (count < -16)
        count = -16;
    if (count >= 0) {
        x = new - count + 16;
    } else {
        count = -count;
        x = new;
    }
    while (count--) {
        column = x >> 1;
        while (column >= width)
            column -= width;
        tiles = &((const u16 (*)[8])gGroundBlocks)[0][x & 1];
        dst = screen + (x & 15);
        src = tiles + blocks[column] * 8;
        dst[0] = src[0];
        dst[16] = src[2];
        dst[32] = src[4];
        dst[48] = src[6];
        src = tiles + blocks[column + width] * 8;
        dst[64] = src[0];
        dst[80] = src[2];
        dst[96] = src[4];
        dst[112] = src[6];
        src = tiles + blocks[column + width2] * 8;
        dst[128] = src[0];
        dst[144] = src[2];
        x++;
    }
}
