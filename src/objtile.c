/* Allocation of OBJ tiles, tiles shared by several sprites */
#include "sprite.h"
#include "gba.h"

/* only reads memory, and the compiler knew: objtile_compact depends on it */
extern s32 spr_res_is_shared(s32 id) __attribute__((pure));

void objtile_map_clear(void)
{
    s32 i;

    for (i = 0; i < 32; i++)
        gObjTileMap[i] = 0;
    gObjTileBitmapMode = 0;
}

s32 shared_tiles_first(s32 res)
{
    s32 i;

    for (i = 0; i < 10; i++)
        if (gSharedTiles[i].res == res)
            return gSharedTiles[i].tile;
    return -1;
}

s32 shared_tiles_frame_tile(s32 res, s32 anim, s32 frame)
{
    struct SprData *data = spr_res_get(res);
    s32 tile = shared_tiles_first(res);
    struct SprAnim *a = spr_data_anim(data, anim);
    struct SprFrame *f = spr_anim_frame_ptr(a, frame);

    return tile + (u32)(f->tiles - a->frames[0].tiles) / 32;
}

s32 shared_tiles_find(s32 res)
{
    struct SharedTiles *p = gSharedTiles;
    s32 i;

    for (i = 0; i < 10; i++, p++)
        if (p->res == res)
            return i;
    return -1;
}

void objtile_bitmap_mode_on(void)
{
    gObjTileBitmapMode = 1;
}

void objtile_bitmap_mode_off(void)
{
    objtile_map_clear();
}

void objtile_mark(s32 first, s32 count, s32 used)
{
    while (count != 0) {
        s32 bit = first & 31;
        s32 n = 32 - bit;
        u32 mask;

        if (n > count)
            n = count;
        mask = (1 << n) - 1;
        if (used)
            gObjTileMap[first >> 5] |= mask << bit;
        else
            gObjTileMap[first >> 5] &= ~(mask << bit);
        count -= n;
        first += n;
    }
}

void objtile_free(s32 first, s32 count)
{
    objtile_mark(first, count, 0);
}

/* Queues the tiles of all frames of a resource; compressed ones (type 4) have a header each */
void shared_tiles_load(struct SharedTiles *shared, s32 id)
{
    u8 *p = (u8 *)res_get(1, id);
    u32 type = *p >> 4;
    struct SprData *res;
    struct SprAnim *anim;
    s32 i, j, n, size, count, tile;
    u32 src;

    if (type == 1 || type == 2 || type == 3 || type == 5 || type == 6) {
        struct SprRes *gfx = gSprResLoaded;

        for (;; gfx++) {
            if (gfx->id == id)
                break;
        }
        res = gfx->data;
    } else {
        res = (struct SprData *)(p + 4);
    }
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
                s32 comp;

                src = anim->frames[j].tiles;
                src += (u32)anim;
                size = *(u32 *)src >> 8;
                comp = (*(u32 *)src & 0xFF) >> 4;
                tile_dma_queue((void *)src, tile, size * 32, comp);
                tile += size / 32;
            }
        }
    } else {
        s32 tile = shared->tile;

        for (i = 0; i < res->animCount; i++) {
            anim = SPR_ANIM(res, i);
            n = anim->tileCount;
            src = anim->frames[0].tiles;
            src += (u32)anim;
            tile_dma_queue((void *)src, tile, n * 32, 0);
            tile += n;
        }
    }
}

void shared_tiles_unref(s32 res)
{
    struct SharedTiles *p = &gSharedTiles[shared_tiles_find(res)];

    if (p && --p->refs == 0) {
        objtile_free(p->tile, p->count);
        p->refs = 0;
        p->res = -1;
        gSharedTilesCount--;
    }
}

/* The first run of free tiles; a run may cross the words of the map */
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

/* The last run of free tiles */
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

/* Large blocks go to the end, so that small ones do not split it */
s32 objtile_alloc(s32 count)
{
    if (count > 96)
        return objtile_alloc_high(count);
    return objtile_alloc_low(count);
}

#define CpuFastCopy(src, dst, size) CpuFastSet(src, dst, (size) / 4 & 0x1FFFFF)

/* Moves the tiles of the sprites together: frees them all and asks for new ones. Pictures drawn at run time (0x400) are
 * kept in a buffer meanwhile, the others are loaded again. */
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
        if (spr->res == -1 || spr->flags & SPRF_NO_TILES)
            continue;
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
#ifdef VERSION_PROTO
                    /* mistake of the prototype: the picture goes back to its old place, not the new one */
                    void *dst = (void *)(spr->tile * 32 + OBJ_VRAM);
#else
                    void *dst;
#endif
                    s32 bytes = spr->data->tileCount * 32;
                    u8 *next = src + bytes;

                    if (next <= end) {
                        spr->tile = objtile_alloc(spr->data->tileCount);
#ifndef VERSION_PROTO
                        dst = (void *)(spr->tile * 32 + OBJ_VRAM);
#endif
                        pos = next;
                        CpuFastCopy(src, dst, bytes);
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
