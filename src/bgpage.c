/* Loading a page of the front end, copying a layer */
#include "bg.h"

/* Page of the front end as it lies in the ROM */
struct PageLayer {
    s16 blocks;                 /* -1: none */
    u16 tiles;
    u16 map;
    u16 flags;
    u8 priority;
    u16 parallax;
    s32 unkC;                   /* this and the next are 0 in every page, see struct BgLayer */
    s32 unk10;
};

struct FePage {
    u16 id;
    const u8 *name;
    u16 palette;
    u8 mode;
    u8 unkB;                    /* 0xFF in every page, see struct BgSystem */
    struct PageLayer layers[4];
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
        setup.layers[i].parallax = 0;
        setup.layers[i].unk10 = 0;
        setup.layers[i].unk14 = 0;
        if (page->layers[i].blocks != -1 || (page->layers[i].flags >> 8) & 1) {
            setup.layers[i].tiles = page->layers[i].tiles;
            setup.layers[i].flags = page->layers[i].flags;
            setup.layers[i].priority = page->layers[i].priority;
            setup.layers[i].parallax = page->layers[i].parallax;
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

/* Layer dst becomes a copy of layer src; priority and parallax may be changed (-1: not) */
void bg_copy_layer(s32 src, s32 dst, s32 priority, s32 parallax)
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
    if (parallax != -1)
        to->parallax = parallax;
    bg_set_cnt(dst);
}
