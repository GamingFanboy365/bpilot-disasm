/* Sprites: position, draw list, creation */
#include "sprite.h"
#include "bg.h"
#include "gba.h"

extern u8 gSprShapeWidths[12];
extern u8 gSprShapeHeights[12];
extern void *gSprDrawScaledCode;
extern void spr_build_oam_parts(void);
extern u8 spr_build_oam_parts_end[];

void spr_screen_pos(struct Sprite *spr, s32 *x, s32 *y)
{
    if (spr->flags & SPRF_BG_RELATIVE) {
        *x = (spr->x >> 8) - gBgSystem->screenX;
        *y = (spr->y >> 8) - gBgSystem->screenY;
    } else {
        *x = spr->x;
        *y = spr->y;
    }
}

void spr_default_priority_init(void)
{
    gSprDefaultPriority = 1;
}

void spr_pool_push(struct Sprite *spr)
{
    spr->next = gSprFreeList;
    gSprFreeList = spr;
}

void spr_pool_init(void)
{
    struct Sprite *p;
    u32 n;

    gSprFreeList = NULL;
    p = gSprArray;
    for (n = gSprCount; n--; p++)
        spr_pool_push(p);
}

s32 spr_pool_count(void)
{
    struct Sprite *p = gSprFreeList;
    s32 n = 0;

    while (p) {
        p = p->next;
        n++;
    }
    return n;
}

struct Sprite *spr_pool_pop(void)
{
    struct Sprite *p = gSprFreeList;

    if (p) {
        gSprFreeList = p->next;
        return p;
    }
    return NULL;
}

void pal_obj_reset(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        gPalObjIds[i] = -1;
        gPalObjFlags[i] = 0;
        gPalObjRefs[i] = 0;
    }
    pal_nofade_clear_all();
}

void spr_set_pos_flags_p(struct Sprite *spr, s32 x, s32 y, u32 flags)
{
    spr->x = x;
    spr->y = y;
    spr->flags &= ~SPRF_DELETE;
    if ((spr->flags ^ flags) & 0xFF)
        spr->flags |= SPRF_REDRAW;
    spr->flags = (spr->flags & ~0xFF) | flags;
}

void spr_set_pos(s32 id, s32 x, s32 y, u32 flags)
{
    spr_set_pos_flags_p(&gSprArray[id], x, y, flags);
}

void spr_list_insert_after(struct Sprite *spr, struct Sprite *at)
{
    s32 layer = spr->layer;
    struct Sprite *p;

    do {
        p = at->next;
        if (!p) {
            spr->next = NULL;
            spr->prev = at;
            at->next = spr;
            return;
        }
        at = p;
    } while (p->layer <= layer);
    spr->prev = p->prev;
    p->prev = spr;
    spr->next = p;
    spr->prev->next = spr;
}

void spr_list_insert_before(struct Sprite *spr, struct Sprite *at)
{
    s32 layer = spr->layer;
    struct Sprite *p;

    do {
        p = at->prev;
        if (!p) {
            spr->prev = NULL;
            spr->next = at;
            at->prev = spr;
            gSprDrawList = spr;
            return;
        }
        at = p;
    } while (p->layer >= layer);
    spr->next = p->next;
    p->next = spr;
    spr->prev = p;
    spr->next->prev = spr;
}

void spr_list_remove(struct Sprite *spr)
{
    if (spr->prev)
        spr->prev->next = spr->next;
    if (spr->next)
        spr->next->prev = spr->prev;
    if (gSprDrawList == spr)
        gSprDrawList = spr->next;
    spr->prev = NULL;
    spr->next = NULL;
}

/* Moves a sprite to its place in the draw list after a change of its layer */
void spr_list_sort(struct Sprite *spr, u16 oldLayer)
{
    struct Sprite *prev, *next;

    if (gSprDrawList == NULL) {
        spr->prev = NULL;
        spr->next = NULL;
        gSprDrawList = spr;
    } else {
    if (!spr->prev && !spr->next) {
        if (spr != gSprDrawList) {
        if (spr->layer >= gSprDrawList->layer)
            spr_list_insert_after(spr, gSprDrawList);
        else
            spr_list_insert_before(spr, gSprDrawList);
        }
    } else if (spr->layer < oldLayer) {
        prev = spr->prev;
        if (prev && prev->layer > spr->layer) {
            spr_list_remove(spr);
            spr_list_insert_before(spr, prev);
        }
    } else {
        next = spr->next;
        if (next && next->layer < spr->layer) {
            spr_list_remove(spr);
            spr_list_insert_after(spr, next);
        }
    }
    }
}

void spr_set_scale_p(struct Sprite *spr, s32 sx, s32 sy, s32 angle)
{
    if (spr->scaleX != sx || spr->scaleY != sy || spr->angle != angle) {
        spr->flags |= SPRF_REDRAW;
        spr->scaleX = sx;
        spr->scaleY = sy;
        spr->angle = angle;
    }
}

void spr_set_scale(s32 id, s32 sx, s32 sy, s32 angle)
{
    spr_set_scale_p(&gSprArray[id], sx, sy, angle);
}

void spr_update_palette(struct Sprite *spr)
{
    s8 slot = spr->palSlot;
    s16 old = gPalObjIds[slot];
    s32 slotNew;

    if (spr->newPalette != old) {
        pal_obj_unref(slot);
        slotNew = pal_obj_ref(spr->newPalette);
        if (slotNew == -1) {
            pal_obj_ref(old);
            return;
        }
        spr->palSlot = slotNew;
    }
    spr->newPalette = -1;
}

s32 spr_anim_frame_count(s32 id)
{
    struct Sprite *spr = &gSprArray[id];
    struct SprData *data = spr_res_get(spr->res);
    struct SprAnim *anim = SPR_ANIM(data, spr->anim);

    return anim->frameCount;
}

void spr_free_p(struct Sprite *spr)
{
    if (spr->res != -1) {
        gSprUsedCount--;
        if (spr->flags & SPRF_SHARED)
            shared_tiles_unref(spr->res);
        pal_obj_unref(spr->palSlot);
        if (spr->tile != -1 && !(spr->flags & (SPRF_SHARED_TILES | SPRF_SHARED)))
            objtile_free(spr->tile, spr->data->tileCount);
        if (spr->flags & SPRF_OWN_DATA)
            mem_free(spr->data);
        spr_list_remove(spr);
        spr_pool_push(spr);
        spr->data = NULL;
        spr->res = -1;
        spr->oam = NULL;
    }
}

void spr_free_all_and_res(void)
{
    struct Sprite *spr = gSprArray;
    s32 i;

    for (i = 0; i < gSprCount; i++, spr++)
        if (spr->res != -1 && spr_res_is_compressed(spr->res))
            spr_free_p(spr);
    for (i = 0; i < 40; i++) {
        if (gSprResLoaded[i].id != -1) {
            if (gSprResLoaded[i].data)
                mem_free(gSprResLoaded[i].data);
            gSprResLoaded[i].id = -1;
            gSprResCount--;
        }
    }
}

void spr_free(s32 id)
{
    if (id >= 0 && id < SPRITE_MAX)
        spr_free_p(&gSprArray[id]);
}

void spr_free_byte(s8 *id)
{
    if (*id != -1) {
        spr_free_p(&gSprArray[*id]);
        *id = -1;
    }
}

void spr_free_all(void)
{
    struct Sprite *spr = gSprArray;
    s32 i;

    for (i = 0; i < gSprCount; i++, spr++)
        if (spr->res != -1)
            spr_free_p(spr);
}

struct Sprite *spr_create_custom_p(struct SprData *data)
{
    struct Sprite *spr = spr_pool_pop();
    s32 tile;

    if (spr == NULL)
        return NULL;
    spr->res = -1;
    spr->tile = -1;
    tile = objtile_alloc(data->tileCount);
    if (tile == -1) {
        spr_pool_push(spr);
        return NULL;
    }
    spr->tile = tile;
    spr->palSlot = pal_obj_ref(data->palette);
    if (spr->palSlot == -1) {
        objtile_free(spr->tile, data->tileCount);
        spr_pool_push(spr);
        return NULL;
    }
    spr->x = 80;
    spr->res = 0;
    spr->frame = 0;
    spr->data = data;
    spr->newPalette = -1;
    spr->y = 80;
    spr->flags = SPRF_REDRAW | SPRF_NEW_TILES | SPRF_OWN_DATA;
    spr->angle = 0;
    spr->scaleX = 0x100;
    spr->scaleY = 0x100;
    spr->anim = 0;
    spr->priority = gSprDefaultPriority;
    spr->layer = -1;
    spr->prev = NULL;
    spr->next = NULL;
    gSprUsedCount++;
    return spr;
}

s32 spr_create_custom(struct SprData *data)
{
    struct Sprite *spr = spr_create_custom_p(data);

    if (spr)
        return spr_index(spr);
    return -1;
}

/* The tiles that all sprites of a resource share; loads them for the first one */
static inline s32 shared_tiles_ref(s32 res)
{
    struct SharedTiles *p;
    s32 i = shared_tiles_find(res);

    if (i != -1) {
        p = &gSharedTiles[i];
        p->refs++;
        return i;
    }
    i = shared_tiles_find(-1);
    p = &gSharedTiles[i];
    shared_tiles_load(p, res);
    if (p->tile == -1)
        return -1;
    p->refs = 1;
    p->res = res;
    gSharedTilesCount++;
    return i;
}

static inline struct SprAnim *sprite_anim(struct SprData *d, s32 n)
{
    return SPR_ANIM(d, n);
}

/* palette -1: the one of the resource. Moves the tiles together when none are free. */
struct Sprite *spr_create_p(s16 res, s32 palette)
{
    struct SprData *data = spr_res_get(res);
    struct Sprite *spr = spr_pool_pop();
    s32 shared;

    if (spr == NULL)
        return NULL;
    spr->res = -1;
    spr->tile = -1;
    spr->flags = 0;
    shared = -1;
    if (gSprResShared[res] & 1)
        shared = shared_tiles_ref(res);
    if (shared != -1) {
        spr->flags |= SPRF_NO_TILES | SPRF_SHARED;
        if (data->animCount > 1)
            spr->flags |= SPRF_MULTI;
        else if (sprite_anim(data, 0)->frameCount > 1)
            spr->flags |= SPRF_MULTI;
        spr->sharedIndex = shared;
        if (palette == -1)
            palette = data->palette;
        spr->palSlot = pal_obj_ref(palette);
        if (spr->palSlot == -1) {
            spr_pool_push(spr);
            return NULL;
        }
    } else {
        s32 tile = objtile_alloc(data->tileCount);

        if (tile == -1) {
            objtile_compact();
            tile = objtile_alloc(data->tileCount);
            if (tile == -1) {
                spr_pool_push(spr);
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
            spr_pool_push(spr);
            return NULL;
        }
    }
    if (*(u8 *)res_get(1, res) >> 4 == 4)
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
    spr->priority = gSprDefaultPriority;
    spr->oam = NULL;
    spr->prev = NULL;
    spr->next = NULL;
    gSprUsedCount++;
    return spr;
}

s32 spr_create_pal(s16 res, s32 palette)
{
    struct Sprite *spr = spr_create_p(res, palette);

    if (spr)
        return spr_index(spr);
    return -1;
}

s32 spr_create(s16 res)
{
    struct Sprite *spr = spr_create_p(res, -1);

    if (spr)
        return spr_index(spr);
    return -1;
}

struct Sprite *spr_create_ptr(s16 res)
{
    return spr_create_p(res, -1);
}

void spr_set_layer_p(struct Sprite *spr, s32 layer, s32 priority)
{
    s32 old;

    if (spr->priority != priority) {
        spr->flags |= SPRF_REDRAW;
        spr->priority = priority;
    }
    old = spr->layer;
    if (old != layer) {
        spr->layer = layer;
        spr_list_sort(spr, old);
    }
}

void spr_set_layer(s32 id, s32 layer, s32 priority)
{
    spr_set_layer_p(&gSprArray[id], layer, priority);
}

void spr_set_anim_p(struct Sprite *spr, s32 anim, s32 frame)
{
    if (spr->frame >> 8 != frame >> 8 || spr->anim != anim)
        spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
    spr->anim = anim;
    spr->frame = frame;
}

void spr_set_anim(s32 id, s32 anim, s32 frame)
{
    spr_set_anim_p(&gSprArray[id], anim, frame);
}

void spr_set_frame_p(struct Sprite *spr, s32 frame)
{
    if (spr->frame >> 8 != frame >> 8)
        spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
    spr->frame = frame;
}

void spr_set_frame(s32 id, s32 frame)
{
    spr_set_frame_p(&gSprArray[id], frame);
}

void spr_set_palette_p(struct Sprite *spr, s32 palette)
{
    if (palette == -1)
        return;
    if (spr->palSlot == -1) {
        spr->flags |= SPRF_REDRAW;
        spr->newPalette = palette;
    } else if (gPalObjIds[spr->palSlot] != palette) {
        spr->flags |= SPRF_REDRAW;
        spr->newPalette = palette;
    }
}

void spr_set_palette(s32 id, s32 palette)
{
    spr_set_palette_p(&gSprArray[id], palette);
}

/* First OBJ tile of the current frame */
s32 spr_frame_tile(struct Sprite *spr)
{
    s32 tile;

    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SprFrame *frame = &anim->frames[n];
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
void spr_system_init(s32 count)
{
    s32 i;
    s32 size;
    s32 n;

    spr_default_priority_init();
    gSprCount = count;
    gSprArray = mem_alloc(gSprCount * sizeof(struct Sprite), MEM_SPLIT);
    gSprDrawList = NULL;
    for (i = 0; i < 12; i++) {
        gSprShapeWidths[i] = gObjShapeWidths[i];
        gSprShapeHeights[i] = gObjShapeHeights[i];
    }
    for (i = 0; i < gSprCount; i++) {
        gSprArray[i].res = -1;
        gSprArray[i].data = NULL;
    }
    for (i = 0; i < SPR_RES_TOTAL; i++)
        gSprResShared[i] = 0;
    gTileDmaCount = 0;
    gTileDmaList = mem_alloc(64 * sizeof(struct TileDma), 0);
    gOamShadow = mem_alloc(128 * sizeof(struct OamEntry), MEM_SPLIT);
    gOamNext = gOamShadow;
    gOamEnd = gOamShadow + 128;
    size = spr_build_oam_parts_end - (u8 *)spr_build_oam_parts;
    gSprDrawScaledCode = mem_alloc(size, MEM_SPLIT);
    if (gSprDrawScaledCode)
        CpuSet(spr_build_oam_parts, gSprDrawScaledCode, ((size / 4) & 0x1FFFFF) | 0x4000000);
    oam_flush();
    gSprUsedCount = 0;
    objtile_map_clear();
    gSprResLoaded = mem_alloc(40 * sizeof(struct SprRes), MEM_CLEAR);
    for (n = 0; n < 40; n++)
        gSprResLoaded[n].id = -1;
    gSprResCount = 0;
    gSharedTiles = mem_alloc(10 * sizeof(struct SharedTiles), MEM_CLEAR);
    for (n = 0; n < 10; n++)
        gSharedTiles[n].res = -1;
    gSharedTilesCount = 0;
    spr_pool_init();
}
