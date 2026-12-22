/* Camera modes of the race: along the path of a fly-by, and watching the racers who are still in the battle */
#include "racer.h"

#define CAMERA(obj) ((struct CameraData *)(obj)->data)

struct Vec3 {
    s32 x;
    s32 y;
    s32 z;
};

struct CamPoint {
    /* 00 */ struct Vec3 pos;
    /* 0C */ struct Vec3 angle;
    /* 18 */ s32 time;          /* ticks to the next point */
};

extern struct CamPoint gCamPath[32];
extern u32 gCamPathCount;
extern s32 gCamPathLoop;
extern s32 gCamPathSpline[4][6];
extern s32 gCamPathSegment;
extern s32 gCamPathTime;
extern u32 gCamPathStep;
extern s32 gCamPitch;
extern s32 gSpectateTimer;
extern s32 gSpectateRacer;

s32 cam_path_start(void);
void campan_start_seg(void);
void camera_chase(struct Object *camera, struct Object *racer);

/* Position and angle on the path for the next frame; 0 at its end */
s32 cam_path_eval(struct Vec3 *pos, struct Vec3 *angle)
{
    s32 i;
    u32 t;
    long long v;

    if (gCamPathSegment == gCamPathCount) {
        if (!gCamPathLoop)
            return 0;
        cam_path_start();
    }
    t = gCamPathTime * gCamPathStep;
    for (i = 0; i < 6; i++) {
        v = gCamPathSpline[3][i];
        v = (v * t >> 32) + gCamPathSpline[2][i];
        v = (v * t >> 32) + gCamPathSpline[1][i];
        v = (v * t >> 32) + gCamPathSpline[0][i];
        v >>= 1;
        switch (i) {
        case 0:
            pos->x = v;
            break;
        case 1:
            pos->y = v;
            break;
        case 2:
            pos->z = v;
            break;
        case 3:
            angle->x = v;
            break;
        case 4:
            angle->y = v;
            break;
        case 5:
            angle->z = v;
            break;
        }
    }
    gCamPathTime += 2;
    if (gCamPath[gCamPathSegment].time == gCamPathTime) {
        gCamPathSegment++;
        if (gCamPathSegment < gCamPathCount)
            campan_start_seg();
    }
    return 1;
}

/* mode 1 in the level, mode 2 around the plane */
void camera_flyby(struct Object *camera, struct Object *racer)
{
    struct Vec3 pos, angle;

    if (!cam_path_eval(&pos, &angle)) {
        CAMERA(camera)->mode = 0;
        if (CAMERA(camera)->flags & 1) {
            CAMERA(camera)->flags &= ~1;
            camera_chase(camera, racer);
        }
        return;
    }
    if (CAMERA(camera)->mode == 2) {
        s32 x = pos.x;

        pos.x = racer->x + (((s16)cos_fx(racer->pitch) * x) >> 12) + (((s16)sin_fx(racer->pitch) * pos.z) >> 12);
        pos.y = racer->y + pos.y;
        pos.z = racer->z + (((s16)cos_fx(racer->pitch) * pos.z) >> 12) - (((s16)sin_fx(racer->pitch) * x) >> 12);
        angle.y += racer->pitch;
        angle.x = gCamPitch;
        angle.z = 0;
    }
    camera->x = pos.x;
    camera->yaw = angle.x;
    camera->pitch = angle.y;
    camera->y = pos.y;
    camera->z = pos.z;
    camera->roll = angle.z;
    camera->speedZ = 0;
    camera->speedY = 0;
    camera->speedX = 0;
}

/* Stays with each racer for five seconds */
void camera_spectate_update(struct Object *camera)
{
    s32 i;

    if (gSpectateTimer <= 0) {
        gSpectateTimer = 300;
        for (i = 0; i < gRacePlayerCount; i++) {
            gSpectateRacer++;
            while (gSpectateRacer >= gRacePlayerCount)
                gSpectateRacer -= gRacePlayerCount;
            if (!bit_get(RACER_INFO(gRacerObjects[gSpectateRacer])->flags, 18)) {
                gRaceRegs.groundMinX = 0;
                gRaceRegs.groundMinZ = 0;
                gRaceRegs.groundMaxX = 0;
                gRaceRegs.groundMaxZ = 0;
                break;
            }
        }
    } else {
        gSpectateTimer -= 2;
    }
    camera_chase(camera, gRacerObjects[gSpectateRacer]);
}
