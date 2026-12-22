/* Shoots a racer up from the ground */
#include "object.h"
#include "animation.h"

struct LauncherData {
    /* 00 */ s32 racer;
    /* 04 */ s32 yaw;
    /* 08 */ s32 fired;
};

extern void camera_race_start(s32 mode);

void act_tnt_launcher(struct Object *obj)
{
    struct LauncherData *data = obj->data;
    struct Object *racer = gRacerObjects[data->racer];
    struct RacerData *racerData;

    if (data->fired == 0) {
        racerData = racer->data;
        if (racerData->flags & 0x80000) {
            racer->x = obj->x;
            racer->y = obj->y;
            racer->z = obj->z;
            racer->yaw = 0;
            racer->pitch = data->yaw;
            if (racerData->racer == gLocalPlayerIndex)
                obj_initialise(obj_new(42), 8);
            if (((struct RacerData *)racer->data)->racer == gLocalPlayerIndex)
                camera_race_start(5);
            obj_setup_sprite(obj, 73, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
            gSprites[obj->sprite].scale = 96;
            spr_set_shadow_size(obj->sprite);
            ((struct LauncherData *)obj->data)->fired = 1;
        }
    }
}
