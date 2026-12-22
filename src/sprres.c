/* Sprite resources */
#include "sprite.h"

struct SprData *spr_res_find(s32 id)
{
    s32 i;

    for (i = 0; i < 40; i++)
        if (gSprResLoaded[i].id == id)
            return gSprResLoaded[i].data;
    return 0;
}

/* Compressed resources must have been loaded, the others stay in the ROM */
struct SprData *spr_res_get(s32 id)
{
    u8 *p = res_get(1, id);
    u32 type = *p >> 4;

    if (type == 1 || type == 2 || type == 3 || type == 5 || type == 6)
        return spr_res_find(id);
    return (struct SprData *)(p + 4);
}

void *spr_frame_data_get(s32 id, s32 anim, s32 frame)
{
    struct SprData *data = (struct SprData *)(res_get(1, id) + 4);
    struct SprAnim *a = SPR_ANIM(data, anim);

    return (u8 *)a + a->frames[frame].tiles;
}

s32 spr_res_frame_count(s32 id, s32 anim)
{
    struct SprData *data = spr_res_get(id);
    struct SprAnim *a = SPR_ANIM(data, anim);

    return a->frameCount;
}

s32 spr_res_anim_count(s32 id)
{
    return spr_res_get(id)->animCount;
}

s32 spr_res_is_shared(s32 id)
{
    return gSprResShared[id] & 1;
}

void spr_res_set_shared(s32 id)
{
    gSprResShared[id] |= 1;
}

s32 spr_res_is_loaded(s32 id)
{
    s32 i = 0;
    s32 n = 0;
    s32 res;

    while (n < gSprResCount) {
        res = gSprResLoaded[i++].id;
        if (res != -1) {
            if (res == id)
                return 1;
            n++;
        }
    }
    return 0;
}

void spr_res_load(s32 id)
{
    s32 i;
    u32 size;

    for (i = 0; gSprResLoaded[i].id != -1; i++)
        if (gSprResLoaded[i].id == id)
            return;
    gSprResLoaded[i].id = id;
    gSprResLoaded[i].data = res_load(1, id, 0, &size);
    gSprResCount++;
}

void spr_res_free(s32 id)
{
    s32 i;

    for (i = 0; i < 40; i++) {
        if (gSprResLoaded[i].id == id) {
            if (gSprResLoaded[i].data)
                mem_free(gSprResLoaded[i].data);
            gSprResLoaded[i].id = -1;
            gSprResCount--;
            break;
        }
    }
}

/* Resource with one empty frame: header, animation, pieces */
struct SprData *spr_data_alloc(s32 pieces, u8 flags)
{
    struct SprData *data = mem_alloc(pieces * 4 + 0x20, flags);
    struct SprAnim *anim = (struct SprAnim *)((u8 *)data + 0xC);

    data->anims[0] = 0xC;
    data->tileCount = 0;
    data->animCount = 1;
    anim->tileCount = -1;
    anim->frameCount = 1;
    anim->frames[0].pieceCount = pieces;
    anim->frames[0].tileSize = 0;
    anim->frames[0].pieces = 0x14;
    anim->frames[1].pieces = pieces * 4 + 0x14;
    return data;
}

s32 spr_shape_find(s16 w, s16 h)
{
    s32 i;

    for (i = 0; i < 12; i++)
        if (gObjShapeWidths[i] == w && gObjShapeHeights[i] == h)
            return i;
    return -1;
}

s32 spr_tiles_for_size(s32 w, s32 h)
{
    return w * h / 64;
}

void spr_piece_set(struct SprPiece *piece, s32 x, s32 y, s16 w, s16 h)
{
    piece->x = x;
    piece->y = y;
    piece->shape = spr_shape_find(w, h);
    piece->tileCount = w * h / 64;
}

s32 spr_frame_piece_count(struct SprFrame *frame)
{
    return frame->pieceCount;
}

struct SprPiece *spr_frame_pieces(struct SprAnim *anim, struct SprFrame *frame)
{
    return (struct SprPiece *)((u8 *)anim + frame->pieces);
}

struct SprAnim *spr_data_anim(struct SprData *data, s32 anim)
{
    return SPR_ANIM(data, anim);
}

struct SprFrame *spr_anim_frame_ptr(struct SprAnim *anim, s32 frame)
{
    return &anim->frames[frame];
}

/* Replaces both by the next OBJ width and height that is large enough */
void spr_shape_round_up(s32 *w, s32 *h)
{
    s32 bestW = 256;
    s32 bestH = 256;
    s32 i;

    for (i = 0; i < 12; i++) {
        if (*w == gObjShapeWidths[i]) {
            bestW = *w;
            break;
        }
        if (*w < gObjShapeWidths[i] && gObjShapeWidths[i] < bestW)
            bestW = gObjShapeWidths[i];
    }
    for (i = 0; i < 12; i++) {
        if (*h == gObjShapeHeights[i]) {
            bestH = *h;
            break;
        }
        if (*h < gObjShapeHeights[i] && gObjShapeHeights[i] < bestH)
            bestH = gObjShapeHeights[i];
    }
    *w = bestW;
    *h = bestH;
}
