/* Boosters that take over the plane for a while, switched on by a balloon */
#include "object.h"
#include "animation.h"
#include "gamesfx.h"

/* LevelObject.info */
struct BoosterAutopilotInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 yaw;
    /* 02 */ u8 radius;
    /* 04 */ u16 duration;      /* ticks */
    /* 06 */ u8 id;
    /* 08 */ s32 present;       /* in sky 0 */
    /* 0C */ s32 present2;      /* in sky 1 */
};

struct BoosterAutopilotData {
    /* 00 */ s32 id;
    /* 04 */ s32 active;
    /* 08 */ s32 timer;
    /* 0C */ s32 used;
};

#define DATA(obj) ((struct BoosterAutopilotData *)(obj)->data)
#define INFO(obj) ((const struct BoosterAutopilotInfo *)(obj)->level->info)

extern s32 gBoosterAutopilotNext;
extern s32 gBoosterAutopilotOwner;

void player_touch_booster_autopilot(struct Object *obj);

void init_booster_autopilot(struct Object *obj)
{
    const struct BoosterAutopilotInfo *info;
    struct BoosterAutopilotData *data;

    gBoosterAutopilotNext = -1;
    gBoosterAutopilotOwner = -1;
    if (!((gGameSetup.variant == 0 && INFO(obj)->present == 1) || (gGameSetup.variant == 1 && INFO(obj)->present2 == 1))) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    info = (const struct BoosterAutopilotInfo *)obj->level->info;
    obj->pitch = (0x80 - info->yaw) << 8;
    data = obj->data;
    data->active = 0;
    data->id = info->id;
}

void act_booster_autopilot(struct Object *obj)
{
    if (!DATA(obj)->active && DATA(obj)->id == gBoosterAutopilotNext) {
        s32 sprite;

        obj_setup_sprite(obj, 49, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
        sprite = obj->sprite;
        gSprites[sprite].scale = 60;
        spr_set_shadow_size(sprite);
        obj_set_hitbox(obj, INFO(obj)->radius << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
        obj_add_static_hit(obj);
        DATA(obj)->active = 1;
        DATA(obj)->used = 0;
        DATA(obj)->timer = INFO(obj)->duration;
    } else if (DATA(obj)->active && DATA(obj)->id == gBoosterAutopilotNext) {
        if (DATA(obj)->timer != 0) {
            if (DATA(obj)->timer - 2 > 0) {
                DATA(obj)->timer -= 2;
            } else {
                DATA(obj)->timer = 0;
                gBoosterAutopilotNext = -1;
                if (((struct RacerData *)gRacerObjects[gBoosterAutopilotOwner]->data)->racer == gLocalPlayerIndex)
                    gamesfx_play(0xE4, 127, 0x10000, 1, -1, 0);
                obj_destroy_sprite(obj);
                obj_remove_static_hit(obj);
                DATA(obj)->active = 0;
            }
        }
    } else if (DATA(obj)->active && DATA(obj)->id != gBoosterAutopilotNext) {
        obj_destroy_sprite(obj);
        obj_remove_static_hit(obj);
        DATA(obj)->active = 0;
    }
}

void react_booster_autopilot(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER && !DATA(obj)->used
        && !(((struct RacerData *)other->data)->flags & 0x190)) {
        if (((struct RacerData *)other->data)->racer != gBoosterAutopilotOwner
            && gBoosterAutopilotOwner == gLocalPlayerIndex)
            gamesfx_play(0xE4, 127, 0x10000, 1, -1, 0);
        player_touch_booster_autopilot(other);
        DATA(obj)->used = 1;
        gBoosterAutopilotNext = -1;
        gBoosterAutopilotOwner = -1;
    }
}

void booster_autopilot_set(s32 id, s32 racer)
{
    gBoosterAutopilotNext = id;
    gBoosterAutopilotOwner = racer;
}

void init_class48_flag(struct Object *obj)
{
    obj->flags = 1;
}
