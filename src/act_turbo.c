/* The puffs of a boost */
#include "racer.h"
#include "weapon.h"

/* Object.data */
struct Turbo {
    /* 00 */ s32 unk0[2];
    /* 08 */ s32 racer;
    /* 0C */ s32 kind;
};
#define TURBO(obj) ((struct Turbo *)(obj)->data)

/* Behind the racer, at its speed and a bit */
void init_turbo(struct Object *obj)
{
    struct Object *racer;
    s32 angle, sin, cos, x, z;

    obj->flags = 1;
    if (TURBO(obj)->kind == 0)
        obj_setup_sprite(obj, 0x35, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    else if (TURBO(obj)->kind == 1)
        obj_setup_sprite(obj, 0x36, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    else if (TURBO(obj)->kind == 2)
        obj_setup_sprite(obj, 0x37, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = 30;
    racer = gRacerObjects[TURBO(obj)->racer];
    angle = racer->pitch;
    cos = (s16)cos_fx(angle);
    sin = (s16)sin_fx(angle);
    x = sin * 600;
    z = cos * 600;
    obj->x = racer->x - (x >> 12);
    obj->y = racer->y;
    obj->z = racer->z - (z >> 12);
    obj->speedX = racer->speedX + ((s32)rng_a_u16() >> 9);
    obj->speedY = racer->speedY + ((s32)rng_a_u16() >> 9);
    obj->speedZ = racer->speedZ + ((s32)rng_a_u16() >> 9);
}

void act_turbo(struct Object *obj)
{
    s32 x = obj->speedX * 0xDDDD >> 16;
    s32 y = obj->speedY * 0xDDDD >> 16;
    s32 z = obj->speedZ * 0xDDDD >> 16;

    obj->x += x;
    obj->y += y;
    obj->z += z;
    obj->speedX = x;
    obj->speedY = y;
    obj->speedZ = z;
    if (gAnims[gSprites[obj->sprite].anim & 0x7FFF].flags & 1)
        obj_free(obj);
}
