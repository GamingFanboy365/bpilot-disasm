#ifndef VOXEL_BG_H
#define VOXEL_BG_H

#include "types.h"

struct BgLayer {
    /* 00 */ s32 baseTile;      /* first tile of the layer in its character block */
    /* 04 */ u16 *map;          /* width and height in blocks, then the block numbers */
    /* 08 */ u16 *blocks;       /* 4 x 4 tiles each */
    /* 0C */ s32 blockX;
    /* 10 */ s32 blockY;
    /* 14 */ s32 tileX;
    /* 18 */ s32 tileY;
    /* 1C */ s32 scrollX;
    /* 20 */ s32 scrollY;
    /* 24 */ s32 row;
    /* 28 */ u16 charBlock;
    /* 2A */ u16 flags;
    /* 2C */ u8 size;
    /* 2D */ u8 priority;
    /* 2E */ u8 screenBlock;
    /* 30 */ u16 parallax;
    /* 34 */ s32 unk34;         /* these two are 0 in every page, the next two are only copied; nothing uses them */
    /* 38 */ s32 unk38;
    /* 3C */ s32 unk3C;
    /* 40 */ s32 unk40;
    /* 44 */ s32 bgX;           /* scroll registers */
    /* 48 */ s32 bgY;
    /* 4C */ u8 unk4C[8];
};

struct BgSystem {
    /* 000 */ void *tiles;      /* of the layers that stream their tiles */
    /* 004 */ s8 mode;          /* 1, 2: number of layers with streamed tiles */
    /* 006 */ s16 page;
    /* 008 */ u16 palette;
    /* 00C */ s32 width;        /* of layer 0 in pixels */
    /* 010 */ s32 height;
    /* 014 */ u8 unk14;          /* 0xFF in every page; nothing reads it */
    /* 018 */ struct BgLayer layers[4];
    /* 168 */ u8 unk168[8];
};

/* A layer as bg_open wants it: numbers of resources or, with larger values, their addresses */
struct BgDef {
    /* 00 */ s32 blocks;        /* -1: none */
    /* 04 */ s32 map;
    /* 08 */ u16 tiles;         /* 0: none */
    /* 0A */ u16 flags;
    /* 0C */ u8 priority;
    /* 0E */ u16 parallax;
    /* 10 */ s32 unk10;         /* this and the next are 0 in every page, see struct BgLayer */
    /* 14 */ s32 unk14;
};

struct BgPage {
    /* 00 */ s16 number;
    /* 04 */ const u8 *name;
    /* 08 */ u16 palette;
    /* 0A */ u16 collision;
    /* 0C */ u16 objectList;
    /* 0E */ u16 waypoints;
    /* 10 */ u8 mode;
    /* 11 */ u8 unk11;          /* 0xFF in every page, see struct BgSystem */
    /* 14 */ struct BgDef layers[4];
};

/* A page as the ROM has it */
struct PageLayer {
    s16 blocks;
    u16 tiles;
    u16 map;
    u16 flags;
    u8 priority;
    u16 parallax;
    s32 unkC;                   /* this and the next are 0 in every page, see struct BgLayer */
    s32 unk10;
};

struct PageRecord {
    s16 number;
    const u8 *name;
    u16 palette;
    u16 collision;
    u16 objectList;
    u16 waypoints;
    u8 mode;
    u8 unk11;                   /* 0xFF in every page, see struct BgSystem */
    struct PageLayer layers[4];
};

#define BGF_SCROLL_X 2
#define BGF_SCROLL_Y 4
#define BGF_MAP 8
#define BGF_WIDE 0x10
#define BGF_START 0x20          /* the start position must be calculated */
#define BGF_KEEP_SCROLL 0x40    /* the scroll registers are left alone */
#define BGF_TALL 0x80
#define BGF_TEXT 0x100          /* no data */
#define BGF_EMPTY 0x200

#define BG_BLOCK_SETS 13
#define BG_MAPS 14

extern struct BgSystem *gBgSystem;

extern const struct PageRecord *page_get_record(s32 page);
extern void bg_open(struct BgPage *page);
extern void bg_calc_scroll(struct BgLayer *layer);
extern void bg_set_cnt(s32 n);
extern void bg_free(void);
extern s32 bg_load_layer(struct BgPage *page, s32 n, s32 tile);
extern void bg_page_load_tiles(struct BgPage *page, s32 n);
extern void bg_draw_map(void);
extern void bg_update(void);
extern void bg_scroll_rows(struct BgLayer *layer);
extern void bg_scroll_columns(struct BgLayer *layer);
extern void bg_stream_rows(struct BgLayer *layer);
extern void bg_stream_columns(struct BgLayer *layer);

#endif
