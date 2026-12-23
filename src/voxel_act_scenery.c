/* Scenery: signs, boost rings, animated pictures, sparkles */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_util.h"

extern s32 gFrameCount;

extern s32 voxel_get_height(s32 x, s32 z);

void arrow_sign_init(struct Object *obj)
{
    obj->viewMargin = 8;
    obj->flags |= 0x2000;
    obj->y = (obj->record->yaw + 10) << 8;
    obj->yaw = (obj->record->z + 0x8000) & 0xFFFF;
}

void arrow_sign_update(struct Object *obj)
{
    if (gFrameCount & 4)
        obj->flags |= 4;
    else
        obj->flags &= ~4;
}

void arrow_sign_destroy(struct Object *obj)
{
}

void conga_init(struct Object *obj)
{
    obj->viewMargin = 6;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 10) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void conga_update(struct Object *obj)
{
    piece_anim_pingpong(obj->pieces, 0x120);
}

void conga_destroy(struct Object *obj)
{
}

void boost_ring_init(struct Object *obj)
{
    obj->viewMargin = 6;
    obj->flags |= 0x8000;
    obj->yaw = (obj->record->yaw + 0x8000) & 0xFFFF;
    obj->y = obj->record->z << 8;
}

void boost_ring_update(struct Object *obj)
{
}

void boost_ring_destroy(struct Object *obj)
{
}

/* Falls for 15 frames */
void sparkle_init(struct Object *obj)
{
    obj->viewMargin = 2;
    obj->flags |= 0x4000;
    obj->u.sparkle.speed = 0;
    obj->u.sparkle.gravity = rand_range(64, 96);
    obj->u.sparkle.timer = rand_range(15, 15);
}

void sparkle_update(struct Object *obj)
{
    if (obj->u.sparkle.timer) {
        obj->y -= obj->u.sparkle.speed;
        obj->u.sparkle.speed += obj->u.sparkle.gravity;
        if (obj->u.sparkle.speed > 0x600)
            obj->u.sparkle.speed = 0x600;
        obj->u.sparkle.timer--;
        piece_anim_loop(obj->pieces, 0x100);
    } else {
        obj_kill(obj);
    }
}

void sparkle_destroy(struct Object *obj)
{
}

void invisible_obj41_init(struct Object *obj)
{
    obj->y = (obj->record->z + 8) << 8;
    obj->viewMargin = 4;
    obj->flags |= 0x8000;
    obj->yaw = 0;
}

void invisible_obj41_update(struct Object *obj)
{
}

void invisible_obj41_destroy(struct Object *obj)
{
}

void invisible_obj42_init(struct Object *obj)
{
    obj->y = (obj->record->z + 8) << 8;
    obj->viewMargin = 4;
    obj->flags |= 0x8000;
    obj->yaw = 0;
}

void invisible_obj42_update(struct Object *obj)
{
}

void invisible_obj42_destroy(struct Object *obj)
{
}

void lava_spout_init(struct Object *obj)
{
    obj->viewMargin = 6;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 10) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void waterfall_init(struct Object *obj)
{
    obj->viewMargin = 6;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 30) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void lava_spout_update(struct Object *obj)
{
    piece_anim_loop(obj->pieces, 0x100);
}

void waterfall_update(struct Object *obj)
{
    piece_anim_loop(obj->pieces, 0x100);
}

void scenery_anim_destroy(struct Object *obj)
{
}

#endif
