/* Background layers: maps of 32 x 32 pixel blocks */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_asset.h"
#include "voxel_bg.h"

#define REG16(a) (*(vu16 *)(a))
#define VRAM 0x06000000

extern s16 gRaceLevel;
extern s16 gSelectedLevel;

extern void clear_bg_vram(void);
extern void pal_bg_load(s32 id);

#define LAYER_HAS_MAP(l) (!((l)->flags & BGF_EMPTY))

void bg_open(struct BgPage *page)
{
    vu16 dispcnt;
    u32 size;
    u32 tilesSize;
    s32 i, tile, wide, empty, block, next;
    struct BgLayer *layer;
    u8 *tiles;
    u16 old;
    s32 j;
    s16 number;
    s16 *level;
    void *blocks;
    struct BgSystem *bg;

    clear_bg_vram();
    gBgSystem = bg = heap_alloc(sizeof(struct BgSystem), MEM_CLEAR | MEM_IWRAM);
    level = &gRaceLevel;
    number = page->number;
    *level = bg->page = number;
    gSelectedLevel = -1;
    bg->mode = page->mode;
    bg->palette = page->palette;
    bg->unk14 = page->unk11;
    for (j = 0; j < 4; j++)
        gBgSystem->layers[j].flags = page->layers[j].flags;
    dispcnt = 0;
    if (gBgSystem->mode == 0) {
        gBgSystem->layers[0].charBlock = 0;
        gBgSystem->layers[1].charBlock = 2;
        gBgSystem->layers[2].charBlock = 2;
        gBgSystem->layers[3].charBlock = 2;
        bg_load_layer(page, 0, 0);
        tile = bg_load_layer(page, 1, 0);
        tile = bg_load_layer(page, 2, tile);
        bg_load_layer(page, 3, tile);
    } else if (gBgSystem->mode == 1) {
        gBgSystem->layers[0].charBlock = 0;
        gBgSystem->layers[1].charBlock = 2;
        gBgSystem->layers[2].charBlock = 2;
        gBgSystem->layers[3].charBlock = 2;
        if (!(page->layers[0].flags & BGF_EMPTY)) {
            if ((u32)page->layers[0].blocks < BG_BLOCK_SETS) {
                blocks = asset_load(2, page->layers[0].blocks, 0, &size);
                gBgSystem->layers[0].blocks = blocks;
            } else {
                gBgSystem->layers[0].blocks = (u16 *)page->layers[0].blocks;
            }
            tiles = asset_load_or_ptr(4, page->layers[0].tiles, 0, &tilesSize);
            gBgSystem->tiles = tiles;
            bg_page_load_tiles(page, 0);
        }
        tile = bg_load_layer(page, 1, 0);
        tile = bg_load_layer(page, 2, tile);
        bg_load_layer(page, 3, tile);
    } else if (gBgSystem->mode == 2) {
        gBgSystem->layers[0].charBlock = 0;
        gBgSystem->layers[1].charBlock = 1;
        gBgSystem->layers[2].charBlock = 2;
        gBgSystem->layers[3].charBlock = 2;
        if (!(page->layers[0].flags & BGF_EMPTY)) {
            if ((u32)page->layers[0].blocks < BG_BLOCK_SETS) {
                blocks = asset_load(2, page->layers[0].blocks, 0, &size);
                gBgSystem->layers[0].blocks = blocks;
            } else {
                gBgSystem->layers[0].blocks = (u16 *)page->layers[0].blocks;
            }
            tiles = asset_load_or_ptr(4, page->layers[0].tiles, 0, &tilesSize);
            gBgSystem->tiles = tiles;
            bg_page_load_tiles(page, 0);
        }
        if (!(page->layers[1].flags & BGF_EMPTY)) {
            gBgSystem->layers[1].blocks = gBgSystem->layers[0].blocks;
            bg_page_load_tiles(page, 1);
        }
        tile = bg_load_layer(page, 2, gBgSystem->layers[2].charBlock * (21 * 32) - gBgSystem->layers[2].charBlock * 512);
        bg_load_layer(page, 3, tile);
    }
    pal_bg_load(page->palette);
    for (i = 0; i < 4; i++) {
        layer = &gBgSystem->layers[i];
        if (!(page->layers[i].flags & BGF_EMPTY)) {
            layer->flags = page->layers[i].flags;
            if (!(layer->flags & BGF_TEXT)) {
                dispcnt |= 0x100 << i;
                layer->map = (u16 *)page->layers[i].map;
            }
            if (layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y))
                layer->flags |= BGF_START;
            layer->priority = page->layers[i].priority;
            layer->parallax = page->layers[i].parallax;
            layer->unk34 = page->layers[i].unk10;
            layer->unk38 = page->layers[i].unk14;
            if (layer->flags & BGF_WIDE)
                layer->size = 1;
            else if (layer->flags & BGF_TALL)
                layer->size = 2;
            else
                layer->size = 0;
            if (i == 0) {
                gBgSystem->width = layer->map[0] * 32;
                gBgSystem->height = layer->map[1] * 32;
            }
        }
    }
    wide = 0;
    empty = 0;
    for (i = 0; i < 4; i++) {
        layer = &gBgSystem->layers[i];
        if (!(layer->flags & BGF_EMPTY)) {
            empty++;
            if (layer->flags & (BGF_WIDE | BGF_TALL))
                wide++;
        }
    }
    switch (gBgSystem->mode) {
    case 0:
        block = 32;
        for (i = 0; i < 4; i++) {
            layer = &gBgSystem->layers[i];
            if (!(layer->flags & BGF_EMPTY)) {
                if (layer->flags & (BGF_WIDE | BGF_TALL))
                    block -= 2;
                else
                    block--;
                layer->screenBlock = block;
            }
        }
        break;
    case 1:
        switch (wide) {
        case 0:
        case 1:
            block = 16;
            for (i = 0; i < 4; i++) {
                layer = &gBgSystem->layers[i];
                if (!(layer->flags & BGF_EMPTY)) {
                    if (layer->flags & (BGF_WIDE | BGF_TALL))
                        block -= 2;
                    else
                        block--;
                    layer->screenBlock = block;
                }
            }
            break;
        case 2:
            switch (empty) {
            case 2:
            case 3:
                block = 16;
                for (i = 0; i < 4; i++) {
                    layer = &gBgSystem->layers[i];
                    if (!(layer->flags & BGF_EMPTY)) {
                        if (layer->flags & (BGF_WIDE | BGF_TALL))
                            block -= 2;
                        else
                            block--;
                        layer->screenBlock = block;
                    }
                }
                break;
            case 4:
                block = 16;
                next = 31;
                for (i = 0; i < 4; i++) {
                    layer = &gBgSystem->layers[i];
                    if (!(layer->flags & BGF_EMPTY)) {
                        if (layer->flags & (BGF_WIDE | BGF_TALL)) {
                            block -= 2;
                        } else if (next == 31) {
                            layer->screenBlock = next;
                            next = 0;
                        } else {
                            block--;
                            layer->screenBlock = block;
                        }
                    }
                }
                break;
            }
            break;
        case 3:
            gBgSystem->layers[0].screenBlock = 15;
            gBgSystem->layers[1].screenBlock = 30;
            gBgSystem->layers[2].screenBlock = 13;
            gBgSystem->layers[3].screenBlock = 11;
            break;
        }
        break;
    case 2:
        block = 32;
        for (i = 0; i < 4; i++) {
            layer = &gBgSystem->layers[i];
            if (!(layer->flags & BGF_EMPTY)) {
                if (layer->flags & (BGF_WIDE | BGF_TALL))
                    block -= 2;
                else
                    block--;
                layer->screenBlock = block;
            }
        }
        break;
    }
    for (i = 0; i < 4; i++) {
        layer = &gBgSystem->layers[i];
        if (!(layer->flags & BGF_EMPTY))
            bg_set_cnt(i);
    }
    old = REG16(0x04000000) & 0xF0F0;
    dispcnt = old | dispcnt;
    REG16(0x04000000) = dispcnt;
    bg_draw_map();
}

void page_open(s32 number)
{
    const struct PageRecord *record = page_get_record(number);
    struct BgPage page;
    s32 i;

    page.number = record->number;
    page.name = record->name;
    page.palette = record->palette;
    page.collision = record->collision;
    page.objectList = record->objectList;
    page.waypoints = record->waypoints;
    page.mode = record->mode;
    page.unk11 = record->unk11;
    for (i = 0; i < 4; i++) {
        page.layers[i].blocks = record->layers[i].blocks;
        page.layers[i].map = 0;
        page.layers[i].tiles = 0;
        page.layers[i].flags = 0;
        page.layers[i].priority = 0;
        page.layers[i].parallax = 0;
        page.layers[i].unk10 = 0;
        page.layers[i].unk14 = 0;
        if (record->layers[i].blocks != -1 || (record->layers[i].flags & BGF_TEXT)) {
            page.layers[i].tiles = record->layers[i].tiles;
            page.layers[i].flags = record->layers[i].flags;
            page.layers[i].priority = record->layers[i].priority;
            page.layers[i].parallax = record->layers[i].parallax;
            page.layers[i].unk10 = record->layers[i].unkC;
            page.layers[i].unk14 = record->layers[i].unk10;
            if (!(record->layers[i].flags & BGF_TEXT)) {
                if (i == 1 && record->mode == 2)
                    page.layers[1].blocks = page.layers[0].blocks;
                else
                    page.layers[i].blocks = record->layers[i].blocks;
                page.layers[i].map = record->layers[i].map;
            }
        } else {
            page.layers[i].flags |= BGF_EMPTY;
        }
    }
    bg_open(&page);
}

void bg_open_veneer(struct BgPage *page)
{
    bg_open(page);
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
        tileX += 4;
        blockX--;
    }
    while (tileY < 0) {
        tileY += 4;
        blockY--;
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

/* Loads tiles, blocks and map of a layer or takes them from an earlier layer with the same ones;
 * returns the next free tile */
s32 bg_load_layer(struct BgPage *page, s32 n, s32 tile)
{
    u32 size;
    u32 used = 0;
    s32 i;
    u16 *blocks;

    if (!(page->layers[n].flags & BGF_EMPTY)) {
        for (i = 0; i < n; i++) {
            if (page->layers[i].blocks != -1 && page->layers[i].blocks == page->layers[n].blocks
                && page->layers[i].tiles == page->layers[n].tiles)
                break;
        }
        if (i != n) {
            gBgSystem->layers[n].blocks = gBgSystem->layers[i].blocks;
            gBgSystem->layers[n].charBlock = gBgSystem->layers[i].charBlock;
            gBgSystem->layers[n].baseTile = gBgSystem->layers[i].baseTile;
        } else {
            if (!(page->layers[n].flags & BGF_TEXT)) {
                blocks = (u16 *)page->layers[n].blocks;
                if ((u32)blocks < BG_BLOCK_SETS)
                    blocks = asset_load(2, (s32)blocks, 0, &size);
                gBgSystem->layers[n].blocks = blocks;
            }
            gBgSystem->layers[n].baseTile = tile;
            if (page->layers[n].tiles)
                asset_load_to(&((u16 (*)[0x2000])VRAM)[gBgSystem->layers[n].charBlock][tile * 16], 4, page->layers[n].tiles, &used);
        }
        bg_page_load_tiles(page, n);
    }
    tile += (s32)used / 32;
    return tile;
}

/* Loads the map of a layer */
void bg_page_load_tiles(struct BgPage *page, s32 n)
{
    u32 size;

    if (!(page->layers[n].flags & BGF_TEXT) && (u32)page->layers[n].map < BG_MAPS)
        page->layers[n].map = (s32)asset_load(3, page->layers[n].map, 0, &size);
}

/* Lets a layer show the data of another one; its own is freed */
void bg_layer_share(s32 from, s32 to, s32 priority, s32 parallax)
{
    struct BgLayer *src, *dst;
    s32 maps = 0;
    s32 blocks = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gBgSystem->layers[i].map && gBgSystem->layers[i].map == gBgSystem->layers[to].map)
            maps++;
        if (gBgSystem->layers[i].blocks && gBgSystem->layers[i].blocks == gBgSystem->layers[to].blocks)
            blocks++;
    }
    if (maps == 1)
        mem_free_checked(gBgSystem->layers[to].map);
    if (blocks == 1)
        mem_free_checked(gBgSystem->layers[to].blocks);
    src = &gBgSystem->layers[from];
    dst = &gBgSystem->layers[to];
    dst->baseTile = src->baseTile;
    dst->map = src->map;
    dst->blocks = src->blocks;
    dst->charBlock = src->charBlock;
    dst->flags = src->flags;
    dst->size = src->size;
    dst->unk34 = src->unk34;
    dst->unk38 = src->unk38;
    dst->unk3C = src->unk3C;
    dst->unk40 = src->unk40;
    if (src->flags & BGF_MAP)
        dst->screenBlock = src->screenBlock;
    if (priority != -1)
        dst->priority = priority;
    if (parallax != -1)
        dst->parallax = parallax;
    bg_set_cnt(to);
}

/* Fills the screen blocks of the layers that do not stream */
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
    u16 *map;
    u16 *dst;
    struct BgLayer *layer;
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
        if (!(layer->flags & (BGF_TEXT | BGF_EMPTY))) {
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
                        if (layer->flags & BGF_WIDE) {
                            col = 32;
                            row = 0;
                        } else if (layer->flags & BGF_TALL) {
                            col = 0;
                            row = 32;
                        }
                        break;
                    }
                    rowStart = div(4, row) * width;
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

/* Every frame: draws what came into view and sets the scroll registers */
void bg_update(void)
{
    vu16 *reg = (vu16 *)0x04000010;
    struct BgLayer *layer = gBgSystem->layers;
    s32 streamed = 1;
    s32 i;

    if (gBgSystem->mode == 2)
        streamed = 2;
    for (i = 0; i < 4; i++) {
        if (!(layer->flags & (BGF_TEXT | BGF_EMPTY))) {
            if (layer->flags & BGF_START)
                bg_calc_scroll(layer);
            if (!(layer->flags & BGF_MAP)) {
                switch (gBgSystem->mode) {
                case 0:
                    bg_scroll_rows(layer);
                    bg_scroll_columns(layer);
                    break;
                case 1:
                case 2:
                    if (i < streamed) {
                        bg_stream_rows(layer);
                        bg_stream_columns(layer);
                    } else {
                        bg_scroll_rows(layer);
                        bg_scroll_columns(layer);
                    }
                    break;
                }
            }
            if (!(layer->flags & BGF_KEEP_SCROLL)) {
                reg[1] = layer->bgY & 0x1FF;
                reg[0] = layer->bgX & 0x1FF;
            }
            if (layer->flags & BGF_START)
                layer->flags &= ~BGF_START;
        }
        reg += 2;
        layer++;
    }
}

/* Frees everything; layers may share a map or blocks */
void bg_free(void)
{
    s32 i, j;
    struct BgLayer *layer;
    void **map;

    if (gBgSystem == NULL)
        return;
    for (i = 0; i < 4; i++) {
        layer = &gBgSystem->layers[i];
        map = (void **)&gBgSystem->layers[0].map;        /* the same field of layer i */
        map += i * (sizeof(struct BgLayer) / 4);
        if (*map) {
            mem_free_checked(*map);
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
    heap_free(gBgSystem);
    gBgSystem = NULL;
}
#endif
