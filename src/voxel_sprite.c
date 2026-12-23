/* Sprites: pool, draw list, creation, animation, OAM and OBJ tiles */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_system.h"
#include "voxel_sprite.h"
#include "voxel_camera.h"

extern struct VoxelBgSystem *gBgSystem;

#define DMA_COPY32 0x84000000
#define OBJ_TILE(n) ((void *)(OBJ_VRAM + (n) * 32))
#define SPRITE_MAX 64
#define SHARED_TILES_MAX 10
#define SPRITE_GFX_MAX 40

extern s8 gObjShapeWidths[12];      /* copies in RAM */
extern s8 gObjShapeHeights[12];
extern void (*gOamScaledFunc)(struct Sprite *spr, struct SpritePart *part, u32 attr01, u16 attr2, s32 x, s32 y, s32 count);
extern const u16 gSpriteScaleReciprocals[];
extern const s16 gSinTable256[];
extern u8 sprite_draw_affine_tiles[];
extern u8 gOamScaledCodeEnd[];

extern s16 gRaceLevel;

extern s32 level_is_playable(s32 level);
extern s32 vcount_line_phase(s32 y);
extern void hud_tile_queue_add(const void *src, s32 tile, s32 size, s32 phase);
extern void LZ77UnCompVram(const void *src, void *dst);
extern void RLUnCompVram(const void *src, void *dst);

__inline__ void sprite_screen_pos(struct Sprite *spr, s32 *x, s32 *y)
{
    if (spr->flags & SPRF_BG_RELATIVE) {
        *x = (spr->x >> 8) - gBgSystem->screenX;
        *y = (spr->y >> 8) - gBgSystem->screenY;
    } else {
        *x = spr->x;
        *y = spr->y;
    }
}

void sprite_priority_default_init(void)
{
    gObjPriority = 1;
    if (level_is_playable(gRaceLevel))
        gObjPriority = 0;
}

void sprite_pool_push(struct Sprite *spr)
{
    spr->next = gSpriteFreeList;
    gSpriteFreeList = spr;
}

void sprite_pool_init(void)
{
    struct Sprite *p;
    u32 n;

    gSpriteFreeList = NULL;
    p = gSprites;
    for (n = gSpriteCount; n--; p++)
        sprite_pool_push(p);
}

s32 sprite_pool_count(void)
{
    s32 n = 0;
    struct Sprite *p = gSpriteFreeList;

    while (p) {
        p = p->next;
        n++;
    }
    return n;
}

struct Sprite *sprite_pool_pop(void)
{
    struct Sprite *p = gSpriteFreeList;

    if (p) {
        gSpriteFreeList = p->next;
        return p;
    }
    return NULL;
}

void sprite_system_reset(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        gPalObjIds[i] = -1;
        gPalObjFlags[i] = 0;
        gPalObjRefs[i] = 0;
    }
    pal_nofade_clear_all();
}

void sprite_set_pos_flags_p(struct Sprite *spr, s32 x, s32 y, u32 flags)
{
    spr->x = x;
    spr->y = y;
    spr->flags &= ~SPRF_DELETE;
    if ((spr->flags ^ flags) & 0xFF)
        spr->flags |= SPRF_REDRAW;
    spr->flags = (spr->flags & ~0xFF) | flags;
}

void sprite_draw_at(s32 id, s32 x, s32 y, u32 flags)
{
    sprite_set_pos_flags_p(&gSprites[id], x, y, flags);
}

void sprite_list_insert_after(struct Sprite *spr, struct Sprite *at)
{
    s32 layer = spr->layer;
    struct Sprite *p;

    do {
        p = at->next;
        if (!p) {
            spr->next = NULL;
            at->next = spr;
            spr->prev = at;
            return;
        }
        at = p;
    } while (layer >= p->layer);
    spr->next = p;
    spr->prev = p->prev;
    p->prev = spr;
    spr->prev->next = spr;
}

void sprite_list_insert_before(struct Sprite *spr, struct Sprite *at)
{
    s32 layer = spr->layer;
    struct Sprite *p;

    do {
        p = at->prev;
        if (!p) {
            spr->prev = NULL;
            at->prev = spr;
            spr->next = at;
            gSpriteDrawList = spr;
            return;
        }
        at = p;
    } while (layer <= p->layer);
    spr->prev = p;
    spr->next = p->next;
    p->next = spr;
    spr->next->prev = spr;
}

void sprite_list_remove(struct Sprite *spr)
{
    if (spr->prev)
        spr->prev->next = spr->next;
    if (spr->next)
        spr->next->prev = spr->prev;
    if (gSpriteDrawList == spr)
        gSpriteDrawList = spr->next;
    spr->prev = NULL;
    spr->next = NULL;
}

void sprite_set_scale_p(struct Sprite *spr, s32 sx, s32 sy, s32 angle)
{
    if (spr->scaleX != sx || spr->scaleY != sy || spr->angle != angle) {
        spr->flags |= SPRF_REDRAW;
        spr->scaleX = sx;
        spr->scaleY = sy;
        spr->angle = angle;
    }
}

void sprite_set_scale(s32 id, s32 sx, s32 sy, s32 angle)
{
    sprite_set_scale_p(&gSprites[id], sx, sy, angle);
}

void sprite_update_palette(struct Sprite *spr)
{
    s8 slot = spr->palSlot;
    s32 old, slotNew;

    if (spr->newPalette != gPalObjIds[slot]) {
        old = gPalObjIds[slot];
        pal_obj_unref(slot);
        slotNew = pal_obj_ref(spr->newPalette);
        if (slotNew == -1) {
            pal_obj_ref(old);
            return;
        }
        spr->palSlot = slotNew;
        spr->newPalette = -1;
    } else {
        spr->newPalette = -1;
    }
}

s32 sprite_get_frame_count(s32 id)
{
    struct Sprite *spr = &gSprites[id];
    struct SpriteRes *data = sprite_res_get(spr->res);
    struct SpriteAnim *anim = SPR_ANIM(data, spr->anim);

    return anim->frameCount;
}

void sprite_free_p(struct Sprite *spr)
{
    if (spr->res != -1) {
        gSpritesInUse--;
        if (spr->flags & SPRF_SHARED)
            shared_tiles_unref(spr->res);
        pal_obj_unref(spr->palSlot);
        if (spr->tile != -1 && !(spr->flags & (SPRF_SHARED_TILES | SPRF_SHARED)))
            objtile_free(spr->tile, spr->data->tileCount);
        if (spr->flags & SPRF_OWN_DATA)
            heap_free(spr->data);
        sprite_list_remove(spr);
        sprite_pool_push(spr);
        spr->data = NULL;
        spr->res = -1;
        spr->oam = NULL;
    }
}

void sprite_free_compressed(void)
{
    struct Sprite *spr = gSprites;
    s32 i;

    for (i = 0; i < gSpriteCount; i++) {
        if (spr->res != -1 && sprite_gfx_is_compressed(spr->res))
            sprite_free_p(spr);
        spr++;
    }
    for (i = 0; i < 40; i++) {
        if (gSpriteGfxList[i].id != -1) {
            if (gSpriteGfxList[i].data)
                heap_free(gSpriteGfxList[i].data);
            gSpriteGfxList[i].id = -1;
            gSpriteGfxCount--;
        }
    }
}

void sprite_destroy(s32 id)
{
    if (id >= 0 && id < SPRITE_MAX)
        sprite_free_p(&gSprites[id]);
}

void sprite_free_byte(s8 *id)
{
    if (*id != -1) {
        sprite_free_p(&gSprites[*id]);
        *id = -1;
    }
}

void sprite_free_all(void)
{
    struct Sprite *spr = gSprites;
    s32 i;

    for (i = 0; i < gSpriteCount; i++) {
        if (spr->res != -1)
            sprite_free_p(spr);
        spr++;
    }
}

struct Sprite *sprite_create_custom_p(struct SpriteRes *data)
{
    struct Sprite *spr = sprite_pool_pop();
    s32 tile;

    if (spr == NULL)
        return NULL;
    spr->res = -1;
    spr->tile = -1;
    tile = objtile_alloc(data->tileCount);
    if (tile == -1) {
        sprite_pool_push(spr);
        return NULL;
    }
    spr->tile = tile;
    spr->palSlot = pal_obj_ref(data->palette);
    if (spr->palSlot == -1) {
        objtile_free(spr->tile, data->tileCount);
        sprite_pool_push(spr);
        return NULL;
    }
    spr->res = 0;
    spr->data = data;
    spr->x = 80;
    spr->y = 80;
    spr->newPalette = -1;
    spr->anim = 0;
    spr->frame = 0;
    spr->flags = SPRF_REDRAW | SPRF_NEW_TILES | SPRF_OWN_DATA;
    spr->angle = 0;
    spr->scaleX = 0x100;
    spr->scaleY = 0x100;
    spr->layer = -1;
    spr->priority = gObjPriority;
    spr->prev = NULL;
    spr->next = NULL;
    gSpritesInUse++;
    return spr;
}

s32 sprite_create_custom(struct SpriteRes *data)
{
    struct Sprite *spr = sprite_create_custom_p(data);

    if (!spr)
        return -1;
    return sprite_index(spr);
}

s32 sprite_create_sized(s16 res, s32 palette)
{
    struct Sprite *spr = sprite_create_p(res, palette);

    if (!spr)
        return -1;
    return sprite_index(spr);
}

s32 sprite_create(s16 res)
{
    struct Sprite *spr = sprite_create_p(res, -1);

    if (!spr)
        return -1;
    return sprite_index(spr);
}

struct Sprite *sprite_create_ptr(s16 res)
{
    return sprite_create_p(res, -1);
}

void sprite_set_layer_p(struct Sprite *spr, s32 layer, s32 priority)
{
    s32 old;

    if (spr->priority != priority) {
        spr->flags |= SPRF_REDRAW;
        spr->priority = priority;
    }
    old = spr->layer;
    if (old != layer) {
        spr->layer = layer;
        sprite_list_sort(spr, old);
    }
}

void sprite_set_layer(s32 id, s32 layer, s32 priority)
{
    sprite_set_layer_p(&gSprites[id], layer, priority);
}

void sprite_set_anim_p(struct Sprite *spr, s32 anim, s32 frame)
{
    if (spr->frame >> 8 != frame >> 8 || spr->anim != anim)
        spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
    spr->anim = anim;
    spr->frame = frame;
}

void sprite_set_anim(s32 id, s32 anim, s32 frame)
{
    sprite_set_anim_p(&gSprites[id], anim, frame);
}

void sprite_set_frame_p(struct Sprite *spr, s32 frame)
{
    if (spr->frame >> 8 != frame >> 8)
        spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
    spr->frame = frame;
}

void sprite_set_frame(s32 id, s32 frame)
{
    sprite_set_frame_p(&gSprites[id], frame);
}

void sprite_set_palette_p(struct Sprite *spr, s32 palette)
{
    if (palette == -1)
        return;
    if (spr->palSlot == -1) {
        spr->flags |= SPRF_REDRAW;
        spr->newPalette = palette;
    } else if (palette != gPalObjIds[spr->palSlot]) {
        spr->flags |= SPRF_REDRAW;
        spr->newPalette = palette;
    }
}

void sprite_set_palette(s32 id, s32 palette)
{
    sprite_set_palette_p(&gSprites[id], palette);
}

/* First OBJ tile of the current frame */
s32 sprite_get_tile_p(struct Sprite *spr)
{
    s32 tile;

    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SpriteFrame *frame = &anim->frames[n];
            u8 *base = (u8 *)anim + anim->frames[0].tiles;
            u8 *p;

            if (spr->flags & SPRF_TILES_RAW) {
                s32 i;

                p = base;
                for (i = 0; i < n; i++) {
                    u32 *src = (u32 *)((u8 *)anim + anim->frames[i].tiles);

                    p += *src >> 8;
                }
            } else {
                p = (u8 *)anim + frame->tiles;
            }
            tile += (u32)(p - base) / 32;
        }
    } else {
        tile = spr->tile;
    }
    return tile;
}

/* Allocates everything of the sprite system; the scaled drawing runs from RAM */
void sprite_system_init(s32 count)
{
    s32 i;
    s32 size;

    sprite_priority_default_init();
    gSpriteCount = count;
    gSprites = heap_alloc(gSpriteCount * sizeof(struct Sprite), MEM_IWRAM);
    gSpriteDrawList = NULL;
    for (i = 0; i < 12; i++) {
        gObjShapeWidths[i] = gObjShapeWidthsInit[i];
        gObjShapeHeights[i] = gObjShapeHeightsInit[i];
    }
    for (i = 0; i < gSpriteCount; i++) {
        gSprites[i].res = -1;
        gSprites[i].data = NULL;
    }
    for (i = 0; i < SPRITE_RES_TOTAL; i++)
        gSpriteSharedFlags[i] = 0;
    gTileDmaCount = 0;
    gTileDmaList = heap_alloc(64 * sizeof(struct TileDma), 0);
    gOamShadow = heap_alloc(128 * sizeof(struct OamEntry), MEM_IWRAM);
    gOamWritePtr = gOamShadow;
    gOamShadowEnd = gOamShadow + 128 * 2;
    size = gOamScaledCodeEnd - sprite_draw_affine_tiles;
    gOamScaledFunc = heap_alloc(size, MEM_IWRAM);
    if (gOamScaledFunc)
        CpuSet(sprite_draw_affine_tiles, gOamScaledFunc, ((size / 4) & 0x1FFFFF) | CPU_32BIT);
    oam_shadow_flush();
    gSpritesInUse = 0;
    objtile_map_clear();
    sprite_gfx_list_init();
    shared_tiles_init();
    sprite_pool_init();
}

s32 sprite_anim_once(s32 id, s32 speed)
{
    struct Sprite *spr = &gSprites[id];
    s32 old = spr->frame >> 8;
    struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;
    s32 ended = 0;

    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= count << 8) {
                spr->frame = (count - 1) << 8;
                ended = 1;
            }
        } else if (spr->frame < 0) {
            spr->frame = 0;
            ended = 1;
        }
    }
    if (old != spr->frame >> 8) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
    return ended;
}

s32 sprite_anim_once_range(s32 id, s32 speed, s32 first, s32 last)
{
    struct Sprite *spr = &gSprites[id];
    s32 old = spr->frame >> 8;
    struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;
    s32 ended;

    last++;
    ended = 0;
    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= last << 8) {
                spr->frame = (last - 1) << 8;
                ended = 1;
            }
        } else if (spr->frame < first << 8) {
            spr->frame = first << 8;
            ended = 1;
        }
    }
    if (old != spr->frame >> 8) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
    return ended;
}

void sprite_step_anim(s32 id, s32 speed)
{
    struct Sprite *spr = &gSprites[id];
    s32 old = spr->frame >> 8;
    struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            while (spr->frame >= count << 8)
                spr->frame -= count << 8;
        } else {
            while (spr->frame < 0)
                spr->frame += count << 8;
        }
    }
    if (old != spr->frame >> 8) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

void sprite_anim_loop_range(s32 id, s32 speed, s32 first, s32 last)
{
    struct Sprite *spr = &gSprites[id];
    s32 old = spr->frame >> 8;
    struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            while (spr->frame >> 8 > last)
                spr->frame -= (last - first + 1) << 8;
        } else {
            while (spr->frame >> 8 > first)
                spr->frame += (last - first + 1) << 8;
        }
    }
    if (old != spr->frame >> 8) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

void sprite_anim_pingpong(s32 id, s32 speed)
{
    struct Sprite *spr = &gSprites[id];
    s32 old = spr->frame >> 8;
    struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (spr->flags & SPRF_BACKWARDS)
        speed = -speed;
    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= count << 8) {
                spr->frame = ((count - 1) << 8) - speed;
                spr->flags ^= SPRF_BACKWARDS;
            }
        } else if (spr->frame < 0) {
            spr->frame = 0x100 - speed;
            spr->flags ^= SPRF_BACKWARDS;
        }
    }
    if (old != spr->frame >> 8) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

void sprite_anim_pingpong_range(s32 id, s32 speed, s32 first, s32 last)
{
    struct Sprite *spr = &gSprites[id];
    s32 old = spr->frame >> 8;
    struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (spr->flags & SPRF_BACKWARDS)
        speed = -speed;
    last++;
    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= last << 8) {
                spr->frame = ((last - 1) << 8) - speed;
                spr->flags ^= SPRF_BACKWARDS;
            }
        } else if (spr->frame < first << 8) {
            spr->frame = ((first + 1) << 8) - speed;
            spr->flags ^= SPRF_BACKWARDS;
        }
    }
    if (old != spr->frame >> 8) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

struct Sprite *sprite_ptr(s32 id)
{
    return &gSprites[id];
}

s32 sprite_index(struct Sprite *spr)
{
    return (u32)((u8 *)spr - (u8 *)gSprites) / sizeof(struct Sprite);
}

void oam_add_entry(u16 attr0, u16 attr1, u16 attr2)
{
    u32 *p = gOamWritePtr;

    p[0] = attr0 | attr1 << 16;
    *(u16 *)&p[1] = attr2;
    gOamWritePtr += 2;
}

struct SpriteRes *sprite_gfx_get(s32 id)
{
    s32 i;

    for (i = 0; i < 40; i++)
        if (gSpriteGfxList[i].id == id)
            return gSpriteGfxList[i].data;
    return 0;
}

/* Compressed resources must have been loaded, the others stay in the ROM */
struct SpriteRes *sprite_res_get(s32 id)
{
    u8 *p = (u8 *)asset_get_ptr(ASSET_SPRITE, id);
    u32 type = *p >> 4;

    if (type == 1 || type == 2 || type == 3 || type == 5 || type == 6)
        return sprite_gfx_get(id);
    return (struct SpriteRes *)(p + 4);
}

void *sprite_res_frame_tiles(s32 id, s32 anim, s32 frame)
{
    struct SpriteRes *data = (struct SpriteRes *)((u8 *)asset_get_ptr(ASSET_SPRITE, id) + 4);
    struct SpriteAnim *a = SPR_ANIM(data, anim);

    return (void *)(a->frames[frame].tiles + (u32)a);
}

s32 sprite_res_frame_count(s32 id, s32 anim)
{
    struct SpriteRes *data = sprite_res_get(id);
    struct SpriteAnim *a = SPR_ANIM(data, anim);

    return a->frameCount;
}

s32 sprite_res_anim_count(s32 id)
{
    return sprite_res_get(id)->animCount;
}

void sprite_res_set_shared(s32 id)
{
    gSpriteSharedFlags[id] |= 1;
}

s32 sprite_gfx_is_loaded(s32 id)
{
    s32 n = 0;
    s32 i = 0;

    while (n < gSpriteGfxCount) {
        if (gSpriteGfxList[i].id != -1) {
            if (gSpriteGfxList[i].id == id)
                return 1;
            n++;
        }
        i++;
    }
    return 0;
}

void sprite_gfx_load(s32 id)
{
    s32 i;
    u32 size;

    for (i = 0; gSpriteGfxList[i].id != -1; i++)
        if (gSpriteGfxList[i].id == id)
            return;
    gSpriteGfxList[i].id = id;
    gSpriteGfxList[i].data = asset_load(1, id, 0, &size);
    gSpriteGfxCount++;
}

void sprite_gfx_unload(s32 id)
{
    s32 i;

    for (i = 0; i < 40; i++) {
        if (gSpriteGfxList[i].id == id) {
            if (gSpriteGfxList[i].data)
                heap_free(gSpriteGfxList[i].data);
            gSpriteGfxList[i].id = -1;
            gSpriteGfxCount--;
            break;
        }
    }
}

/* Resource with one empty frame: header, animation, pieces */
struct SpriteRes *sprite_res_build(s32 pieces, u8 flags)
{
    struct SpriteRes *data = heap_alloc(pieces * 4 + 0x20, flags);
    struct SpriteAnim *anim;

    data->animCount = 1;
    data->tileCount = 0;
    data->anims[0] = 0xC;
    anim = SPR_ANIM(data, 0);
    anim->frameCount = 1;
    anim->tileCount = -1;
    anim->frames[0].pieces = 0x14;
    anim->frames[0].pieceCount = pieces;
    anim->frames[0].tileSize = 0;
    anim->frames[1].pieces = pieces * 4 + 0x14;
    return data;
}

s32 obj_shape_from_size(s16 w, s16 h)
{
    s32 i;

    for (i = 0; i < 12; i++)
        if (w == gObjShapeWidthsInit[i] && h == gObjShapeHeightsInit[i])
            return i;
    return -1;
}

s32 tiles_for_size(s32 w, s32 h)
{
    return w * h / 64;
}

void sprite_part_set(struct SpritePart *piece, s32 x, s32 y, s16 w, s16 h)
{
    piece->x = x;
    piece->y = y;
    piece->shape = obj_shape_from_size(w, h);
    piece->tileCount = w * h / 64;
}

s32 sprite_frame_part_count(struct SpriteFrame *frame)
{
    return frame->pieceCount;
}

struct SpritePart *sprite_frame_parts_ptr(struct SpriteAnim *anim, struct SpriteFrame *frame)
{
    return (struct SpritePart *)((u8 *)anim + frame->pieces);
}

struct SpriteAnim *sprite_res_anim_ptr(struct SpriteRes *data, s32 anim)
{
    return SPR_ANIM(data, anim);
}

struct SpriteFrame *sprite_anim_frame_ptr(struct SpriteAnim *anim, s32 frame)
{
    return &anim->frames[frame];
}

s32 shared_tiles_get_tile(s32 res)
{
    s32 i;

    for (i = 0; i < 10; i++)
        if (gSharedTiles[i].res == res)
            return gSharedTiles[i].tile;
    return -1;
}

void shared_tiles_unref(s32 res)
{
    struct SharedTiles *p = &gSharedTiles[shared_tiles_find(res)];

    if (p && --p->refs == 0) {
        objtile_free(p->tile, p->count);
        p->res = -1;
        p->refs = 0;
        gSharedTilesCount--;
    }
}

/* Large blocks go to the end, so that small ones do not split it */
s32 objtile_alloc(s32 count)
{
    if (count <= 96)
        return objtile_alloc_low(count);
    return objtile_alloc_high(count);
}

/* Hides the entries that are left and starts again */
void oam_shadow_flush(void)
{
    struct OamEntry *p = (struct OamEntry *)gOamWritePtr;

    while (p < (struct OamEntry *)gOamShadowEnd) {
        p->attr01 = 0x200;
        p->attr2 = 0;
        p++;
    }
    gOamAffineCount = 1;
    gOamWritePtr = gOamShadow;
}

s32 oam_affine_alloc(s16 pa, s16 pb, s16 pc, s16 pd)
{
    u16 *p;

    if (gOamAffineCount > 31)
        gOamAffineCount = 31;
    p = (u16 *)((u8 *)gOamShadow + (gOamAffineCount * 32 + 6));
    p[0] = pa;
    p[4] = pb;
    p[8] = pc;
    p[12] = pd;
    gOamAffineCount++;
    return gOamAffineCount - 1;
}

void oam_commit_cpu(void)
{
    s32 i;

    gMemCopyFunc(gOamShadow, (void *)OAM, 0x400);
    for (i = 0; i < gTileDmaCount; i++) {
        const u8 *src = gTileDmaList[i].src;
        s32 tile = gTileDmaList[i].tile;
        s32 size = gTileDmaList[i].size;

        if (gTileDmaList[i].flags & 1) {
            switch ((u32)*src >> 4) {
            case 0:
                gMemCopyFunc(src + 4, OBJ_TILE(tile), size);
                break;
            case 1:
                LZ77UnCompVram(src, OBJ_TILE(tile));
                break;
            case 3:
                RLUnCompVram(src, OBJ_TILE(tile));
                break;
            }
        } else {
            gMemCopyFunc(src, OBJ_TILE(tile), size);
        }
    }
    gTileDmaCount = 0;
}

/* Queues the tiles of a frame */
void sprite_queue_tiles(struct Sprite *spr, struct SpriteAnim *cur, struct SpriteFrame *curFrame)
{
    s32 tile;
    s32 count;
    s32 *src;

    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SpriteAnim *anim = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SpriteFrame *frame = &anim->frames[n];
            u8 *base = (u8 *)anim + anim->frames[0].tiles;
            u8 *p;

            if (spr->flags & SPRF_TILES_RAW) {
                s32 i;

                p = base;
                for (i = 0; i < n; i++) {
                    u32 *head = (u32 *)((u8 *)anim + anim->frames[i].tiles);

                    p += *head >> 8;
                }
            } else {
                p = (u8 *)anim + frame->tiles;
            }
            tile += (u32)(p - base) / 32;
        }
    } else {
        tile = spr->tile;
    }
    src = (s32 *)((u8 *)cur + curFrame->tiles);
    if (spr->flags & SPRF_TILES_RAW) {
        count = *src;
        count >>= 8;
        tile_dma_queue(src, tile, count, 1);
    } else {
        count = curFrame->tileSize;
        if (spr->flags & SPRF_SHARED_TILES)
            hud_tile_queue_add(src, tile, count, vcount_line_phase(spr->y));
        else
            tile_dma_queue(src, tile, count, 0);
    }
}

void shared_tiles_init(void)
{
    s32 i;

    gSharedTiles = heap_alloc(SHARED_TILES_MAX * sizeof(struct SharedTiles), MEM_CLEAR);
    for (i = 0; i < SHARED_TILES_MAX; i++)
        gSharedTiles[i].res = -1;
    gSharedTilesCount = 0;
}

void sprite_gfx_list_init(void)
{
    s32 i;

    gSpriteGfxList = heap_alloc(SPRITE_GFX_MAX * sizeof(struct SpriteGfx), MEM_CLEAR);
    for (i = 0; i < SPRITE_GFX_MAX; i++)
        gSpriteGfxList[i].id = -1;
    gSpriteGfxCount = 0;
}

s32 sprite_create_no_tiles(s16 res, s32 tile)
{
    struct Sprite *spr = sprite_create_no_tiles_p(res, tile);

    if (!spr)
        return -1;
    return sprite_index(spr);
}

/* The compressed sprites are type 1-3, 5 and 6 */
s32 sprite_gfx_is_compressed(s32 id)
{
    switch (*(u8 *)asset_get_ptr(ASSET_SPRITE, id) >> 4) {
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
        return 1;
    case 0:
    case 4:
    default:
        return 0;
    }
}

/* Entry with the tiles of this sprite, loaded if there is none yet */
s32 shared_tiles_ref(s32 res)
{
    struct SharedTiles *p;
    s32 i = shared_tiles_find(res);

    if (i != -1) {
        p = &gSharedTiles[i];
        p->refs++;
        return i;
    }
    i = shared_tiles_find(i);
    p = &gSharedTiles[i];
    shared_tiles_load(p, res);
    if (p->tile == -1)
        return -1;
    p->refs = 1;
    p->res = res;
    gSharedTilesCount++;
    return i;
}

/* Looks for a gap, from the first tile up */
s32 objtile_alloc_low(s32 count)
{
    s32 tile = gObjTileBitmapMode ? 0x200 : 0;
    s32 first = -1;
    s32 left = count;

    while (tile < 0x400 && left != 0) {
        u32 used = gObjTileMap[tile >> 5];
        s32 n;
        u32 mask;
        s32 next;

        if (used == -1) {
            left = count;
            first = -1;
            tile += 32;
            continue;
        }
        n = left;
        if (left > 32) {
            n = 32;
            if ((s32)used < 0) {
                left = count;
                first = -1;
                tile += 32;
                continue;
            }
        }
        mask = (1 << n) - 1;
        if (first != -1) {
            if (!(used & mask)) {
                left -= n;
                tile += 32;
            } else {
                left = count;
                first = -1;
            }
        } else {
            u32 hit = used & mask;

            next = tile + 32;
            while (hit) {
                if (mask & 0x80000000)
                    n--;
                mask <<= 1;
                tile++;
                hit = used & mask;
            }
            if (mask) {
                left -= n;
                first = tile;
            }
            tile = next;
        }
    }
    if (left > 0)
        first = -1;
    if (first != -1)
        objtile_mark(first, count, 1);
    return first;
}

/* palette: -1 for the one of the resource */
struct Sprite *sprite_create_p(s16 res, s32 palette)
{
    struct SpriteRes *data = sprite_res_get(res);
    struct Sprite *spr = sprite_pool_pop();
    s32 shared;

    if (spr == NULL)
        return NULL;
    spr->res = -1;
    spr->tile = -1;
    spr->flags = 0;
    shared = -1;
    if (gSpriteSharedFlags[res] & 1)
        shared = shared_tiles_ref(res);
    if (shared != -1) {
        spr->flags |= SPRF_NO_TILES | SPRF_SHARED;
        if (data->animCount > 1 || SPR_ANIM(data, 0)->frameCount > 1)
            spr->flags |= SPRF_MULTI;
        spr->sharedIndex = shared;
        if (palette == -1)
            palette = data->palette;
        spr->palSlot = pal_obj_ref(palette);
        if (spr->palSlot == -1) {
            sprite_pool_push(spr);
            return NULL;
        }
    } else {
        s32 tile = objtile_alloc(data->tileCount);

        if (tile == -1) {
            objtile_compact();
            tile = objtile_alloc(data->tileCount);
            if (tile == -1) {
                sprite_pool_push(spr);
                return NULL;
            }
        }
        spr->tile = tile;
        spr->sharedIndex = -1;
        if (palette == -1)
            palette = data->palette;
        spr->palSlot = pal_obj_ref(palette);
        if (spr->palSlot == -1) {
            objtile_free(spr->tile, data->tileCount);
            sprite_pool_push(spr);
            return NULL;
        }
    }
    if (*(u8 *)asset_get_ptr(ASSET_SPRITE, res) >> 4 == 4)
        spr->flags |= SPRF_TILES_RAW;
    spr->res = res;
    spr->data = data;
    spr->x = 80;
    spr->y = 80;
    spr->newPalette = -1;
    spr->anim = 0;
    spr->frame = 0;
    spr->flags |= SPRF_REDRAW;
    spr->flags |= SPRF_NEW_TILES;
    spr->angle = 0;
    spr->scaleX = 0x100;
    spr->scaleY = 0x100;
    spr->layer = -1;
    spr->priority = gObjPriority;
    spr->oam = NULL;
    spr->prev = NULL;
    spr->next = NULL;
    gSpritesInUse++;
    return spr;
}

/* Makes a sprite that shows tiles loaded by someone else; NULL if there is no free sprite or palette */
struct Sprite *sprite_create_no_tiles_p(s16 res, s32 tile)
{
    struct SpriteRes *data = sprite_res_get(res);
    struct Sprite *spr = sprite_pool_pop();

    if (spr == NULL)
        return NULL;
    spr->res = -1;
    spr->flags = 0;
    spr->tile = tile;
    spr->palSlot = pal_obj_ref(data->palette);
    if (spr->palSlot == -1) {
        objtile_free(spr->tile, data->tileCount);
        sprite_pool_push(spr);
        return NULL;
    }
    spr->res = res;
    spr->data = data;
    spr->x = 80;
    spr->y = 80;
    spr->newPalette = -1;
    spr->anim = 0;
    spr->frame = 0;
    spr->flags |= SPRF_REDRAW;
    spr->flags |= SPRF_NEW_TILES;
    spr->flags |= SPRF_NO_TILES | SPRF_SHARED_TILES;
    spr->angle = 0;
    spr->scaleX = 0x100;
    spr->scaleY = 0x100;
    spr->layer = -1;
    spr->priority = gObjPriority;
    spr->oam = NULL;
    spr->prev = NULL;
    spr->next = NULL;
    gSpritesInUse++;
    return spr;
}

s32 sprite_shared_frame_tile(s32 res, s32 anim, s32 frame)
{
    struct SpriteRes *data = sprite_res_get(res);
    s32 tile = shared_tiles_get_tile(res);
    struct SpriteAnim *a = sprite_res_anim_ptr(data, anim);
    struct SpriteFrame *f = sprite_anim_frame_ptr(a, frame);

    return tile + (u32)(-a->frames[0].tiles + f->tiles) / 32;
}

void oam_dma_commit(void)
{
    s32 i;

    REG_DMA3->src = gOamShadow;
    REG_DMA3->dst = (void *)OAM;
    REG_DMA3->cnt = DMA_COPY32 | 0x400 / 4;
    REG_DMA3->cnt;
    for (i = 0; i < gTileDmaCount; i++) {
        const u8 *src = gTileDmaList[i].src;
        s32 tile = gTileDmaList[i].tile;
        s32 size = gTileDmaList[i].size;

        if (gTileDmaList[i].flags & 1) {
            u8 kind = *src;

            switch ((u32)kind >> 4) {
            case 0:
                REG_DMA3->src = src + 4;
                REG_DMA3->dst = OBJ_TILE(tile);
                REG_DMA3->cnt = DMA_COPY32 | size / 4;
                REG_DMA3->cnt;
                break;
            case 1:
                LZ77UnCompVram(src, OBJ_TILE(tile));
                break;
            case 3:
                RLUnCompVram(src, OBJ_TILE(tile));
                break;
            }
        } else {
            REG_DMA3->src = src;
            REG_DMA3->dst = OBJ_TILE(tile);
            REG_DMA3->cnt = DMA_COPY32 | size / 4;
            REG_DMA3->cnt;
        }
    }
    gTileDmaCount = 0;
}

/* Moves the sprite to its place in the draw list after a change of the layer */
void sprite_list_sort(struct Sprite *spr, u16 oldLayer)
{
    struct Sprite *first = gSpriteDrawList;

    if (!first) {
        spr->prev = NULL;
        spr->next = NULL;
        gSpriteDrawList = spr;
    } else {
        struct Sprite *prev = spr->prev;
        struct Sprite *next, *at;

        if (!prev && !spr->next) {
            if (spr != first) {
                if (spr->layer >= first->layer)
                    sprite_list_insert_after(spr, first);
                else
                    sprite_list_insert_before(spr, first);
            }
        } else if (spr->layer < oldLayer) {
            if (prev && prev->layer > spr->layer) {
                at = prev;
                sprite_list_remove(spr);
                sprite_list_insert_before(spr, at);
            }
        } else {
            next = spr->next;
            if (next && next->layer < spr->layer) {
                at = next;
                sprite_list_remove(spr);
                sprite_list_insert_after(spr, at);
            }
        }
    }
}

/* Allocates and queues the tiles of all animations */
void shared_tiles_load(struct SharedTiles *shared, s32 id)
{
    u8 *p = (u8 *)asset_get_ptr(ASSET_SPRITE, id);
    u32 type = *p >> 4;
    struct SpriteRes *res;
    struct SpriteAnim *anim;
    s32 i, j, n, size, count, tile;

    if (type == 1 || type == 2 || type == 3 || type == 5 || type == 6)
    {
        struct SpriteGfx *gfx = gSpriteGfxList;

        for (;; gfx++) {
            if (gfx->id == id)
                break;
        }
        res = gfx->data;
    }
    else
        res = (struct SpriteRes *)(p + 4);
    count = 0;
    for (i = 0; i < res->animCount; i++) {
        anim = SPR_ANIM(res, i);
        count += anim->tileCount;
    }
    shared->count = count;
    shared->tile = objtile_alloc(shared->count);
    if (shared->tile == -1)
        return;
    if (type == 4) {
        tile = shared->tile;
        for (i = 0; i < res->animCount; i++) {
            anim = SPR_ANIM(res, i);
            for (j = 0; j < anim->frameCount; j++) {
                u32 *src = (u32 *)(anim->frames[j].tiles + (u32)anim);
                s32 comp;

                size = *src >> 8;
                comp = (*src & 0xFF) >> 4;
                tile_dma_queue(src, tile, size * 32, comp);
                tile += size / 32;
            }
        }
    } else {
        s32 tile = shared->tile;

        for (i = 0; i < res->animCount; i++) {
            anim = SPR_ANIM(res, i);
            n = anim->tileCount;
            tile_dma_queue((void *)(anim->frames[0].tiles + (u32)anim), tile, n * 32, 0);
            tile += n;
        }
    }
}

/* Hides the OAM entries of blinking sprites by an 8-frame counter */
void sprite_flicker_update(void)
{
    struct Sprite *spr;
    u32 hide;
    u16 *oam;
    struct Sprite *next;
    u32 flags, blink, on;
    u32 n;
    u32 attr;

    hide = gSpriteFlicker & 1 ? 0x10 : 8;
    if (gSpriteFlicker & 4)
        hide = 0x20;
    gSpriteFlicker++;
    for (spr = gSpriteDrawList; spr; spr = next) {
        flags = spr->flags;
        blink = flags & SPRF_BLINK_MASK;
        n = flags;
        next = spr->next;
        if (blink) {
            n &= hide;
            if (n) {
                oam = spr->oam;
                if (oam) {
                    for (n = spr->oamCount; n--; oam += 4) {
                        attr = *oam & ~0x300;
                        attr |= 0x200;
                        *oam = attr;
                    }
                }
            } else {
                oam = spr->oam;
                if (oam) {
                    for (n = spr->oamCount; n--; oam += 4) {
                        attr = *oam & ~0x300;
                        if (flags & SPRF_AFFINE)
                            attr |= flags & SPRF_DOUBLE_SIZE ? 0x300 : 0x100;
                        *oam = attr;
                    }
                }
            }
        }
    }
}

/* The OBJs of a sprite that is neither scaled nor turned */
void sprite_oam_plain(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame, u16 attr0, u16 attr2)
{
    struct SpritePart *part = sprite_frame_parts_ptr(anim, frame);
    s32 count = sprite_frame_part_count(frame);
    s32 tile, bothFlips, x, y;
    s32 vFlip;

    if (gOamWritePtr + count * 2 >= gOamShadowEnd)
        return;
    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SpriteAnim *a = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SpriteFrame *f = &a->frames[n];
            u8 *first = (u8 *)a + a->frames[0].tiles;
            u8 *p;
            s32 i;

            if (spr->flags & SPRF_TILES_RAW) {
                p = first;
                for (i = 0; i < n; i++)
                    p += *(u32 *)((u8 *)a + a->frames[i].tiles) >> 8;
            } else {
                p = (u8 *)a + f->tiles;
            }
            tile += (u32)(p - first) >> 5;
        }
    } else {
        tile = spr->tile;
    }
    attr2 += tile;
    sprite_screen_pos(spr, &x, &y);
    spr->oamX = x;
    spr->oamY = y;
    spr->oam = (u16 *)((u32 *)0x07000000 + (gOamWritePtr - gOamShadow));
    spr->oamCount = count;
    bothFlips = 0x3000;
    switch (spr->flags & 3) {
    case 0:
        do {
            u32 attr01;
            s32 attr1;

            x += part->x;
            y += part->y;
            attr01 = (part->shape & 12) << 12 | attr0 | (y & 0xFF);
            attr1 = (part->shape & 3) << 14;
            attr1 |= x & 0x1FF;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 1:
        do {
            u32 attr01;
            s32 attr1;
            u32 mask = 0x1FF;
            s32 px;

            x -= part->x;
            y += part->y;
            px = x - gObjShapeWidths[part->shape];
            attr01 = (part->shape & 12) << 12 | attr0 | (y & 0xFF);
            attr1 = (part->shape & 3) << 14 | 0x1000;
            attr1 |= px & mask;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 2:
        vFlip = 0x2000;
        do {
            u32 attr01;
            u32 attr1;
            u8 py;

            x += part->x;
            y -= part->y;
            py = y - gObjShapeHeights[part->shape];
            attr01 = (part->shape & 12) << 12 | attr0 | py;
            attr1 = (part->shape & 3) << 14;
            attr1 |= vFlip;
            attr1 |= x & 0x1FF;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 3:
        do {
            u32 attr01;
            u32 attr1;
            u16 mask = 0x1FF;
            s16 px;
            u8 py;

            x -= part->x;
            y -= part->y;
            px = x - gObjShapeWidths[part->shape];
            py = y - gObjShapeHeights[part->shape];
            attr01 = (part->shape & 12) << 12 | attr0 | py;
            attr1 = (part->shape & 3) << 14 | bothFlips;
            px &= mask;
            attr1 |= px;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    }
}

void sprite_draw_all(void)
{
    struct Sprite *spr, *next;
    struct SpriteAnim *anim;
    struct SpriteFrame *frame;
    u32 *old, *src;
    s32 i, x, y, dx, dy;
    u16 attr0, attr2;

    *(vu16 *)0x04000000 |= 0x1040;
    for (spr = gSpriteDrawList; spr; spr = next) {
        next = spr->next;
        old = (u32 *)spr->oam;
        if (old == NULL)
        {
            u32 flags = spr->flags;

            flags |= SPRF_REDRAW;
            flags |= SPRF_NEW_TILES;
            spr->flags = flags;
        }
        if (*(u32 *)&spr->scaleX != 0x01000100 || spr->angle)
            spr->flags |= SPRF_REDRAW;
        if (spr->flags & SPRF_BG_RELATIVE) {
            s32 left = gBgSystem->screenX;
            s32 top = gBgSystem->screenY;
            s32 sx = spr->x >> 8;
            s32 sy = spr->y >> 8;

            if (sx <= left - 128 || sx >= left + 368 || sy <= top - 48 || sy >= top + 208)
                spr->flags |= SPRF_HIDDEN;
        }
        if (spr->flags & SPRF_DELETE) {
            sprite_free_p(spr);
        } else if (spr->flags & SPRF_HIDDEN) {
            spr->oam = NULL;
        } else if (!(spr->flags & SPRF_REDRAW)) {
            /* only moves: copies the entries of the last frame */
            if (spr->flags & SPRF_BG_RELATIVE) {
                x = (spr->x >> 8) - gBgSystem->screenX;
                y = (spr->y >> 8) - gBgSystem->screenY;
            } else {
                x = spr->x;
                y = spr->y;
            }
            dx = x - spr->oamX;
            dy = y - spr->oamY;
            spr->oamX = x;
            spr->oamY = y;
            src = old;
            spr->oam = (u16 *)((u32 *)0x07000000 + (gOamWritePtr - gOamShadow));
            if (gOamWritePtr + spr->oamCount * 2 < gOamShadowEnd) {
                if (dx || dy) {
                    for (i = 0; i < spr->oamCount; i++) {
                        s32 attr = *src++;
                        u8 oy = attr;
                        s32 ox = (attr >> 16) & 0x1FF;

                        oy += dy;
                        ox += dx;
                        attr &= 0xFE00FF00;
                        attr |= (ox & 0x1FF) << 16;
                        attr |= oy;
                        *gOamWritePtr++ = attr;
                        attr = *gOamWritePtr & 0xFFFF0000;
                        attr |= *src++ & 0xFFFF;
                        *gOamWritePtr++ = attr;
                    }
                } else {
                    for (i = 0; i < spr->oamCount; i++) {
                        *gOamWritePtr++ = *src++;
                        *gOamWritePtr++ = (*gOamWritePtr & 0xFFFF0000) | (*src++ & 0xFFFF);
                    }
                }
            }
            if ((spr->flags & (SPRF_NEW_TILES | SPRF_SHARED | 0x400)) == SPRF_NEW_TILES) {
                struct SpriteAnim *a = SPR_ANIM(spr->data, spr->anim);

                sprite_queue_tiles(spr, a, &a->frames[spr->frame >> 8]);
            }
        } else {
            if (spr->newPalette != -1)
                sprite_update_palette(spr);
            attr0 = spr->flags & 4;
            attr0 = attr0 << 8;
            attr2 = spr->priority << 10;
            attr2 |= spr->palSlot << 12;
            anim = SPR_ANIM(spr->data, spr->anim);
            frame = &anim->frames[spr->frame >> 8];
            spr->oam = NULL;
            if (spr->angle == 0 && *(u32 *)&spr->scaleX == 0x01000100) {
                spr->flags &= ~(SPRF_AFFINE | SPRF_DOUBLE_SIZE);
                sprite_oam_plain(spr, anim, frame, attr0, attr2);
            } else if (spr->angle == 0 && spr->scaleX <= 0x100 && spr->scaleY <= 0x100) {
                spr->flags = (spr->flags & ~SPRF_DOUBLE_SIZE) | SPRF_AFFINE;
                sprite_oam_scaled(spr, anim, frame, attr0, attr2);
            } else {
                spr->flags |= SPRF_AFFINE | SPRF_DOUBLE_SIZE;
                sprite_oam_rotated(spr, anim, frame, attr0, attr2);
            }
            if ((spr->flags & (SPRF_NEW_TILES | SPRF_SHARED | 0x400)) == SPRF_NEW_TILES)
                sprite_queue_tiles(spr, anim, frame);
        }
        spr->flags = (spr->flags | SPRF_DELETE) & ~(SPRF_REDRAW | SPRF_NEW_TILES | 0x40000);
    }
}

void sprite_oam_scaled(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame, u16 attr0, u16 attr2)
{
    struct SpritePart *part = sprite_frame_parts_ptr(anim, frame);
    s32 count = sprite_frame_part_count(frame);
    u16 affine;
    s32 tile, x, y;
    s16 scaleX, scaleY;

    if (gOamWritePtr + count * 2 >= gOamShadowEnd)
        return;
    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SpriteAnim *a = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SpriteFrame *f = &a->frames[n];
            u8 *first = (u8 *)a + a->frames[0].tiles;
            u8 *p;
            s32 i;

            if (spr->flags & SPRF_TILES_RAW) {
                p = first;
                for (i = 0; i < n; i++)
                    p += *(u32 *)((u8 *)a + a->frames[i].tiles) >> 8;
            } else {
                p = (u8 *)a + f->tiles;
            }
            tile += (u32)(p - first) >> 5;
        }
    } else {
        tile = spr->tile;
    }
    attr2 += tile;
    sprite_screen_pos(spr, &x, &y);
    spr->oamX = x;
    spr->oamY = y;
    spr->oam = (u16 *)((u32 *)0x07000000 + (gOamWritePtr - gOamShadow));
    spr->oamCount = count;
    x <<= 8;
    y <<= 8;
    scaleX = gSpriteScaleReciprocals[spr->scaleX + 9];
    scaleY = gSpriteScaleReciprocals[spr->scaleY + 9];
    if (spr->flags & 1)
        scaleX = -scaleX;
    if (spr->flags & 2)
        scaleY = -scaleY;
    affine = oam_affine_alloc(scaleX, 0, 0, scaleY) << 9;
    attr0 |= 0x100;
    if (gOamScaledFunc) {
        gOamScaledFunc(spr, part, attr0 | affine << 16, attr2, x, y, count);
        return;
    }
    switch (spr->flags & 3) {
    case 0:
        do {
            u32 attr01, attr1;
            u16 ox;
            u8 oy;

            x += part->x * spr->scaleX;
            y += part->y * spr->scaleY;
            ox = (x - (0x100 - spr->scaleX) * (gObjShapeWidths[part->shape] / 2)) >> 8;
            oy = (y - (0x100 - spr->scaleY) * (gObjShapeHeights[part->shape] / 2)) >> 8;
            attr01 = (part->shape & 12) << 12 | attr0 | oy;
            attr1 = (part->shape & 3) << 14 | affine;
            attr1 |= ox & 0x1FF;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 1:
        do {
            u32 attr01, attr1;
            u8 shape;
            s16 ox;
            u8 oy;

            x -= part->x * spr->scaleX;
            y += part->y * spr->scaleY;
            shape = part->shape;
            ox = (x >> 8) - gObjShapeWidths[shape] + ((0x100 - spr->scaleX) * (gObjShapeWidths[shape] / 2) >> 8);
            oy = (y - (0x100 - spr->scaleY) * (gObjShapeHeights[shape] / 2)) >> 8;
            attr01 = (shape & 12) << 12 | attr0 | oy;
            attr1 = (shape & 3) << 14 | affine;
            ox &= 0x1FF;
            attr1 |= ox;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 2:
        do {
            u32 attr01, attr1;
            u8 shape;
            u16 ox;
            u8 oy;

            x += part->x * spr->scaleX;
            y -= part->y * spr->scaleY;
            shape = part->shape;
            ox = (x - (0x100 - spr->scaleX) * (gObjShapeWidths[shape] / 2)) >> 8;
            oy = (y >> 8) - gObjShapeHeights[shape] + ((0x100 - spr->scaleY) * (gObjShapeHeights[shape] / 2) >> 8);
            attr01 = (shape & 12) << 12 | attr0 | oy;
            attr1 = (shape & 3) << 14 | affine;
            attr1 |= ox & 0x1FF;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 3:
        do {
            u32 attr01, attr1;
            u8 shape;
            s16 ox;
            u8 oy;

            x -= part->x * spr->scaleX;
            y -= part->y * spr->scaleY;
            shape = part->shape;
            ox = (x >> 8) - gObjShapeWidths[shape] + ((0x100 - spr->scaleX) * (gObjShapeWidths[shape] / 2) >> 8);
            oy = (y >> 8) - gObjShapeHeights[shape] + ((0x100 - spr->scaleY) * (gObjShapeHeights[shape] / 2) >> 8);
            attr01 = (shape & 12) << 12 | attr0 | oy;
            attr1 = (shape & 3) << 14 | affine;
            ox &= 0x1FF;
            attr1 |= ox;
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    }
}

void sprite_oam_rotated(struct Sprite *spr, struct SpriteAnim *anim, struct SpriteFrame *frame, u16 attr0, u16 attr2)
{
    struct SpritePart *part = sprite_frame_parts_ptr(anim, frame);
    s32 count = sprite_frame_part_count(frame);
    u16 affine;
    s32 tile;
    u8 *first;
    s32 x, y;
    s16 scaleX, scaleY;
    s16 sin, cos;
    u8 angle;
    s32 cx, cy, ox;
    u8 shape;
    s32 rx, ry, cosX, cosY, sinX, sinY;

    if (gOamWritePtr + count * 2 >= gOamShadowEnd)
        return;
    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SpriteAnim *a = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SpriteFrame *f = &a->frames[n];
            u8 *p;
            s32 i;

            first = (u8 *)a + a->frames[0].tiles;
            if (spr->flags & SPRF_TILES_RAW) {
                p = first;
                for (i = 0; i < n; i++)
                    p += *(u32 *)((u8 *)a + a->frames[i].tiles) >> 8;
            } else {
                p = (u8 *)a + f->tiles;
            }
            tile += (u32)(p - first) >> 5;
        }
    } else {
        tile = spr->tile;
    }
    attr2 += tile;
    if (spr->flags & SPRF_BG_RELATIVE) {
        x = (spr->x >> 8) - gBgSystem->screenX;
        y = (spr->y >> 8) - gBgSystem->screenY;
    } else {
        x = spr->x;
        y = spr->y;
    }
    spr->oamX = x;
    spr->oamY = y;
    spr->oam = (u16 *)((u32 *)0x07000000 + (gOamWritePtr - gOamShadow));
    spr->oamCount = count;
    angle = spr->angle;
    scaleX = gSpriteScaleReciprocals[spr->scaleX + 9];
    scaleY = gSpriteScaleReciprocals[spr->scaleY + 9];
    if (spr->flags & 1)
        scaleX = -scaleX;
    if (spr->flags & 2)
        scaleY = -scaleY;
    sin = gSinTable256[angle];
    cos = gSinTable256[(u8)(angle + 0x40)];
    affine = oam_affine_alloc(cos * scaleX >> 8, sin * scaleX >> 8, -sin * scaleY >> 8, cos * scaleY >> 8) << 9;
    attr0 |= 0x300;
    rx = 0;
    ry = 0;
    cosX = cos * spr->scaleX;
    cosY = cos * spr->scaleY;
    sinX = sin * spr->scaleX;
    sinY = sin * spr->scaleY;
    switch (spr->flags & 3) {
    case 0:
        do {
            u32 attr01, attr1;

            rx += part->x;
            ry += part->y;
            shape = part->shape;
            cx = rx + (gObjShapeWidths[shape] >> 1);
            cy = ry + (gObjShapeHeights[shape] >> 1);
            ox = ((cx * cosX - cy * sinY) >> 16) - gObjShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gObjShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 1:
        do {
            u32 attr01, attr1;

            rx -= part->x;
            ry += part->y;
            shape = part->shape;
            cx = rx + (gObjShapeWidths[shape] >> 1);
            cy = ry + (gObjShapeHeights[shape] >> 1);
            cx -= gObjShapeWidths[shape];
            ox = ((cx * cosX - cy * sinY) >> 16) - gObjShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gObjShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 2:
        do {
            u32 attr01, attr1;

            rx += part->x;
            ry -= part->y;
            shape = part->shape;
            cx = rx + (gObjShapeWidths[shape] >> 1);
            cy = ry + (gObjShapeHeights[shape] >> 1);
            cy -= gObjShapeHeights[shape];
            ox = ((cx * cosX - cy * sinY) >> 16) - gObjShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gObjShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    case 3:
        do {
            u32 attr01, attr1;

            rx -= part->x;
            ry -= part->y;
            shape = part->shape;
            cx = rx + (gObjShapeWidths[shape] >> 1);
            cy = ry + (gObjShapeHeights[shape] >> 1);
            cx -= gObjShapeWidths[shape];
            cy -= gObjShapeHeights[shape];
            ox = ((cx * cosX - cy * sinY) >> 16) - gObjShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gObjShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr01 |= attr1;
            ((struct OamEntry *)gOamWritePtr)->attr01 = attr01;
            *(u16 *)&gOamWritePtr[1] = attr2;
            gOamWritePtr += 2;
            attr2 += part->tileCount;
            part++;
        } while (--count);
        break;
    }
}

s32 sprite_res_is_shared(s32 res)
{
    return gSpriteSharedFlags[res] & 1;
}

s32 shared_tiles_find(s32 res)
{
    struct SharedTiles *p = gSharedTiles;
    s32 i = 0;

    if (p->res == res)
        return i;
    do {
        p++;
        i++;
        if (i >= SHARED_TILES_MAX)
            return -1;
    } while (p->res != res);
    return i;
}

/* The same from the top down */
s32 objtile_alloc_high(s32 count)
{
    s32 tile = 0x3FF;
    s32 last = -1;
    s32 left = count;
    s32 end = gObjTileBitmapMode ? 0x200 : 0;

    while (tile >= end && left != 0) {
        s32 used = gObjTileMap[tile >> 5];
        s32 n;
        u32 mask;

        if (used == -1) {
            left = count;
            last = -1;
            tile -= 32;
            continue;
        }
        n = left;
        if (left > 32) {
            n = 32;
            if (used & 1) {
                left = count;
                last = -1;
                tile -= 32;
                continue;
            }
        }
        mask = -1;
        mask >>= 32 - n;
        mask <<= 32 - n;
        if (last != -1) {
            if (!(used & mask)) {
                left -= n;
                tile -= 32;
            } else {
                left = count;
                last = -1;
            }
        } else {
            s32 at = tile;

            while (used & mask) {
                n -= mask & 1;
                mask >>= 1;
                at--;
            }
            if (mask) {
                left -= n;
                last = at;
            }
            tile -= 32;
        }
    }
    if (left > 0)
        last = -1;
    if (last != -1) {
        s32 top = last + 1;

        last = top - count;
        objtile_mark(last, count, 1);
    }
    return last;
}

/* Moves all OBJ tiles together; those drawn by the program (0x400) go through the heap */
void objtile_compact(void)
{
    s32 size;
    u8 *buf = NULL;
    u8 *end = NULL;
    u8 *pos = NULL;
    struct SharedTiles *shared;
    struct Sprite *spr;
    s32 i;
    u8 *src;
    u8 *dst;
    s32 bytes;
    u8 *next;

    size = 0;
    shared = gSharedTiles;
    for (i = 9; i != -1; i--) {
        if (shared->res != -1)
            objtile_free(shared->tile, shared->count);
        shared++;
    }
    spr = gSprites;
    for (i = 0; i < gSpriteCount; i++, spr++) {
        if (spr->res != -1 && !(spr->flags & SPRF_NO_TILES)) {
            if (spr->flags & 0x400) {
                void *from;
                s32 count;
                u8 *to;

                if (buf == NULL) {
                    buf = mem_alloc_largest(0, &size);
                    end = buf + size;
                    pos = buf;
                }
                from = (void *)(spr->tile * 32 + OBJ_VRAM);
                count = spr->data->tileCount * 32;
                to = pos + count;
                if (to <= end) {
                    CpuFastSet(from, pos, (u32)count >> 2);
                    pos = to;
                    objtile_free(spr->tile, spr->data->tileCount);
                    spr->flags |= SPRF_REDRAW;
                }
            } else {
                objtile_free(spr->tile, spr->data->tileCount);
            }
        }
    }
    shared = gSharedTiles;
    for (i = 9; i != -1; i--) {
        if (shared->res != -1)
            shared_tiles_load(shared, shared->res);
        shared++;
    }
    pos = buf;
    spr = gSprites;
    for (i = 0; i < gSpriteCount; i++, spr++) {
        if (spr->res != -1 && !(spr->flags & SPRF_NO_TILES)) {
            if (spr->flags & 0x400) {
                src = pos;
                dst = (u8 *)OBJ_VRAM + spr->tile * 32;
                bytes = spr->data->tileCount * 32;
                next = src + bytes;
                if (next <= end) {
                    spr->tile = objtile_alloc(spr->data->tileCount);
                    pos = next;
                    CpuFastSet(src, dst, bytes / 4 & 0x1FFFFF);
                    spr->flags |= SPRF_REDRAW;
                }
            } else {
                spr->tile = objtile_alloc(spr->data->tileCount);
                spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
            }
        }
    }
    if (buf)
        heap_free(buf);
}

#endif
