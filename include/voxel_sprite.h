#ifndef VOXEL_SPRITE_H
#define VOXEL_SPRITE_H

#include "types.h"
#include "voxel_heap.h"
#include "voxel_asset.h"

/* One OBJ of a frame */
struct SpritePart {
    s8 x;
    s8 y;
    u8 tileCount;
    u8 shape;                   /* index in gObjShapeWidths / gObjShapeHeights */
};

struct SpriteFrame {
    u16 tiles;                  /* offset from the animation */
    u16 pieces;                 /* offset from the animation */
    u16 pieceCount;
    u16 tileSize;
};

struct SpriteAnim {
    u8 frameCount;
    u8 waveAngle;               /* of a text that waves */
    u16 tileCount;
    struct SpriteFrame frames[1];
};

/* Sprite resource */
struct SpriteRes {
    u16 palette;
    u8 animCount;
    u8 unk3;
    u16 tileCount;
    u16 unk6;
    u32 anims[1];               /* offsets from the resource */
};

#define SPRITE_RES_TOTAL 0x10F

#define SPR_ANIM(data, n) ((struct SpriteAnim *)((u8 *)(data) + (data)->anims[n]))

struct OamEntry {
    u32 attr01;
    u16 attr2;
    u16 affine;
};

#define SPRF_BLINK_MASK 0x38
#define SPRF_HIDDEN 0x40
#define SPRF_BG_RELATIVE 0x80   /* position in the background instead of on the screen */
#define SPRF_BACKWARDS 0x100   /* sprite_anim_pingpong */
#define SPRF_OWN_DATA 0x200     /* the resource is freed with the sprite */
#define SPRF_SHARED 0x800       /* tiles in gSharedTiles */
#define SPRF_TILES_RAW 0x1000
#define SPRF_DELETE 0x2000      /* freed by the next spr_draw_all */
#define SPRF_REDRAW 0x4000
#define SPRF_NEW_TILES 0x8000
#define SPRF_SHARED_TILES 0x10000
#define SPRF_NO_TILES 0x400000  /* the tiles are not its own */
#define SPRF_MULTI 0x200000     /* shared tiles of more than one frame */
#define SPRF_AFFINE 0x80000
#define SPRF_DOUBLE_SIZE 0x100000

struct Sprite {
    struct SpriteRes *data;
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

struct SpriteGfx {
    s16 id;                     /* -1: free slot */
    struct SpriteRes *data;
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

extern struct Sprite *gSprites;
extern struct Sprite *gSpriteDrawList;
extern struct Sprite *gSpriteFreeList;
extern s16 gSpriteCount;
extern u32 gSpritesInUse;
extern struct SpriteGfx *gSpriteGfxList;
extern s32 gSpriteGfxCount;
extern struct SharedTiles *gSharedTiles;
extern s32 gSharedTilesCount;
extern u32 *gOamShadow;
extern u32 *gOamWritePtr;
extern u32 *gOamShadowEnd;
extern struct TileDma *gTileDmaList;
extern s32 gTileDmaCount;
extern u32 gObjTileMap[32];
extern u8 gObjTileBitmapMode;
extern s32 gObjPriority;
extern u8 gSpriteSharedFlags[SPRITE_RES_TOTAL];
extern s16 gPalObjIds[16];
extern u8 gPalObjRefs[16];
extern u8 gPalObjFlags[16];
extern u8 gSpriteFlicker;
extern u8 gOamAffineCount;
extern const s8 gObjShapeWidthsInit[12];
extern const s8 gObjShapeHeightsInit[12];

/* palettes */
extern s32 pal_obj_ref(s32 id);
extern void pal_obj_unref(s32 slot);
extern void pal_nofade_clear_all(void);

void oam_shadow_flush(void);
s32 oam_affine_alloc(s16 pa, s16 pb, s16 pc, s16 pd);
void tile_dma_queue(const void *src, s32 tile, s32 size, s32 flags);
void sprite_queue_tiles(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame);
void sprite_oam_plain(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame, u16 attr0, u16 attr2);
void sprite_oam_scaled(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame, u16 attr0, u16 attr2);
void sprite_oam_rotated(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame, u16 attr0, u16 attr2);

void objtile_map_clear(void);
void objtile_mark(s32 first, s32 count, s32 used);
void objtile_free(s32 first, s32 count);
s32 objtile_alloc_low(s32 count);
s32 objtile_alloc_high(s32 count);
s32 objtile_alloc(s32 count);
void objtile_compact(void);
s32 shared_tiles_get_tile(s32 res);
s32 shared_tiles_find(s32 res);
void shared_tiles_unref(s32 res);
void shared_tiles_load(struct SharedTiles *shared, s32 res);

struct SpriteRes *sprite_gfx_get(s32 id);
struct SpriteRes *sprite_res_get(s32 id);
s32 sprite_res_frame_count(s32 id, s32 anim);
s32 spr_res_is_shared(s32 id);
s32 sprite_gfx_is_compressed(s32 id);
void sprite_gfx_load(s32 id);
s32 obj_shape_from_size(s16 w, s16 h);
struct SpriteAnim *sprite_res_anim_ptr(struct SpriteRes *data, s32 anim);
struct SpriteFrame *sprite_anim_frame_ptr(struct SpriteAnim *anim, s32 frame);

s32 sprite_index(struct Sprite *spr);
s32 sprite_get_tile_p(struct Sprite *spr);
void sprite_system_init(s32 count);
void sprite_priority_default_init(void);
void shared_tiles_init(void);
void sprite_gfx_list_init(void);
struct Sprite *sprite_create_no_tiles_p(s16 res, s32 tile);
void sprite_pool_push(struct Sprite *spr);
void sprite_pool_init(void);
struct Sprite *sprite_pool_pop(void);
void sprite_set_pos_flags_p(struct Sprite *spr, s32 x, s32 y, u32 flags);
void sprite_list_insert_after(struct Sprite *spr, struct Sprite *at);
void sprite_list_insert_before(struct Sprite *spr, struct Sprite *at);
void sprite_list_remove(struct Sprite *spr);
void sprite_list_sort(struct Sprite *spr, u16 oldLayer);
void sprite_set_scale_p(struct Sprite *spr, s32 sx, s32 sy, s32 angle);
void sprite_update_palette(struct Sprite *spr);
void sprite_free_p(struct Sprite *spr);
struct Sprite *sprite_create_custom_p(struct SpriteRes *data);
struct Sprite *sprite_create_p(s16 res, s32 palette);
struct Sprite *sprite_create_ptr(s16 res);
void sprite_set_layer_p(struct Sprite *spr, s32 layer, s32 priority);
void sprite_set_anim_p(struct Sprite *spr, s32 anim, s32 frame);
void sprite_set_frame_p(struct Sprite *spr, s32 frame);
void sprite_set_palette_p(struct Sprite *spr, s32 palette);

/* sprites by number */
void sprite_draw_at(s32 id, s32 x, s32 y, u32 flags);
void sprite_destroy(s32 id);
s32 sprite_create_custom(struct SpriteRes *data);
s32 sprite_create_sized(s16 res, s32 palette);
s32 sprite_create(s16 res);
void sprite_set_layer(s32 id, s32 layer, s32 priority);
void sprite_set_anim(s32 id, s32 anim, s32 frame);
s32 sprite_anim_once(s32 id, s32 speed);
void sprite_step_anim(s32 id, s32 speed);
void sprite_anim_pingpong(s32 id, s32 speed);

struct SpriteRes *sprite_res_build(s32 pieces, u8 flags);
s32 tiles_for_size(s32 w, s32 h);
void sprite_part_set(struct SpritePart *piece, s32 x, s32 y, s16 w, s16 h);
struct SpritePart *sprite_frame_parts_ptr(struct SpriteAnim *anim, struct SpriteFrame *frame);

#endif
