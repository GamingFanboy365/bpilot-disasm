#ifndef BG_H
#define BG_H

#include "types.h"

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
    u8 unk2F[0x15];
    s32 bgX;                    /* scroll registers */
    s32 bgY;
    u8 unk4C[8];
};

/* Four background layers and the position of the screen in them */
struct BgSystem {
    void *tiles;
    s8 mode;
    u8 unk5[0x13];
    struct BgLayer layers[4];
    s32 screenX;
    s32 screenY;
};

/* Layer as the scenes describe it; numbers of resources or, with BGF_POINTERS, their addresses */
struct BgDef {
    u32 unk0[3];
    s32 blocks;                 /* -1: none */
    s32 map;
    u16 tiles;                  /* 0: none */
    u16 flags;
};

#define BGF_SCROLL_X 2
#define BGF_SCROLL_Y 4
#define BGF_MAP 8
#define BGF_WIDE 0x10
#define BGF_TALL 0x80
#define BGF_POINTERS 0x100
#define BGF_EMPTY 0x200

extern struct BgSystem *gBgSystem;

void bg_load_tiles(struct BgDef *defs, s32 n);
void bg_free(void);


#endif
