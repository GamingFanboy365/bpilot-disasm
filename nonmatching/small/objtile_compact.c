#include "sprite.h"
#include "gba.h"

#define SPRF_NO_TILES 0x400000
#define CpuFastCopy(src, dst, size) CpuFastSet(src, dst, (size) / 4 & 0x1FFFFF)

s32 objtile_alloc_low(s32 count)
{
    s32 left, first, tile = 0;

    if (gObjTileBitmapMode)
        tile = 0x200;
    first = -1;
    left = count;
    while (tile < 0x400 && left != 0) {
        s32 used = gObjTileMap[tile >> 5];
        s32 n;
        u32 mask;

        if (used == -1) {
            left = count;
            first = -1;
            tile += 32;
            continue;
        }
        n = left;
        if (left > 32) {
            n = 32;
            if (used < 0) {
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
            s32 at = tile;

            while (used & mask) {
                if (mask & 0x80000000)
                    n--;
                mask <<= 1;
                at++;
            }
            if (mask) {
                left -= n;
                first = at;
            }
            tile += 32;
        }
    }
    if (left > 0)
        first = -1;
    if (first != -1)
        objtile_mark(first, count, 1);
    return first;
}

void shared_tiles_load(struct SharedTiles *shared, s32 id)
{
    u8 *p = (u8 *)res_get(1, id);
    u32 type = *p >> 4;
    struct SprData *res;
    struct SprAnim *anim;
    s32 i, j, n, size, count, tile;

    if (type == 1 || type == 2 || type == 3 || type == 5 || type == 6)
    {
        struct SprRes *gfx = gSprResLoaded;

        for (;; gfx++) {
            if (gfx->id == id)
                break;
        }
        res = gfx->data;
    }
    else
        res = (struct SprData *)(p + 4);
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
        if (data->animCount > 1 || SPR_ANIM(data, 0)->frameCount > 1)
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

s32 objtile_alloc_high(s32 count)
{
    s32 tile = 0x3FF;
    s32 last = -1;
    s32 left = count;
    s32 end = 0;

    if (gObjTileBitmapMode)
        end = 0x200;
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
        last = last - count + 1;
        objtile_mark(last, count, 1);
    }
    return last;
}

void objtile_compact(void)
{
    s32 size;
    u8 *buf = NULL;
    u8 *end = NULL;
    u8 *pos = NULL;
    struct SharedTiles *shared;
    struct Sprite *spr;
    s32 i;

    size = 0;
    shared = gSharedTiles;
    for (i = 9; i != -1; i--) {
        if (shared->res != -1)
            objtile_free(shared->tile, shared->count);
        shared++;
    }
    spr = gSprArray;
    for (i = 0; i < gSprCount; i++, spr++) {
        if (spr->res != -1 && !(spr->flags & SPRF_NO_TILES)) {
            if (spr->flags & 0x400) {
                void *src;
                s32 bytes;
                u8 *next;

                if (buf == NULL) {
                    buf = mem_alloc_largest(0, &size);
                    end = buf + size;
                    pos = buf;
                }
                src = (void *)(spr->tile * 32 + OBJ_VRAM);
                bytes = spr->data->tileCount * 32;
                next = pos + bytes;
                if (next <= end) {
                    CpuFastCopy(src, pos, bytes);
                    pos = next;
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
    spr = gSprArray;
    for (i = 0; i < gSprCount; i++, spr++) {
        if (spr->res != -1) {
#ifndef VERSION_PROTO
        if (spr_res_is_shared(spr->res))
            spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
#endif
        if (!(spr->flags & SPRF_NO_TILES)) {
        if (spr->flags & 0x400) {
                u8 *src = pos;
                s32 bytes = spr->data->tileCount * 32;
                u8 *next = pos + bytes;

#ifdef VERSION_PROTO
                /* mistake of the prototype: the picture goes back to its old place, not the new one */
                u8 *dest = (u8 *)OBJ_VRAM + spr->tile * 32;

                if (next <= end) {
                    spr->tile = objtile_alloc(spr->data->tileCount);
                    pos = next;
                    CpuFastCopy(src, dest, bytes);
#else
                if (next <= end) {
                    spr->tile = objtile_alloc(spr->data->tileCount);
                    pos = next;
                    CpuFastCopy(src, (u8 *)OBJ_VRAM + spr->tile * 32, bytes);
#endif
                    spr->flags |= SPRF_REDRAW;
                }
        } else {
                spr->tile = objtile_alloc(spr->data->tileCount);
                spr->flags |= SPRF_REDRAW | SPRF_NEW_TILES;
        }
        }
        }
    }
    if (buf)
        mem_free(buf);
}
