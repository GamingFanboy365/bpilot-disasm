/* A zinger that flies in curves around its place */
#include "object.h"
#include "main.h"

/* LevelObject.info */
struct ZingerInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 sprite;
    /* 02 */ u16 scale;         /* 0: 48 */
    /* 04 */ u8 solid;
};

struct ZingerData {
    /* 00 */ s32 phase;
    /* 04 */ s32 speedX;
    /* 08 */ s32 speedY;
    /* 0C */ s32 speedZ;
    /* 10 */ s32 sizeX;
    /* 14 */ s32 sizeY;
    /* 18 */ s32 sizeZ;
};

void init_zinger(struct Object *obj)
{
    s32 scale;

    obj->flags = 1;
    scale = ((const struct ZingerInfo *)obj->level->info)->scale;
    if (scale == 0)
        scale = 48;
    obj_setup_sprite(obj, ((const struct ZingerInfo *)obj->level->info)->sprite,
                     SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
    gSprites[obj->sprite].scale = scale * 4;
    spr_set_shadow_size(obj->sprite);
    ((struct ZingerData *)obj->data)->phase = rng_b_u16();
    ((struct ZingerData *)obj->data)->sizeX = rng_b_u16() >> 14;
    ((struct ZingerData *)obj->data)->sizeY = rng_b_u16() >> 14;
    ((struct ZingerData *)obj->data)->sizeZ = rng_b_u16() >> 14;
    ((struct ZingerData *)obj->data)->speedX = rng_b_u16() >> 7;
    ((struct ZingerData *)obj->data)->speedY = rng_b_u16() >> 7;
    ((struct ZingerData *)obj->data)->speedZ = rng_b_u16() >> 7;
    if (((const struct ZingerInfo *)obj->level->info)->solid) {
        obj_set_hitbox(obj, 0, 0, 0, 1 << OBJ_HIT_SPHERE);
        obj_add_vector_hit(obj);
    }
}

void act_zinger(struct Object *obj)
{
    struct ZingerData *data = obj->data;
    s32 phase = data->phase;

    obj->speedX = ((s16)sin_fx((s16)(phase + gRaceTicks * data->speedX)) * data->sizeX >> 4) + (obj->level->x << 8) - obj->x;
    obj->speedY = (((s16)sin_fx((s16)(phase + gRaceTicks * data->speedY)) + 0x1000) * data->sizeY >> 4) + (obj->level->y << 8) - obj->y;
    obj->speedZ = ((s16)sin_fx((s16)(phase + gRaceTicks * data->speedZ)) * data->sizeZ >> 4) + (obj->level->z << 8) - obj->z;
    spr_set_shadow_size(obj->sprite);
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
}

void react_zinger(struct Object *obj, struct Object *other)
{
}
