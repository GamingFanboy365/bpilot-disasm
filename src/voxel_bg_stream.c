/* Scrolling the background layers whose tiles are loaded as they come into the screen */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_bg.h"

#define VRAM 0x06000000
#define DMA_COPY32 0x84000000

/* The tiles of the screen lie in VRAM in 21 lines of 32 */
#define VRAM_TILES (21 * 32)

/* The macros below are plain statements: they only go inside braces */

/* Copies tile number "tile" of the layer to tile "num" of the VRAM block */
#define LOAD_TILE() \
        to = vram + (num << 5); \
        from = gfx + (tile << 5); \
        REG_DMA3->src = from; \
        REG_DMA3->dst = to; \
        REG_DMA3->cnt = DMA_COPY32 | 8; \
        REG_DMA3->cnt;

/* One map entry of a row with its tile */
#define PUT(i) \
        tile = src[i]; \
        pal = palSrc[i]; \
        num = vramLine + x + base; \
        dst[x] = num | pal << 8; \
        LOAD_TILE(); \
        x++; \
        x &= 31;

/* The next block of 4 x 4 tiles in the row of the map */
#define NEXT_BLOCK() \
        cell++; \
        if (cell >= end) \
            cell -= width; \
        src = &tiles[map[cell] * 16]; \
        palSrc = &palRow[map[cell] * 16];

#define PUT_BLOCK() \
        PUT(0); \
        PUT(1); \
        PUT(2); \
        PUT(3); \
        NEXT_BLOCK();

void bg_stream_rows(struct BgLayer *layer)
{
    u16 *map;
    u16 *blocks;
    u8 *pals;
    s32 blockX;
    s32 mapY;
    u8 *gfx;
    u8 *vram;
    s32 base;
    s32 row;
    s32 width;
    s32 height;
    u16 *screen;
    s32 dir;
    s32 line;
    s32 vramLine;
    s32 target;
    u16 *tiles;
    u8 *palRow;
    u16 *dst;
    s32 n;
    s32 end;
    u16 *p;
    s32 x;
    s32 cell;
    u16 *src;
    u8 *palSrc;
    s32 i;
    s32 tile;
    s32 pal;
    s32 num;
    u8 *to;
    const u8 *from;
    s32 first;

    if (!(layer->flags & (BGF_SCROLL_Y | BGF_START)))
        return;
    if (!(layer->flags & BGF_SCROLL_Y))
        target = 0;
    else
        target = layer->bgY;
    if ((layer->scrollY & ~7) == (target & ~7))
        return;
    gfx = gBgSystem->tiles;
    first = layer->charBlock * 512;
    vram = (u8 *)(VRAM + layer->charBlock * 0x4000);
    base = layer->charBlock * VRAM_TILES - first;
    blockX = layer->blockX;
    mapY = layer->blockY;
    p = layer->map;
    width = p[0];
    height = p[1];
    vramLine = layer->row;
    blocks = layer->blocks + 1;
    map = p + 2;
    pals = (u8 *)blocks + (layer->blocks[0] & 0x7FFF) * 32;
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
        vramLine += 21;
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
        vramLine--;
        dir = -1;
    }
    vramLine *= 32;
    while ((layer->scrollY & ~7) != (target & ~7)) {
        if (vramLine >= VRAM_TILES)
            vramLine -= VRAM_TILES;
        else if (vramLine < 0)
            vramLine += VRAM_TILES;
        tiles = &blocks[row * 4];
        palRow = &pals[row * 4];
        line &= 0x3FF;
        dst = &screen[line];
        n = 31;
        x = (layer->scrollX >> 3) & 31;
        cell = blockX + mapY * width;
        src = &tiles[map[cell] * 16];
        palSrc = &palRow[map[cell] * 16];
        end = (mapY + 1) * width;
        i = layer->tileX;
        PUT(i);
        n--;
        i++;
        if (i != 4) {
            PUT(i);
            n--;
            i++;
            if (i != 4) {
                PUT(i);
                n--;
                i++;
                if (i != 4) {
                    PUT(i);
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
            PUT(0);
            n--;
            if (n) {
                PUT(1);
                n--;
                if (n) {
                    PUT(2);
                    n--;
                    if (n) {
                        PUT(3);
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
            vramLine += 32;
            layer->scrollY += 8;
            layer->tileY++;
            if (layer->tileY == 4) {
                layer->tileY = 0;
                layer->blockY++;
                if (layer->blockY == height)
                    layer->blockY = 0;
            }
            layer->row++;
            if (layer->row == 21)
                layer->row = 0;
        } else {
            line -= 32;
            row--;
            if (row < 0) {
                row = 3;
                mapY--;
                if (mapY < 0)
                    mapY += height;
            }
            vramLine -= 32;
            layer->scrollY -= 8;
            layer->tileY--;
            if (layer->tileY < 0) {
                layer->tileY = 3;
                layer->blockY--;
                if (layer->blockY < 0)
                    layer->blockY += height;
            }
            layer->row--;
            if (layer->row < 0)
                layer->row = 20;
        }
    }
}

/* One map entry of a column with its tile */
#define PUT_V(i) \
        tile = src[i]; \
        pal = palSrc[i]; \
        num = vramX + vramLine + base; \
        dst[line] = num | pal << 8; \
        LOAD_TILE(); \
        vramLine += 32; \
        if (vramLine == VRAM_TILES) \
            vramLine = 0; \
        line = (line + 32) & 0x3FF;

/* The next block of 4 x 4 tiles in the column of the map */
#define NEXT_BLOCK_V() \
        cell += width; \
        if (cell >= end) \
            cell -= width * height; \
        src = &tiles[map[cell] * 16]; \
        palSrc = &palRow[map[cell] * 16];

#define PUT_BLOCK_V() \
        PUT_V(0); \
        PUT_V(4); \
        PUT_V(8); \
        PUT_V(12); \
        NEXT_BLOCK_V();

void bg_stream_columns(struct BgLayer *layer)
{
    u16 *map;
    u16 *blocks;
    u8 *pals;
    s32 mapX;
    s32 blockY;
    u8 *gfx;
    u8 *vram;
    s32 base;
    s32 col;
    s32 width;
    u16 *screen;
    s32 dir;
    s32 x;
    s32 vramX;
    s32 target;
    u16 *tiles;
    u8 *palRow;
    u16 *dst;
    s32 n;
    s32 end;
    u16 *p;
    s32 y;
    s32 line;
    s32 vramLine;
    s32 cell;
    u16 *src;
    s32 height;
    u8 *palSrc;
    s32 i;
    s32 tile;
    s32 pal;
    s32 num;
    u8 *to;
    const u8 *from;
    s32 first;

    if (!(layer->flags & (BGF_SCROLL_X | BGF_START)))
        return;
    if (!(layer->flags & BGF_SCROLL_X))
        target = 0;
    else
        target = layer->bgX;
    if ((layer->scrollX & ~7) == (target & ~7))
        return;
    gfx = gBgSystem->tiles;
    first = layer->charBlock * 512;
    vram = (u8 *)(VRAM + layer->charBlock * 0x4000);
    base = layer->charBlock * VRAM_TILES - first;
    mapX = layer->blockX;
    blockY = layer->blockY;
    p = layer->map;
    width = p[0];
    height = p[1];
    vramX = layer->scrollX / 8 & 31;
    blocks = layer->blocks + 1;
    map = p + 2;
    pals = (u8 *)blocks + (layer->blocks[0] & 0x7FFF) * 32;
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
        vramX += 31;
        dir = 1;
    } else {
        x = (layer->scrollX / 8 & 31) - 1;
        col--;
        if (col < 0) {
            col = 3;
            mapX--;
        }
        while (mapX < 0)
            mapX += width;
        vramX--;
        dir = -1;
    }
    while ((layer->scrollX & ~7) != (target & ~7)) {
        vramX &= 31;
        tiles = &blocks[col];
        palRow = &pals[col];
        x &= 31;
        dst = &screen[x];
        y = layer->scrollY >> 3 & 31;
        line = y * 32;
        cell = mapX + blockY * width;
        src = &tiles[map[cell] * 16];
        palSrc = &palRow[map[cell] * 16];
        end = mapX + width * height;
        i = layer->tileY * 4;
        vramLine = layer->row * 32;
        n = 21;
        PUT_V(i);
        n--;
        i += 4;
        if (i != 16) {
            PUT_V(i);
            n--;
            i += 4;
            if (i != 16) {
                PUT_V(i);
                n--;
                i += 4;
                if (i != 16) {
                    PUT_V(i);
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
            PUT_V(0);
            n--;
            if (n) {
                PUT_V(4);
                n--;
                if (n) {
                    PUT_V(8);
                    n--;
                    if (n) {
                        PUT_V(12);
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
            vramX++;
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
            vramX--;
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
