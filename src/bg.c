/* Background layers: maps of 32 x 32 pixel blocks */
#include "gba.h"
#include "heap.h"
#include "resource.h"
#include "bg.h"

extern void *res_load_to(void *dst, s32 type, s32 index, u32 *size);
extern s32 div(s32 denom, s32 num);
extern s32 mod(s32 denom, s32 num);

/* Loads the map of a layer */
void bg_load_tiles(struct BgSetup *setup, s32 n)
{
    u32 size;

    if (!(setup->layers[n].flags & BGF_POINTERS) && (u32)setup->layers[n].map <= 0x26)
        setup->layers[n].map = (s32)res_load(3, setup->layers[n].map, 0, &size);
}

void bg_set_cnt(s32 n)
{
    struct BgLayer *layer = &gBgSystem->layers[n];

    REG16(0x04000008 + n * 2) = layer->priority | (layer->size << 14) | (layer->screenBlock << 8) | (layer->charBlock << 2);
}

void bg_system_free(void)
{
    mem_free(gBgSystem);
    gBgSystem = NULL;
}

/* Fills the screen blocks of all layers */
void bg_draw_map(void)
{
    s32 n = 0;
    s32 y;
    s32 col;
    s32 row;
    s32 width;
    s32 i;
    s32 screens;
    u16 *blocks;
    struct BgLayer *layer;
    u16 *map;
    u16 *dst;
    s32 base;
    s32 x;
    s32 c;
    s32 rowStart;
    s32 tileX;
    s32 tileY;

    if (gBgSystem->mode != 0) {
        if (gBgSystem->mode == 1)
            n = 1;
        else if (gBgSystem->mode == 2)
            n = 2;
    }
    col = 0;
    row = 0;
    for (; n < 4; n++) {
        layer = &gBgSystem->layers[n];
        if (!(layer->flags & (BGF_POINTERS | BGF_EMPTY))) {
            width = layer->map[0];
            blocks = layer->blocks + 1;
            map = layer->map + 2;
            dst = (u16 *)(VRAM + (layer->screenBlock << 11));
            if (layer->flags & BGF_MAP) {
                base = layer->baseTile;
                screens = 1;
                if (layer->flags & (BGF_WIDE | BGF_TALL))
                    screens = 2;
                for (i = 0; i < screens; i++) {
                    switch (i) {
                    case 0:
                        col = 0;
                        row = 0;
                        break;
                    case 1:
                        if ((layer->flags >> 4) & i) {
                            col = 32;
                            row = 0;
                        } else if ((layer->flags >> 7) & i) {
                            col = 0;
                            row = 32;
                        }
                        break;
                    }
                    rowStart = width * div(4, row);
                    tileY = mod(4, row) * 4;
                    for (y = 0; y < 32; y++) {
                        c = col;
                        tileX = mod(4, c);
                        for (x = 0; x < 32; x++) {
                            *dst = blocks[map[rowStart + div(4, c)] * 16 + tileY + tileX] + base;
                            dst++;
                            c++;
                            tileX = mod(4, tileX + 1);
                        }
                        tileY = mod(16, tileY + 4);
                        row++;
                        if (mod(4, row) == 0)
                            rowStart += width;
                    }
                }
            }
        }
    }
}

/* Position in the map of the first row and column to draw */
void bg_calc_scroll(struct BgLayer *layer)
{
    s32 width = layer->map[0];
    s32 height = layer->map[1];
    s32 blockX;
    s32 blockY;
    s32 tileX;
    s32 tileY;

    if ((layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y)) == (BGF_SCROLL_X | BGF_SCROLL_Y)) {
        layer->scrollX = layer->bgX;
        layer->scrollY = layer->bgY;
    } else if ((layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y)) == BGF_SCROLL_X) {
        layer->scrollX = layer->bgX;
        layer->scrollY = 0;
    } else if ((layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y)) == BGF_SCROLL_Y) {
        layer->scrollX = 0;
        layer->scrollY = layer->bgY;
    } else {
        layer->scrollX = 0;
        layer->scrollY = 0;
    }
    blockX = div(32, layer->scrollX);
    blockX = mod(width, blockX);
    blockY = div(32, layer->scrollY);
    blockY = mod(height, blockY);
    tileX = mod(4, layer->scrollX / 8);
    tileY = mod(4, layer->scrollY / 8);
    layer->row = mod(21, layer->scrollY / 8);
    layer->scrollY -= 168;
    blockY -= 5;
    tileY--;
    while (tileX < 0) {
        blockX--;
        tileX += 4;
    }
    while (tileY < 0) {
        blockY--;
        tileY += 4;
    }
    while (blockX < 0)
        blockX += width;
    while (blockY < 0)
        blockY += height;
    layer->blockX = blockX;
    layer->blockY = blockY;
    layer->tileX = tileX;
    layer->tileY = tileY;
}

/* Frees everything; layers may share a map or blocks */
void bg_free(void)
{
    s32 i;
    s32 j;

    if (gBgSystem == NULL)
        return;
    for (i = 0; i < 4; i++) {
        if (gBgSystem->layers[i].map) {
            mem_free_checked(gBgSystem->layers[i].map);
            for (j = 0; j < 4; j++) {
                if (i != j && gBgSystem->layers[i].map == gBgSystem->layers[j].map)
                    gBgSystem->layers[j].map = NULL;
            }
            gBgSystem->layers[i].map = NULL;
        }
        if (!(gBgSystem->layers[i].flags & BGF_EMPTY)) {
            mem_free_checked(gBgSystem->layers[i].blocks);
            for (j = 0; j < 4; j++) {
                if (i != j && gBgSystem->layers[i].blocks == gBgSystem->layers[j].blocks)
                    gBgSystem->layers[j].blocks = NULL;
            }
            gBgSystem->layers[i].blocks = NULL;
        }
    }
    mem_free_checked(gBgSystem->tiles);
    mem_free(gBgSystem);
    gBgSystem = NULL;
}

void bg_realloc(void)
{
    bg_free();
    gBgSystem = mem_alloc(sizeof(struct BgSystem), MEM_CLEAR | MEM_SPLIT);
}

/* Loads tiles, blocks and map of a layer or takes them from an earlier layer with the same ones;
 * returns the next free tile */
s32 bg_load_layer(struct BgSetup *setup, s32 n, s32 tile)
{
    u32 size;
    s32 used = 0;
    s32 i;

    if (!(setup->layers[n].flags & BGF_EMPTY)) {
        for (i = 0; i < n; i++) {
            if (setup->layers[i].blocks != -1 && setup->layers[i].blocks == setup->layers[n].blocks && setup->layers[i].tiles == setup->layers[n].tiles)
                break;
        }
        if (i == n) {
            if (!(setup->layers[n].flags & BGF_POINTERS)) {
                if ((u32)setup->layers[n].blocks > 0x25) {
                    gBgSystem->layers[n].blocks = (u16 *)setup->layers[n].blocks;
                } else {
                    u16 *blocks = res_load(2, setup->layers[n].blocks, 0, &size);

                    gBgSystem->layers[n].blocks = blocks;
                }
            }
            gBgSystem->layers[n].baseTile = tile;
            if (setup->layers[n].tiles)
                res_load_to((u8 *)VRAM + ((gBgSystem->layers[n].charBlock << 9) + tile) * 32, 4, setup->layers[n].tiles, (u32 *)&used);
        } else {
            gBgSystem->layers[n].blocks = gBgSystem->layers[i].blocks;
            gBgSystem->layers[n].charBlock = gBgSystem->layers[i].charBlock;
            gBgSystem->layers[n].baseTile = gBgSystem->layers[i].baseTile;
        }
        bg_load_tiles(setup, n);
    }
    tile += used / 32;
    return tile;
}
