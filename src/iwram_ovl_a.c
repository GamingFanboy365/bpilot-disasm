/* Renderer A, ARM code in the IWRAM overlay: the ground, two layers of horizon and the sky */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"
#include "game.h"
#include "hdma.h"

#define GROUND_MAP (VRAM + 0x8000)

struct GroundBlock {
    u32 rows[4];                /* 4x4 tiles */
};

extern const struct GroundBlock gGroundBlocks[];
extern const u16 gHorizonBlocks[][16];      /* 4x4 tiles */

/* blocks x0 to x1, y0 to y1 of the map; outside of it its border is repeated */
void ground_map_draw_rect(s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 width = gRaceRegs.groundMap->width;
    s32 height = gRaceRegs.groundMap->height;
    s32 x, y, column, row;
    const u32 *src;
    u32 *dst;

    for (y = y0; y < y1; y++) {
        row = y < 0 ? 0 : y;
        if (row >= height)
            row = height - 1;
        for (x = x0; x < x1; x++) {
            column = x < 0 ? 0 : x;
            if (column >= width)
                column = width - 1;
            src = gGroundBlocks[gRaceRegs.groundMap->blocks[width * row + column]].rows;
            dst = (u32 *)GROUND_MAP + (y & 0x1F) * 128 + (x & 0x1F);
            dst[0] = src[0];
            dst[32] = src[1];
            dst += 64;
            dst[0] = src[2];
            dst[32] = src[3];
        }
    }
}

/* the columns that scrolled into view when the map moved from old to new */
void horizon_columns_update_a(const struct BlockMap *map, s32 base, s32 new, s32 old)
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
    if (count > 32)
        count = 32;
    else if (count < -32)
        count = -32;
    if (count >= 0) {
        x = new - count + 31;
    } else {
        count = -count;
        x = new;
    }
    while (count--) {
        column = x >> 2;
        while (column >= width)
            column -= width;
        tiles = &gHorizonBlocks[0][x & 3];
        dst = screen + (x & 31);
        src = tiles + blocks[column] * 16;
        dst[0] = src[0];
        dst[32] = src[4];
        dst[64] = src[8];
        dst[96] = src[12];
        src = tiles + blocks[column + width] * 16;
        dst[128] = src[0];
        dst[160] = src[4];
        dst[192] = src[8];
        dst[224] = src[12];
        src = tiles + blocks[column + width2] * 16;
        dst[256] = src[0];
        dst[288] = src[4];
        x++;
    }
}

/* a background's vertical offset for every line: above, on and below the horizon */
void scanline_fill_vscroll(s32 horizon, s32 height, s32 offset, u16 *dst)
{
    s32 above, below, on, value, i;
    s32 width;

    if (horizon > 80)
        horizon = 80;
    above = -horizon;
    if (above > 160)
        above = 160;
    on = 80;
    if (horizon > 0)
        on = 80 - horizon;
    below = horizon - height;
    if (below < 0) {
        on += below;
        below = 0;
    }
    if (above + on + below > 160) {
        on = 160 - above;
        below = 0;
    }
    width = gHdmaSlots[0].width;
    value = offset + horizon;
    if (above > 0)
        dst += width * above;
    for (i = 0; i < on; i++) {
        *dst = value;
        dst += width;
    }
    for (i = 0; i < below; i++) {
        *dst = value - i - 1;
        dst += width;
    }
}
