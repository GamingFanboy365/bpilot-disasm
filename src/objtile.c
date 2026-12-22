/* Allocation of OBJ tiles, tiles shared by several sprites */
#include "sprite.h"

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

/* Large blocks go to the end, so that small ones do not split it */
s32 objtile_alloc(s32 count)
{
    if (count > 96)
        return objtile_alloc_high(count);
    return objtile_alloc_low(count);
}
