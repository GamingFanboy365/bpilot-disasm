/* A coin or banana that can be picked up */
#include "object.h"

void init_banana(struct Object *obj)
{
    obj->flags = 5;
    obj_setup_sprite(obj, 45, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
    gSprites[obj->sprite].scale = 24;
    spr_set_shadow_size(obj->sprite);
    obj_set_hitbox(obj, 0, 0, 0, 1 << OBJ_HIT_SPHERE);
    obj_add_static_hit(obj);
}

void react_banana(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER || other->class == CLASS_COMPUTER)
        obj_free(obj);
}
