/* The sparks on a racer struck by lightning */
#include "racer.h"
#include "weapon.h"

/* Object.data */
struct Electric {
    /* 00 */ s32 unk0;
    /* 04 */ s32 racer;
};

void init_electric(struct Object *obj)
{
    obj->flags = 1;
    obj_setup_sprite(obj, 0x38, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = 0x28;
}

void act_electric(struct Object *obj)
{
    struct Object *racer = gRacerObjects[((struct Electric *)obj->data)->racer];

    obj->x = racer->x;
    obj->y = racer->y;
    obj->z = racer->z;
    if (gAnims[gSprites[obj->sprite].anim & 0x7FFF].flags & 1)
        obj_free(obj);
}
