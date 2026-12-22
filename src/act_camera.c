/* The camera */
#include "object.h"
#include "main.h"
#include "game.h"

/* A place from which the end of a race is watched */
struct Checkpoint {
    /* 00 */ s16 x;
    /* 02 */ s16 y;
    /* 04 */ s16 z;
    /* 06 */ s16 next;
    /* 08 */ s32 unk8;
};

extern s32 gCamPitch;
extern s32 gCamDistance;
extern const struct Checkpoint *gLevelCheckpoints;
extern s32 gLevelCheckpointCount;

extern void camera_chase(struct Object *obj, struct Object *target);
extern void cam_path_clear(void);

void init_camera(struct Object *obj)
{
    const s32 *checkpoints;

    obj->flags = 5;
    obj->class = 3;
    obj->yaw = 0xA00;
    obj->pitch = gRacerObjects[gLocalPlayerIndex]->pitch;
    obj->roll = 0;
    ((struct CameraData *)obj->data)->mode = 0;
    camera_chase(obj, gRacerObjects[gLocalPlayerIndex]);
    cam_path_clear();
    gCamPitch = 0x34C;
    gCamDistance = 0xD00;
    ((struct CameraData *)gCamera->data)->checkpoint = 0;
    if (gGameSetup.variant == 1)
        checkpoints = gLevelHeaders[gGameSetup.level].checkpoints2;
    else
        checkpoints = gLevelHeaders[gGameSetup.level].checkpoints;
    gLevelCheckpointCount = *checkpoints++;
    gLevelCheckpoints = (const struct Checkpoint *)checkpoints;
}

extern void camera_spectate_update(struct Object *obj);
extern void camera_flyby(struct Object *obj, struct Object *target);
extern void camera_debug_fly(struct Object *obj);

void act_camera(struct Object *obj)
{
    switch (((struct CameraData *)obj->data)->mode) {
#ifndef VERSION_PROTO
    case 7:
        camera_spectate_update(obj);
        break;
#endif
    case 0:
        camera_chase(obj, gRacerObjects[gLocalPlayerIndex]);
        break;
    case 1:
    case 2:
        camera_flyby(obj, gRacerObjects[gLocalPlayerIndex]);
        break;
    case 3:
        camera_debug_fly(obj);
        break;
    case 4:
    {
        struct Object *racer = gRacerObjects[gLocalPlayerIndex];
        if (gLevelCheckpointCount > 0) {
            struct CameraData *data = obj->data;
            const struct Checkpoint *point = &gLevelCheckpoints[data->checkpoint];
            s32 next = point->next;
            const struct Checkpoint *nextPoint = &gLevelCheckpoints[next];
            s32 x = racer->x >> 8;
            s32 z = racer->z >> 8;
            s32 dx = x - point->x;
            s32 dz = z - point->z;
            u32 distance = dx * dx + dz * dz;
            u32 nextDistance;

            dx = x - nextPoint->x;
            dz = z - nextPoint->z;
            nextDistance = dx * dx + dz * dz;
            if (distance > nextDistance)
                data->checkpoint = next;
        }
        break;
    }
    case 5:
    {
        struct Object *racer = gRacerObjects[gLocalPlayerIndex];
        obj->x = racer->x;
        obj->y = racer->y;
        obj->z = racer->z;
        obj->yaw = racer->yaw;
        obj->pitch = racer->pitch;
        break;
    }
    case 6:
        break;
    }
}
