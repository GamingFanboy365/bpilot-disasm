#ifndef FE_BIG_BG_H
#define FE_BIG_BG_H

/* Background layers with all the fields that bg_open sets */
#include "gba.h"
#include "heap.h"

#define BGF_SCROLL_X 2
#define BGF_SCROLL_Y 4
#define BGF_MAP 8
#define BGF_WIDE 0x10
#define BGF_START 0x20          /* the whole screen must be drawn */
#define BGF_TALL 0x80
#define BGF_POINTERS 0x100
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
    u16 parallax;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    s32 bgX;                    /* scroll registers */
    s32 bgY;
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

/* What bg_open takes */
struct SetupLayer {
    s32 blocks;
    s32 map;
    u16 tiles;
    u16 flags;
    u8 priority;
    u16 parallax;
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

#endif
