/* Loading a page of the front end, copying a layer */
#include "types.h"

#define BGF_MAP 8
#define BGF_EMPTY 0x200

struct BgLayer {
    s32 baseTile;               /* first tile of the layer in its character block */
    u16 *map;                   /* width and height in blocks, then the block numbers */
    u16 *blocks;                /* 4 x 4 tiles each */
    s32 blockX;
    s32 blockY;
    s32 tileX;
    s32 tileY;
    s32 scrollX;
    s32 scrollY;
    s32 row;
    u16 charBlock;
    u16 flags;
    u8 size;
    u8 priority;
    u8 screenBlock;
    u16 unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    s32 unk44;
    s32 unk48;
    u8 unk4C[8];
};

/* Four background layers and the position of the screen in them */
struct BgSystem {
    void *tiles;
    s8 mode;
    u16 page;
    u16 palette;
    s32 width;                  /* in pixels */
    s32 height;
    u8 unk14;
    struct BgLayer layers[4];
    s32 screenX;
    s32 screenY;
};

extern struct BgSystem *gBgSystem;

/* Page of the front end as it lies in the ROM */
struct PageLayer {
    s16 blocks;                 /* -1: none */
    u16 tiles;
    u16 map;
    u16 flags;
    u8 priority;
    u16 unkA;
    s32 unkC;
    s32 unk10;
};

struct FePage {
    u16 id;
    const u8 *name;
    u16 palette;
    u8 mode;
    u8 unkB;
    struct PageLayer layers[4];
};

/* What bg_open takes */
struct SetupLayer {
    s32 blocks;
    s32 map;
    u16 tiles;
    u16 flags;
    u8 priority;
    u16 unkE;
    s32 unk10;
    s32 unk14;
};

struct BgSetup {
    u16 id;
    const u8 *name;
    u16 palette;
    u8 mode;
    u8 unkB;
    struct SetupLayer layers[4];
};

extern struct FePage *fe_page_get(s32 page);
extern void bg_set_cnt(s32 layer);
extern s32 mem_free_checked(void *p);

void bg_open_wrapper(struct BgSetup *setup)
{
    bg_open(setup);
}

void fe_page_load(s32 id)
{
    struct BgSetup setup;
    struct FePage *page;
    s32 i;

    page = fe_page_get(id);
    setup.id = page->id;
    setup.name = page->name;
    setup.palette = page->palette;
    setup.mode = page->mode;
    setup.unkB = page->unkB;
    for (i = 0; i < 4; i++) {
        setup.layers[i].blocks = page->layers[i].blocks;
        setup.layers[i].map = 0;
        setup.layers[i].tiles = 0;
        setup.layers[i].flags = 0;
        setup.layers[i].priority = 0;
        setup.layers[i].unkE = 0;
        setup.layers[i].unk10 = 0;
        setup.layers[i].unk14 = 0;
        if (page->layers[i].blocks != -1 || (page->layers[i].flags >> 8) & 1) {
            setup.layers[i].tiles = page->layers[i].tiles;
            setup.layers[i].flags = page->layers[i].flags;
            setup.layers[i].priority = page->layers[i].priority;
            setup.layers[i].unkE = page->layers[i].unkA;
            setup.layers[i].unk10 = page->layers[i].unkC;
            setup.layers[i].unk14 = page->layers[i].unk10;
            if (!((page->layers[i].flags >> 8) & 1)) {
                if (i == 1 && page->mode == 2)
                    setup.layers[1].blocks = setup.layers[0].blocks;
                else
                    setup.layers[i].blocks = page->layers[i].blocks;
                setup.layers[i].map = page->layers[i].map;
            }
        } else {
            setup.layers[i].flags = BGF_EMPTY;
        }
    }
    bg_open(&setup);
}

/* Layer dst becomes a copy of layer src; priority and unk30 may be changed (-1: not) */
void bg_copy_layer(s32 src, s32 dst, s32 priority, s32 unk30)
{
    s32 mapUsers = 0;
    s32 blockUsers = 0;
    struct BgLayer *from, *to;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gBgSystem->layers[i].map && gBgSystem->layers[i].map == gBgSystem->layers[dst].map)
            mapUsers++;
        if (gBgSystem->layers[i].blocks && gBgSystem->layers[i].blocks == gBgSystem->layers[dst].blocks)
            blockUsers++;
    }
    if (mapUsers == 1)
        mem_free_checked(gBgSystem->layers[dst].map);
    if (blockUsers == 1)
        mem_free_checked(gBgSystem->layers[dst].blocks);
    from = &gBgSystem->layers[src];
    to = &gBgSystem->layers[dst];
    to->baseTile = from->baseTile;
    to->map = from->map;
    to->blocks = from->blocks;
    to->charBlock = from->charBlock;
    to->flags = from->flags;
    to->size = from->size;
    to->unk34 = from->unk34;
    to->unk38 = from->unk38;
    to->unk3C = from->unk3C;
    to->unk40 = from->unk40;
    if (from->flags & BGF_MAP)
        to->screenBlock = from->screenBlock;
    if (priority != -1)
        to->priority = priority;
    if (unk30 != -1)
        to->unk30 = unk30;
    bg_set_cnt(dst);
}
