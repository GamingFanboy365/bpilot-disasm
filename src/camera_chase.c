/* The camera behind the plane, fly-bys and the camera of the race start */
#include "racer.h"

extern u16 gRaceKeysHeld;
extern u16 gRaceKeysPressed;

#define CAMERA(obj) ((struct CameraData *)(obj)->data)

struct Vec3 {
    s32 x;
    s32 y;
    s32 z;
};

extern s32 gCamPitch;
extern s32 gCamDistance;
extern const struct Checkpoint *gLevelCheckpoints;
extern s32 gSpectateTimer;
extern s32 gSpectateRacer;
extern const struct Vec3 gRaceStartCamLook[9];
extern const struct Vec3 gRaceStartCamPos[9];

s32 cam_path_eval(struct Vec3 *pos, struct Vec3 *angle);
void cam_path_load(const void *path);
void cam_path_clear(void);
s32 cam_path_append(const struct Vec3 *pos, const struct Vec3 *angle);
s32 cam_path_start(void);
s32 cam_path_close_loop(void);
void cam_path_count_down_stub(void);
void camera_chase(struct Object *camera, struct Object *racer);

void camera_follow_vblank(void)
{
    struct Object *camera = gCamera;
    const struct Checkpoint *point = &gLevelCheckpoints[CAMERA(camera)->checkpoint];
    struct Object *racer = gRacerObjects[gLocalPlayerIndex];
    s32 dx, dy, dz, d, pitch;

    camera->x = point->x << 8;
    camera->y = point->y << 8;
    camera->z = point->z << 8;
    camera->prevX = camera->x;
    camera->prevY = camera->y;
    camera->prevZ = camera->z;
    dx = racer->x - camera->x;
    dy = racer->y - camera->y;
    dz = racer->z - camera->z;
    camera->pitch = ram_atan2(dx, dz);
    dx >>= 4;
    dy >>= 4;
    dz >>= 4;
    d = dx * dx + dz * dz;
    if (d > 0) {
        pitch = ram_atan2(-dy, isqrt(d));
        if ((u32)(pitch + 0x2000) <= 0x4000)
            camera->yaw = pitch;
        else if (pitch < -0x2000)
            camera->yaw = -0x2000;
        else if (pitch > 0x2000)
            camera->yaw = 0x2000;
    }
}

#define KEY_BIT_A 0
#define KEY_BIT_B 1
#define KEY_BIT_SELECT 2
#define KEY_BIT_RIGHT 4
#define KEY_BIT_LEFT 5
#define KEY_BIT_UP 6
#define KEY_BIT_DOWN 7
#define KEY_BIT_R 8
#define KEY_BIT_L 9

/* Camera mode 3: free flight that records a path (L adds a point, SELECT plays it). Nothing selects this mode. */

void camera_debug_fly(struct Object *camera)
{
    struct Vec3 pos, angle;

    if (bit_get(gRaceKeysPressed, KEY_BIT_SELECT) && cam_path_start()) {
        cam_path_close_loop();
        CAMERA(camera)->mode = 1;
    }
    if (bit_get(gRaceKeysPressed, KEY_BIT_L)) {
        pos.x = camera->x;
        pos.y = camera->y;
        pos.z = camera->z;
        angle.x = camera->yaw;
        angle.y = camera->pitch;
        angle.z = camera->roll;
        cam_path_append(&pos, &angle);
    }
    if (bit_get(gRaceKeysHeld, KEY_BIT_A)) {
        if (bit_get(gRaceKeysHeld, KEY_BIT_UP))
            camera->y += 0x100;
        if (bit_get(gRaceKeysHeld, KEY_BIT_DOWN))
            camera->y -= 0x100;
        if (bit_get(gRaceKeysHeld, KEY_BIT_LEFT)) {
            camera->x += (s16)cos_fx(camera->pitch) >> 2;
            camera->z -= (s16)sin_fx(camera->pitch) >> 2;
        }
        if (bit_get(gRaceKeysHeld, KEY_BIT_RIGHT)) {
            camera->x -= (s16)cos_fx(camera->pitch) >> 2;
            camera->z += (s16)sin_fx(camera->pitch) >> 2;
        }
    } else if (bit_get(gRaceKeysHeld, KEY_BIT_B)) {
        if (bit_get(gRaceKeysHeld, KEY_BIT_UP)) {
            camera->yaw += 0x80;
            if (camera->yaw > 0x2000)
                camera->yaw = 0x2000;
        }
        if (bit_get(gRaceKeysHeld, KEY_BIT_DOWN)) {
            camera->yaw -= 0x80;
            if (camera->yaw < -0x2000)
                camera->yaw = -0x2000;
        }
        if (bit_get(gRaceKeysHeld, KEY_BIT_LEFT))
            camera->pitch += 0x200;
        if (bit_get(gRaceKeysHeld, KEY_BIT_RIGHT))
            camera->pitch -= 0x200;
    } else {
        if (bit_get(gRaceKeysHeld, KEY_BIT_UP)) {
            camera->x += (s16)sin_fx(camera->pitch) >> 2;
            camera->z += (s16)cos_fx(camera->pitch) >> 2;
        }
        if (bit_get(gRaceKeysHeld, KEY_BIT_DOWN)) {
            camera->x -= (s16)sin_fx(camera->pitch) >> 2;
            camera->z -= (s16)cos_fx(camera->pitch) >> 2;
        }
        if (bit_get(gRaceKeysHeld, KEY_BIT_LEFT))
            camera->pitch += 0x200;
        if (bit_get(gRaceKeysHeld, KEY_BIT_RIGHT))
            camera->pitch -= 0x200;
    }
    if (bit_get(gRaceKeysPressed, KEY_BIT_R))
        cam_path_count_down_stub();
}

void camera_race_start(s32 phase)
{
    struct Object *camera, *racer;
    struct Vec3 pos, angle;
    const void *path;
    s32 i;

    switch (phase) {
    case 0:
        CAMERA(gCamera)->mode = 0;
        break;
    case 1:
        if (gGameSetup.variant == 1 || gGameSetup.variant == 4)
            path = gLevelHeaders[gGameSetup.level].introCamPaths[1];
        else if (gGameSetup.variant == 0 || gGameSetup.variant == 3)
            path = gLevelHeaders[gGameSetup.level].introCamPaths[0];
        else
            path = gLevelHeaders[gGameSetup.level].introCamPaths[0];
        cam_path_load(path);
        CAMERA(gCamera)->mode = 1;
        break;
    case 2:
        camera = gCamera;
        camera->yaw = 0;
        camera->pitch = gRacerObjects[gLocalPlayerIndex]->pitch;
        camera->roll = 0;
        CAMERA(camera)->swing = 0;
        for (i = 0; i < 12; i++)
            camera_chase(camera, gRacerObjects[gLocalPlayerIndex]);
        CAMERA(camera)->mode = 1;
        CAMERA(camera)->flags |= 1;
        cam_path_clear();
        for (i = 0; i < 9; i++)
            cam_path_append(&gRaceStartCamLook[i], &gRaceStartCamPos[i]);
        racer = gRacerObjects[gLocalPlayerIndex];
        pos.x = (((s16)cos_fx(racer->pitch) * (camera->x - racer->x)) >> 12)
              - (((s16)sin_fx(racer->pitch) * (camera->z - racer->z)) >> 12);
        pos.y = camera->y - racer->y;
        pos.z = (((s16)cos_fx(racer->pitch) * (camera->z - racer->z)) >> 12)
              + (((s16)sin_fx(racer->pitch) * (camera->x - racer->x)) >> 12);
        angle.x = camera->yaw;
        angle.y = angle.z = 0;
        cam_path_append(&pos, &angle);
        cam_path_append(&pos, &angle);
        CAMERA(camera)->mode = 2;
        cam_path_start();
        break;
    case 3:
        CAMERA(gCamera)->mode = 3;
        break;
    case 4:
        CAMERA(gCamera)->mode = 4;
        break;
    case 5:
        CAMERA(gCamera)->mode = 5;
        break;
    case 6:
        CAMERA(gCamera)->mode = 6;
        break;
#ifndef VERSION_PROTO
    case 7:
        CAMERA(gCamera)->mode = 7;
        gSpectateRacer = gLocalPlayerIndex;
        gSpectateTimer = 240;
        break;
#endif
    }
}
