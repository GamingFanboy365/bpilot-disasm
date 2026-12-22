/* The camera of a player who has finished */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_camera.h"

#define KEY_A 1
#define KEY_UP 0x40
#define KEY_DOWN 0x80

extern struct RaceMode gGameMode;
extern u8 gLinkActive;
extern s32 (*gAtan2Func)(s32 y, s32 x);

extern void player_get_keys(s32 input, s32 *count, u16 **held, u16 **pressed);
extern void race_set_state(s32 state);
extern void camera_set_pos(s32 x, s32 y, s32 z);
extern void camera_set_target(struct Object *obj);
extern void camera_set_mode2(s32 mode);
extern void camera_start(s32 mode);

/* A ends the race, in a link race only when all have finished; up and down choose the plane to watch.
   The cameras of the course take over when that plane comes near one. */
void camera_spectate_update(void)
{
    s32 count;
    u16 *held, *pressed;
    struct Player *player;
    struct CameraSpot *spot;
    s32 keys, j, i, n, done, best, bestSpot, x, z, px, pz;
    u8 up, down;

    switch (gGameMode.mode) {
    case 1:
    case 4:
    case 8:
    case 0x10:
        break;
    case 2:
    case 0x20:
    case 0x40:
    case 0x80:
    default:
        return;
    }
    player = gPlayerObjects[gGameMode.myLinkId]->u.player;
    if (!player->finished)
        return;
    player_get_keys(player->input, &count, &held, &pressed);
    up = 0;
    down = 0;
    done = 0;
    for (i = 0; i < count; i++) {
        keys = held[i];
        keys = pressed[i];
        if (keys & KEY_UP)
            up++;
        if (keys & KEY_DOWN)
            down++;
        if (keys & KEY_A)
            done = 1;
    }
    if (gLinkActive) {
        done = 0;
        for (i = 0; i < gGameMode.playerCount; i++) {
            struct Object *obj = gPlayerObjects[i];

            if (obj->u.player->ai == 0 && obj->u.player->finished == 0) {
                done = 0;
                break;
            }
            player_get_keys(obj->u.player->input, &count, &held, &pressed);
            for (count--; count != -1; count--) {
                keys = *held++;
                keys = *pressed++;
                if (keys & KEY_A)
                    done = 1;
            }
        }
    }
    if (gRaceState->state == 2) {
        if (done) {
            gRaceState->nextMode = 0;
            race_set_state(5);
        } else {
            for (n = 0; n < gGameMode.racerCount; n++) {
                if (gPlayerObjects[n] == gCamera.target)
                    break;
            }
            if (up) {
                n--;
                do {
                    if (n < 0)
                        n += gGameMode.racerCount;
                } while (gPlayerObjects[n] == NULL);
                camera_set_target(gPlayerObjects[n]);
                camera_set_mode2(CAM_BEHIND);
                camera_start(2);
            } else if (down) {
                n++;
                do {
                    if (n >= gGameMode.racerCount)
                        n -= gGameMode.racerCount;
                } while (gPlayerObjects[n] == NULL);
                camera_set_target(gPlayerObjects[n]);
                camera_set_mode2(CAM_BEHIND);
                camera_start(2);
            }
        }
    }
    best = 0x7FFFFFFF;
    bestSpot = -1;
    px = gCamera.targetPos.x;
    pz = gCamera.targetPos.z;
    x = px >> 8;
    z = pz >> 8;
    spot = gCamera.spots;
    for (j = 0; j < gCamera.spotCount; spot++, j++) {
        s32 dx = x - spot->x;
        s32 dz = z - spot->z;
        s32 dist = dx * dx + dz * dz;

        if (dist < spot->radius * spot->radius && dist < best) {
            s32 angle = gAtan2Func(-dz, dx) >> 8;

            if ((angle >= spot->angleFrom && angle < spot->angleTo) || spot->angleFrom == spot->angleTo) {
                best = dist;
                bestSpot = j;
            }
        }
    }
    if (bestSpot != -1) {
        if (gCamera.spot != bestSpot) {
            camera_set_pos(gCamera.spots[bestSpot].x << 8, gCamera.spots[bestSpot].height << 8, gCamera.spots[bestSpot].z << 8);
            camera_set_mode2(CAM_LOOK_AT);
            camera_start(2);
            gCamera.spot = bestSpot;
        }
    } else {
        if (gCamera.spot != -1) {
            camera_set_mode2(CAM_BEHIND);
            camera_start(2);
            gCamera.spot = -1;
        }
    }
}
#endif
