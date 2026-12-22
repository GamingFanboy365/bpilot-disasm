/* Differs in registers, and the ROM extends the sign of the number once more */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_system.h"
#define sprite_create_no_tiles_p hdr_x
#include "voxel_sprite.h"
#undef sprite_create_no_tiles_p

/* Makes a sprite that shows tiles loaded by someone else; NULL if there is no free sprite or palette */
struct Sprite *sprite_create_no_tiles_p(u16 res, s32 tile)
{
    s16 id = res;
    struct SpriteRes *data = sprite_res_get(id);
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

#endif
