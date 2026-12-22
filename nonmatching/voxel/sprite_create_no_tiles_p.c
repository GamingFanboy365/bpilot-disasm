/* Sprites: pool, draw list, creation, animation, OAM and OBJ tiles */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_system.h"
#define sprite_create_no_tiles_p hdr_x
#include "voxel_sprite.h"
#undef sprite_create_no_tiles_p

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

struct Sprite *sprite_create_no_tiles_p(u16 res, s32 tile)
{
    s16 id = res;
    struct SpriteRes *data = sprite_res_get(res);
    struct Sprite *spr = sprite_pool_pop();

    if (spr) {
        spr->res = -1;
        spr->flags = 0;
        spr->tile = tile;
        spr->palSlot = pal_obj_ref(data->palette);
        if (spr->palSlot != -1) {
            spr->res = id;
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
        objtile_free(spr->tile, data->tileCount);
        sprite_pool_push(spr);
    }
    return NULL;
}

static inline void copy_words(const void *src, void *dst, u32 size)
{
    CpuFastSet(src, dst, size >> 2);
}
static inline void copy_words2(const void *src, void *dst, u32 size)
{
    size >>= 2;
    CpuFastSet(src, dst, size);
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
    void *src = NULL;
    u8 *dst;
    s32 bytes;
    u32 words;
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
                dst = (u8 *)OBJ_VRAM;
                dst += spr->tile * 32;
                bytes = spr->data->tileCount * 32;
                next = (u8 *)src + bytes;
                if (next <= end) {
                    spr->tile = objtile_alloc(spr->data->tileCount);
                    pos = next;
                    words = bytes;
                    CpuFastSet(src, dst, words >> 2);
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
