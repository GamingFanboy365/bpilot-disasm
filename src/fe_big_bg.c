/* Opening the backgrounds of a page: maps, tiles and where they lie in the VRAM */
#include "fe_big_bg.h"

#define REG_DISPCNT REG16(0x04000000)

extern s16 gCurrentPage;
extern s16 gCoursePage;

extern void clear_bg_vram(void);
extern void pal_bg_load(s32 id);
extern void *res_load(s32 type, s32 id, s32 flags, void *size);
extern void *res_load_or_ptr(s32 type, s32 id, s32 flags, void *size);
extern void bg_load_tiles(struct BgSetup *setup, s32 layer);
extern s32 bg_load_layer(struct BgSetup *setup, s32 layer, s32 tile);
extern void bg_draw_map(void);
extern void bg_set_cnt(s32 layer);


/* Loads the layers and gives each its place in VRAM */
void bg_open(struct BgSetup *setup)
{
    struct BgLayer *layer;
    vu16 show;
    u32 control;
    void *data;
    s32 size, blocksSize;
    s32 i, j, count, big, block, tile, last;

    clear_bg_vram();
    gBgSystem = mem_alloc(sizeof(struct BgSystem), MEM_CLEAR | MEM_SPLIT);
    gBgSystem->page = setup->id;
    gCurrentPage = setup->id;
    gCoursePage = -1;
    gBgSystem->mode = setup->mode;
    gBgSystem->palette = setup->palette;
    gBgSystem->unk14 = setup->unkB;
    for (j = 0; j < 4; j++)
        gBgSystem->layers[j].flags = setup->layers[j].flags;
    show = 0;
    if (gBgSystem->mode == 0) {
        gBgSystem->layers[0].charBlock = 0;
        gBgSystem->layers[1].charBlock = 2;
        gBgSystem->layers[2].charBlock = 2;
        gBgSystem->layers[3].charBlock = 2;
        bg_load_layer(setup, 0, 0);
        tile = bg_load_layer(setup, 1, 0);
        tile = bg_load_layer(setup, 2, tile);
        bg_load_layer(setup, 3, tile);
    } else if (gBgSystem->mode == 1) {
        gBgSystem->layers[0].charBlock = 0;
        gBgSystem->layers[1].charBlock = 2;
        gBgSystem->layers[2].charBlock = 2;
        gBgSystem->layers[3].charBlock = 2;
        if (!(setup->layers[0].flags & BGF_EMPTY)) {
            if ((u32)setup->layers[0].blocks > 0x25) {
                gBgSystem->layers[0].blocks = (u16 *)setup->layers[0].blocks;
            } else {
                data = res_load(2, setup->layers[0].blocks, 0, &blocksSize);
                gBgSystem->layers[0].blocks = data;
            }
            data = res_load_or_ptr(4, setup->layers[0].tiles, 0, &size);
            gBgSystem->tiles = data;
            bg_load_tiles(setup, 0);
        }
        tile = bg_load_layer(setup, 1, 0);
        tile = bg_load_layer(setup, 2, tile);
        bg_load_layer(setup, 3, tile);
    } else if (gBgSystem->mode == 2) {
        gBgSystem->layers[0].charBlock = 0;
        gBgSystem->layers[1].charBlock = 1;
        gBgSystem->layers[2].charBlock = 2;
        gBgSystem->layers[3].charBlock = 2;
        if (!(setup->layers[0].flags & BGF_EMPTY)) {
            if ((u32)setup->layers[0].blocks > 0x25) {
                gBgSystem->layers[0].blocks = (u16 *)setup->layers[0].blocks;
            } else {
                data = res_load(2, setup->layers[0].blocks, 0, &blocksSize);
                gBgSystem->layers[0].blocks = data;
            }
            data = res_load_or_ptr(4, setup->layers[0].tiles, 0, &size);
            gBgSystem->tiles = data;
            bg_load_tiles(setup, 0);
        }
        if (!(setup->layers[1].flags & BGF_EMPTY)) {
            gBgSystem->layers[1].blocks = gBgSystem->layers[0].blocks;
            bg_load_tiles(setup, 1);
        }
        tile = bg_load_layer(setup, 2, gBgSystem->layers[2].charBlock * (21 * 32) - gBgSystem->layers[2].charBlock * 512);
        bg_load_layer(setup, 3, tile);
    }
    pal_bg_load(setup->palette);
    for (i = 0; i < 4; i++) {
        layer = &gBgSystem->layers[i];
        if (!(setup->layers[i].flags & BGF_EMPTY)) {
            layer->flags = setup->layers[i].flags;
            if (!(layer->flags & BGF_POINTERS)) {
                show |= 0x100 << i;
                layer->map = (u16 *)setup->layers[i].map;
            }
            if (layer->flags & (BGF_SCROLL_X | BGF_SCROLL_Y))
                layer->flags |= BGF_START;
            layer->priority = setup->layers[i].priority;
            layer->parallax = setup->layers[i].parallax;
            layer->unk34 = setup->layers[i].unk10;
            layer->unk38 = setup->layers[i].unk14;
            if (layer->flags >> 4 & 1)
                layer->size = 1;
            else if (layer->flags >> 7 & 1)
                layer->size = 2;
            else
                layer->size = 0;
            if (i == 0) {
                gBgSystem->width = layer->map[0] * 32;
                gBgSystem->height = layer->map[1] * 32;
            }
        }
    }
    big = 0;
    count = 0;
    for (i = 0; i < 4; i++) {
        if (!(gBgSystem->layers[i].flags & BGF_EMPTY)) {
            count++;
            if (gBgSystem->layers[i].flags & (BGF_WIDE | BGF_TALL))
                big++;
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
        switch (big) {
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
            switch (count) {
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
                last = 31;
                for (i = 0; i < 4; i++) {
                    layer = &gBgSystem->layers[i];
                    if (!(layer->flags & BGF_EMPTY)) {
                        if (layer->flags & (BGF_WIDE | BGF_TALL)) {
                            block -= 2;         /* and not stored */
                        } else if (last == 31) {
                            layer->screenBlock = last;
                            last = 0;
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
    control = REG_DISPCNT & 0xF0F0;
    show = control | show;
    REG_DISPCNT = show;
    bg_draw_map();
}
