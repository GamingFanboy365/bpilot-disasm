/* Blue boosters: each one touched switches on the next */
#include "object.h"
#include "animation.h"
#include "gamesfx.h"

/* LevelObject.info */
struct BoosterBlueInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 yaw;
    /* 02 */ u8 radius;
    /* 04 */ u16 duration;      /* ticks */
    /* 06 */ u16 boostTime;
    /* 08 */ u8 id;
    /* 09 */ s8 next;           /* id of the booster this one switches on */
    /* 0C */ s32 present;       /* in sky 0 */
    /* 10 */ s32 present2;      /* in sky 1 */
    /* 14 */ u8 stunt;
    /* 18 */ s32 first;         /* starts a chain */
};

struct BoosterBlueData {
    /* 00 */ s32 id;
    /* 04 */ s32 next;
    /* 08 */ s32 active;
    /* 0C */ s32 boostTime;
    /* 10 */ s32 timer;
    /* 14 */ s32 stunt;
    /* 18 */ s32 first;
    /* 1C */ s32 used;
};

#define DATA(obj) ((struct BoosterBlueData *)(obj)->data)
#define INFO(obj) ((const struct BoosterBlueInfo *)(obj)->level->info)

extern s32 gBoosterBlueNext;
extern s32 gBoosterBlueOwner;

void player_touch_booster_blue(struct Object *obj, struct Object *booster);
void booster_blue_set(s32 id, s32 racer);

void init_booster_blue(struct Object *obj)
{
    const struct BoosterBlueInfo *info;
    struct BoosterBlueData *data;

    gBoosterBlueNext = -1;
    gBoosterBlueOwner = -1;
    if (!((gGameSetup.variant == 0 && INFO(obj)->present == 1) || (gGameSetup.variant == 1 && INFO(obj)->present2 == 1))) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    info = (const struct BoosterBlueInfo *)obj->level->info;
    obj->pitch = (0x80 - info->yaw) << 8;
    data = obj->data;
    data->id = info->id;
    data->next = info->next;
    data->active = 0;
    data->boostTime = info->boostTime;
    data->stunt = info->stunt;
    data->first = info->first;
}

void act_booster_blue(struct Object *obj)
{
    if (!DATA(obj)->active && DATA(obj)->id == gBoosterBlueNext) {
        s32 sprite;

        obj_setup_sprite(obj, 48, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
        sprite = obj->sprite;
        gSprites[sprite].scale = 60;
        spr_set_shadow_size(sprite);
        obj_set_hitbox(obj, INFO(obj)->radius << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
        obj_add_static_hit(obj);
        DATA(obj)->active = 1;
        DATA(obj)->used = 0;
        DATA(obj)->timer = INFO(obj)->duration;
    } else if (DATA(obj)->active && DATA(obj)->id == gBoosterBlueNext) {
        if (DATA(obj)->timer != 0) {
            if (DATA(obj)->timer - 2 > 0) {
                DATA(obj)->timer -= 2;
            } else {
                DATA(obj)->timer = 0;
                gBoosterBlueNext = -1;
                if (((struct RacerData *)gRacerObjects[gBoosterBlueOwner]->data)->racer == gLocalPlayerIndex)
                    gamesfx_play(0xE4, 127, 0x10000, 1, -1, 0);
                obj_destroy_sprite(obj);
                obj_remove_static_hit(obj);
                DATA(obj)->active = 0;
            }
        }
    } else if (DATA(obj)->active && DATA(obj)->id != gBoosterBlueNext) {
        obj_destroy_sprite(obj);
        obj_remove_static_hit(obj);
        DATA(obj)->active = 0;
    }
}

void booster_blue_set(s32 id, s32 racer)
{
    gBoosterBlueNext = id;
    gBoosterBlueOwner = racer;
}

void react_booster_blue(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER && !DATA(obj)->used) {
        if (DATA(obj)->first) {
            if (((struct RacerData *)other->data)->racer != gBoosterBlueOwner && gBoosterBlueOwner == gLocalPlayerIndex)
                gamesfx_play(0xE4, 127, 0x10000, 1, -1, 0);
            ((struct RacerData *)other->data)->boosterChain = 0;
            player_touch_booster_blue(other, obj);
            DATA(obj)->used = 1;
            booster_blue_set(DATA(obj)->next, ((struct RacerData *)other->data)->racer);
        } else if (((struct RacerData *)other->data)->racer == gBoosterBlueOwner) {
            ((struct RacerData *)other->data)->boosterChain++;
            player_touch_booster_blue(other, obj);
            DATA(obj)->used = 1;
            booster_blue_set(DATA(obj)->next, ((struct RacerData *)other->data)->racer);
        }
    }
}
