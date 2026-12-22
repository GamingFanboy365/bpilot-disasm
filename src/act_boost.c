/* A booster of the level, and the set-up of the pause menu */
#include "object.h"
#include "main.h"
#include "act_pause.h"

/* LevelObject.info */
struct BoosterInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 yaw;
    /* 02 */ u8 radius;
    /* 04 */ u16 id;
    /* 06 */ u16 next;          /* id of the next one in the chain */
    /* 08 */ s32 present;       /* in sky 0 */
    /* 0C */ s32 present2;      /* in sky 1 */
};

struct BoosterData {
    s32 id;
    s32 next;
};

void init_booster(struct Object *obj)
{
    const struct BoosterInfo *info;
    s32 sprite;

    if (race_flag_get(RACE_FADING)
        || !((gGameSetup.variant == 0 && ((const struct BoosterInfo *)obj->level->info)->present == 1)
             || (gGameSetup.variant == 1 && ((const struct BoosterInfo *)obj->level->info)->present2 == 1))) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    obj_setup_sprite(obj, 47, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
    sprite = obj->sprite;
    gSprites[sprite].scale = 60;
    spr_set_shadow_size(sprite);
    info = (const struct BoosterInfo *)obj->level->info;
    obj->pitch = (0x80 - info->yaw) << 8;
    obj_set_hitbox(obj, info->radius << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
    obj_add_static_hit(obj);
    ((struct BoosterData *)obj->data)->id = ((const struct BoosterInfo *)obj->level->info)->id;
    ((struct BoosterData *)obj->data)->next = ((const struct BoosterInfo *)obj->level->info)->next;
}

void act_booster(struct Object *obj)
{
}

void react_booster(struct Object *obj, struct Object *other)
{
}

void init_pause(struct Object *obj)
{
    obj->flags = 1 << OBJ_SCREEN | 3;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    gPauseState.state = 0;
    gPauseState.prevState = -1;
}
