/* The camera behind the plane */
#include "racer.h"

#define CAMERA(obj) ((struct CameraData *)(obj)->data)

extern s32 gCamPitch;
extern s32 gCamDistance;
extern vu32 gRaceFlags;
extern s16 ram_atan2(s32 x, s32 y) MATH_CODE;

/* The position as a vector (see weapon.h): with the plain field the compiler loads it before the store above it */
struct Vec {
    s32 x;
    s32 y;
    s32 z;
};
#define POS(obj) ((struct Vec *)&(obj)->x)

/* Brings the angle beside the plane a bit nearer to the target */
static inline void swing_to(struct CameraData *data, s32 target, s32 shift)
{
    data->swing += (angle_diff_iwram(target, data->swing) + 16) >> shift;
}

void camera_chase(struct Object *camera, struct Object *racer)
{
    s32 distance, yaw;
    s16 angle;

    if (racer->class == CLASS_PLAYER) {
        struct RacerInfo *info = RACER_INFO(racer);

        if (bit_get(info->flags, BIT_OF(RACER_AUTOPILOT))) {
            /* the camera looks at the plane instead of the way it flies */
            struct CameraData *data;
            s32 look;

            camera->pitch = info->cameraHeading;
            distance = 9000 + (info->cameraDistance * 9000 >> 16);
            data = CAMERA(camera);
            swing_to(data, 0, 3);
            swing_to(data, 0, 3);
            angle = data->swing + camera->pitch;
            camera->x = racer->x - ((s16)sin_fx(angle) * distance >> 12);
            camera->y = info->cameraHeight + gCamDistance;
            camera->z = racer->z - ((s16)cos_fx(angle) * distance >> 12);
            look = ram_atan2(camera->y - POS(racer)->y, distance);
            gRaceFlags;         /* read and not used, also in the ROM */
            camera->yaw -= (camera->yaw - look) >> 4;
        } else {
            struct RacerInfo *info2;
            struct CameraData *data;
            s32 swing;

            camera->pitch = info->cameraHeading;
            yaw = info->cameraYaw + gCamPitch;
            if (yaw < -2000)
                yaw = -2000;
            else if (yaw > 2000)
                yaw = 2000;
            camera->yaw -= (camera->yaw - yaw) >> 4;
            info2 = RACER_INFO(racer);
            distance = 9000 + (info2->cameraDistance * 9000 >> 16);
            swing = -(info2->lean * 0x4000 >> 16);
            data = CAMERA(camera);
            swing_to(data, swing, 5);
            swing_to(data, swing, 5);
            angle = data->swing + camera->pitch;
            camera->x = racer->x - ((s16)sin_fx(angle) * distance >> 12);
            camera->y = info2->cameraShakeY + gCamDistance + info2->cameraHeight;
            camera->z = racer->z - ((s16)cos_fx(angle) * distance >> 12);
        }
    } else if (racer->class == CLASS_BATTLE_PLAYER || racer->class == CLASS_BATTLE_COMPUTER) {
        struct RacerInfo *info;

        camera->pitch = RACER_INFO(racer)->cameraHeading;
        yaw = RACER_INFO(racer)->cameraYaw + gCamPitch;
        if (yaw < -2000)
            yaw = -2000;
        else if (yaw > 2000)
            yaw = 2000;
        gRaceFlags;
        camera->yaw -= (camera->yaw - yaw) >> 4;
        info = RACER_INFO(racer);
        distance = 9000 + (info->cameraDistance * 9000 >> 16);
        angle = CAMERA(camera)->swing + camera->pitch;
        camera->x = info->followX - ((s16)sin_fx(angle) * distance >> 12);
        camera->y = gCamDistance;
        camera->z = info->followZ - ((s16)cos_fx(angle) * distance >> 12);
    }
}
