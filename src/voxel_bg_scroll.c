/* Scrolling the background layers: writes the rows and columns that come into the screen */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_bg.h"

#define VRAM 0x06000000

/* The macros below are plain statements: they only go inside braces */

/* One map entry of a row; the line wraps after 32 */
#define PUT(tile) \
        dst[x] = (tile) + base; \
        x = (x + 1) & 31;

/* The next block of 4 x 4 tiles in the row of the map */
#define NEXT_BLOCK() \
        cell++; \
        if (cell >= end) \
            cell -= width; \
        src = &tiles[map[cell] * 16];

#define PUT_BLOCK() \
        PUT(src[0]); \
        PUT(src[1]); \
        PUT(src[2]); \
        PUT(src[3]); \
        NEXT_BLOCK();

void bg_scroll_rows(struct BgLayer *layer)
{
    u16 *map;
    u16 *blocks;
    s32 blockX, mapY, row, width, height;
    u16 *screen;
    s32 dir, line, target;
    u16 *tiles;
    s32 end;
    s32 col;
    u16 *p;
    s32 x;
    u16 *dst;
    s32 base;
    s32 cell;
    u16 *src;
    s32 n;

    if (!(layer->flags & (BGF_SCROLL_Y | BGF_START)))
        return;
    if (!(layer->flags & BGF_SCROLL_Y))
        target = 0;
    else
        target = layer->bgY;
    if ((layer->scrollY & ~7) == (target & ~7))
        return;
    base = layer->baseTile;
    blockX = layer->blockX;
    mapY = layer->blockY;
    p = layer->map;
    width = p[0];
    height = p[1];
    blocks = layer->blocks + 1;
    map = p + 2;
    screen = (u16 *)(VRAM + (layer->screenBlock << 11));
    row = layer->tileY;
    line = (layer->scrollY >> 3) * 32;
    if (target > layer->scrollY) {
        line += 21 * 32;
        mapY += 5;
        row++;
        if (row > 3) {
            row -= 4;
            mapY++;
        }
        while (mapY >= height)
            mapY -= height;
        dir = 1;
    } else {
        line -= 32;
        row--;
        if (row < 0) {
            row = 3;
            mapY--;
        }
        while (mapY < 0)
            mapY += height;
        dir = -1;
    }
    while ((layer->scrollY & ~7) != (target & ~7)) {
        tiles = &blocks[row * 4];
        line &= 0x3FF;
        dst = &screen[line];
        x = (layer->scrollX >> 3) & 31;
        cell = blockX + mapY * width;
        src = &tiles[map[cell] * 16];
        end = (mapY + 1) * width;
        col = layer->tileX;
        if ((layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y)) != (BGF_SCROLL_X | BGF_SCROLL_Y)) {
            for (n = 31; n != -1; n--) {
                dst[x] = src[col] + base;
                col++;
                if (col == 4) {
                    col = 0;
                    NEXT_BLOCK();
                }
                x = (x + 1) & 31;
            }
        } else {
            n = 31;
            PUT(src[col]);
            n--;
            col++;
            if (col != 4) {
                PUT(src[col]);
                n--;
                col++;
                if (col != 4) {
                    PUT(src[col]);
                    n--;
                    col++;
                    if (col != 4) {
                        PUT(src[col]);
                        n--;
                    }
                }
            }
            NEXT_BLOCK();
            PUT_BLOCK();
            PUT_BLOCK();
            PUT_BLOCK();
            PUT_BLOCK();
            PUT_BLOCK();
            PUT_BLOCK();
            n -= 24;
            if (n > 3) {
                PUT_BLOCK();
                n -= 4;
            }
            if (n) {
                PUT(src[0]);
                n--;
                if (n) {
                    PUT(src[1]);
                    n--;
                    if (n) {
                        PUT(src[2]);
                    }
                }
            }
        }
        if (dir >= 0) {
            line += 32;
            row++;
            if (row == 4) {
                row = 0;
                mapY++;
                if (mapY == height)
                    mapY = 0;
            }
            layer->scrollY += 8;
            layer->tileY++;
            if (layer->tileY == 4) {
                layer->tileY = 0;
                layer->blockY++;
                if (layer->blockY == height)
                    layer->blockY = 0;
            }
        } else {
            line -= 32;
            row--;
            if (row < 0) {
                row = 3;
                mapY--;
                if (mapY < 0)
                    mapY += height;
            }
            layer->scrollY -= 8;
            layer->tileY--;
            if (layer->tileY < 0) {
                layer->tileY = 3;
                layer->blockY--;
                if (layer->blockY < 0)
                    layer->blockY += height;
            }
        }
    }
}

/* One map entry of a column; the screen block wraps after 32 lines */
#define PUT_V(tile) \
        dst[line] = (tile) + base; \
        line = (line + 32) & 0x3FF;

/* The next block of 4 x 4 tiles in the column of the map */
#define NEXT_BLOCK_V() \
        cell += width; \
        if (cell >= end) \
            cell -= width * height; \
        src = &tiles[map[cell] * 16];

#define PUT_BLOCK_V() \
        PUT_V(src[0]); \
        PUT_V(src[4]); \
        PUT_V(src[8]); \
        PUT_V(src[12]); \
        NEXT_BLOCK_V();

void bg_scroll_columns(struct BgLayer *layer)
{
    u16 *map;
    u16 *blocks;
    s32 blockY;
    s32 mapX, width, height, col;
    u16 *screen;
    s32 dir, x, target;
    u16 *tiles;
    s32 end;
    u16 *p;
    s32 first;
    u16 *src;
    u16 *dst;
    s32 n;
    s32 cell;
    s32 line;
    s32 tile;
    s32 base;

    if (!(layer->flags & (BGF_SCROLL_X | BGF_START)))
        return;
    if (!(layer->flags & BGF_SCROLL_X))
        target = 0;
    else
        target = layer->bgX;
    if ((layer->scrollX & ~7) == (target & ~7))
        return;
    base = layer->baseTile;
    mapX = layer->blockX;
    blockY = layer->blockY;
    p = layer->map;
    width = p[0];
    height = p[1];
    first = layer->scrollX / 8 & 31;
    blocks = layer->blocks + 1;
    map = p + 2;
    screen = (u16 *)(VRAM + (layer->screenBlock << 11));
    col = layer->tileX;
    if (target > layer->scrollX) {
        x = (layer->scrollX / 8 & 31) + 31;
        mapX += 7;
        col += 3;
        if (col > 3) {
            col -= 4;
            mapX++;
        }
        while (mapX >= width)
            mapX -= width;
        dir = 1;
    } else {
        x = first - 1;
        col--;
        if (col < 0) {
            col = 3;
            mapX--;
        }
        while (mapX < 0)
            mapX += width;
        dir = -1;
    }
    while ((layer->scrollX & ~7) != (target & ~7)) {
        tiles = &blocks[col];
        x &= 31;
        dst = &screen[x];
        line = (layer->scrollY >> 3 & 31) * 32;
        cell = mapX + blockY * width;
        src = &tiles[map[cell] * 16];
        end = mapX + height * width;
        tile = layer->tileY * 4;
        if ((layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y)) != (BGF_SCROLL_X | BGF_SCROLL_Y)) {
            for (n = 31; n != -1; n--) {
                dst[line] = src[tile] + base;
                tile += 4;
                if (tile > 15) {
                    tile = 0;
                    NEXT_BLOCK_V();
                }
                line = (line + 32) & 0x3FF;
            }
        } else {
            PUT_V(src[tile]);
            n = 20;
            tile += 4;
            if (tile != 16) {
                PUT_V(src[tile]);
                n--;
                tile += 4;
                if (tile != 16) {
                    PUT_V(src[tile]);
                    n--;
                    tile += 4;
                    if (tile != 16) {
                        PUT_V(src[tile]);
                        n--;
                    }
                }
            }
            NEXT_BLOCK_V();
            PUT_BLOCK_V();
            PUT_BLOCK_V();
            PUT_BLOCK_V();
            PUT_BLOCK_V();
            n -= 16;
            if (n) {
                PUT_V(src[0]);
                n--;
                if (n) {
                    PUT_V(src[4]);
                    n--;
                    if (n) {
                        PUT_V(src[8]);
                        n--;
                        if (n) {
                            PUT_V(src[12]);
                        }
                    }
                }
            }
        }
        if (dir >= 0) {
            x++;
            col++;
            if (col == 4) {
                col = 0;
                mapX++;
                if (mapX == width)
                    mapX = 0;
            }
            layer->scrollX += 8;
            layer->tileX++;
            if (layer->tileX == 4) {
                layer->tileX = 0;
                layer->blockX++;
                if (layer->blockX == width)
                    layer->blockX = 0;
            }
        } else {
            x--;
            col--;
            if (col < 0) {
                col = 3;
                mapX--;
                if (mapX < 0)
                    mapX += width;
            }
            layer->scrollX -= 8;
            layer->tileX--;
            if (layer->tileX < 0) {
                layer->tileX = 3;
                layer->blockX--;
                if (layer->blockX < 0)
                    layer->blockX += width;
            }
        }
    }
}

#endif
