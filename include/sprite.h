#ifndef SPRITE_H
#define SPRITE_H

#include "types.h"
#include "heap.h"

/* One OBJ of a frame */
struct SprPiece {
    s8 x;
    s8 y;
    u8 tileCount;
    u8 shape;                   /* index in gObjShapeWidths / gObjShapeHeights */
};

struct SprFrame {
    u16 tiles;                  /* offset from the animation */
    u16 pieces;                 /* offset from the animation */
    u16 pieceCount;
    u16 tileSize;
};

struct SprAnim {
    u8 frameCount;
    u8 waveAngle;               /* of a text that waves */
    u16 tileCount;
    struct SprFrame frames[1];
};

/* Sprite resource */
struct SprData {
    u16 palette;
    u8 animCount;
    u8 unk3;
    u16 tileCount;
    u16 unk6;
    u32 anims[1];               /* offsets from the resource */
};

/* Sizes that the prototype has smaller */
#ifdef VERSION_PROTO
#define SPRITE_MAX 70
#define SPR_RES_TOTAL 0xB1
#else
#define SPRITE_MAX 80
#define SPR_RES_TOTAL 0xBD
#endif

#define SPR_ANIM(data, n) ((struct SprAnim *)((u8 *)(data) + (data)->anims[n]))

struct OamEntry {
    u32 attr01;
    u16 attr2;
    u16 affine;
};

#define SPRF_BLINK_MASK 0x38
#define SPRF_HIDDEN 0x40
#define SPRF_BG_RELATIVE 0x80   /* position in the background instead of on the screen */
#define SPRF_BACKWARDS 0x100   /* spr_anim_pingpong */
#define SPRF_OWN_DATA 0x200     /* the resource is freed with the sprite */
#define SPRF_SHARED 0x800       /* tiles in gSharedTiles */
#define SPRF_TILES_RAW 0x1000
#define SPRF_DELETE 0x2000      /* freed by the next spr_draw_all */
#define SPRF_REDRAW 0x4000
#define SPRF_NEW_TILES 0x8000
#define SPRF_SHARED_TILES 0x10000
#define SPRF_MULTI 0x200000     /* shared tiles of more than one frame */
#define SPRF_AFFINE 0x80000
#define SPRF_DOUBLE_SIZE 0x100000
#define SPRF_NO_TILES 0x400000  /* the tiles are not its own */

struct Sprite {
    struct SprData *data;
    s32 x;
    s32 y;
    s16 res;                    /* -1: instance is free */
    s16 newPalette;             /* -1: no change */
    s16 tile;                   /* first OBJ tile, -1 none */
    s16 frame;                  /* 8.8 */
    u32 flags;
    s16 scaleX;                 /* 0x100 = 1.0 */
    s16 scaleY;
    u16 layer;
    s8 palSlot;
    u8 anim;
    u8 angle;
    u8 priority;
    u8 oamCount;
    s8 sharedIndex;             /* in gSharedTiles */
    s16 oamX;                   /* position the OAM entries were built for */
    s16 oamY;
    u16 *oam;
    struct Sprite *prev;        /* draw list */
    struct Sprite *next;        /* draw list or free list */
};

struct SprRes {
    s16 id;                     /* -1: free slot */
    struct SprData *data;
};

struct SharedTiles {
    s16 res;                    /* -1: free slot */
    s16 tile;
    s16 count;
    u8 refs;
};

struct TileDma {
    u8 flags;                   /* bit 0: source has a compression header */
    const void *src;
    u16 size;
    u16 tile;
};

extern struct Sprite *gSprArray;
extern struct Sprite *gSprDrawList;
extern struct Sprite *gSprFreeList;
extern s16 gSprCount;
extern u32 gSprUsedCount;
extern struct SprRes *gSprResLoaded;
extern s32 gSprResCount;
extern struct SharedTiles *gSharedTiles;
extern s32 gSharedTilesCount;
#ifdef OAM_AS_WORDS            /* spr_draw_all.c handles the entries as pairs of words */
extern u32 *gOamShadow, *gOamNext, *gOamEnd;
#else
extern struct OamEntry *gOamShadow;
extern struct OamEntry *gOamNext;
extern struct OamEntry *gOamEnd;
#endif
extern struct TileDma *gTileDmaList;
extern s32 gTileDmaCount;
extern u32 gObjTileMap[32];
extern u8 gObjTileBitmapMode;
extern s32 gSprDefaultPriority;
extern u8 gSprResShared[SPR_RES_TOTAL];
extern s16 gPalObjIds[16];
extern u8 gPalObjRefs[16];
extern u8 gPalObjFlags[16];
extern u8 gSprBlinkCounter;
extern u8 gOamAffineCount;
extern const s8 gObjShapeWidths[12];
extern const s8 gObjShapeHeights[12];

/* memory and resources */
extern u8 *res_get(s32 type, s32 id);
extern void *res_load(s32 type, s32 id, u32 flags, void *unk);
extern void *mem_alloc_largest(s32 flags, u32 *size);
extern s32 pal_obj_ref(s32 id);
extern void pal_obj_unref(s32 slot);
extern void pal_nofade_clear_all(void);

/* oam.c */
void oam_flush(void);
s32 oam_affine_add(s16 pa, s16 pb, s16 pc, s16 pd);
void tile_dma_queue(const void *src, s32 tile, s32 size, s32 flags);
void spr_queue_tiles(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame);
void spr_draw_plain(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame, u16 attr0, u16 attr2);
void spr_draw_scaled(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame, u16 attr0, u16 attr2);
void spr_draw_rotated(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame, u16 attr0, u16 attr2);

/* objtile.c */
void objtile_map_clear(void);
void objtile_mark(s32 first, s32 count, s32 used);
void objtile_free(s32 first, s32 count);
s32 objtile_alloc_low(s32 count);
s32 objtile_alloc_high(s32 count);
s32 objtile_alloc(s32 count);
void objtile_compact(void);
s32 shared_tiles_first(s32 res);
s32 shared_tiles_find(s32 res);
void shared_tiles_unref(s32 res);
void shared_tiles_load(struct SharedTiles *shared, s32 res);

/* sprres.c */
struct SprData *spr_res_find(s32 id);
struct SprData *spr_res_get(s32 id);
s32 spr_res_frame_count(s32 id, s32 anim);
s32 spr_res_is_shared(s32 id);
s32 spr_res_is_compressed(s32 id);
void spr_res_load(s32 id);
s32 spr_shape_find(s16 w, s16 h);
struct SprAnim *spr_data_anim(struct SprData *data, s32 anim);
struct SprFrame *spr_anim_frame_ptr(struct SprAnim *anim, s32 frame);

/* sprite.c */
s32 spr_index(struct Sprite *spr);
s32 spr_frame_tile(struct Sprite *spr);
void spr_system_init(s32 count);
void spr_default_priority_init(void);
void spr_pool_push(struct Sprite *spr);
void spr_pool_init(void);
struct Sprite *spr_pool_pop(void);
void spr_set_pos_flags_p(struct Sprite *spr, s32 x, s32 y, u32 flags);
void spr_list_insert_after(struct Sprite *spr, struct Sprite *at);
void spr_list_insert_before(struct Sprite *spr, struct Sprite *at);
void spr_list_remove(struct Sprite *spr);
void spr_list_sort(struct Sprite *spr, u16 oldLayer);
void spr_set_scale_p(struct Sprite *spr, s32 sx, s32 sy, s32 angle);
void spr_update_palette(struct Sprite *spr);
void spr_free_p(struct Sprite *spr);
struct Sprite *spr_create_custom_p(struct SprData *data);
struct Sprite *spr_create_p(s16 res, s32 palette);
struct Sprite *spr_create_ptr(s16 res);
void spr_set_layer_p(struct Sprite *spr, s32 layer, s32 priority);
void spr_set_anim_p(struct Sprite *spr, s32 anim, s32 frame);
void spr_set_frame_p(struct Sprite *spr, s32 frame);
void spr_set_palette_p(struct Sprite *spr, s32 palette);

#endif
