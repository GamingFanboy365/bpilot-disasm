/* Sound effects of the race */
#include "racer.h"

/* The pitch as heard by the listener, from how much nearer the source came within a frame */
s32 sfx_doppler(struct Object *listener, struct Object *source, s32 pitch)
{
    s32 dx, dy, dz, before, now, speed;

    dx = (source->prevX - listener->prevX) >> 4;
    dy = (source->prevY - listener->prevY) >> 4;
    dz = (source->prevZ - listener->prevZ) >> 4;
    before = isqrt(dx * dx + dy * dy + dz * dz);
    dx = (source->x - listener->x) >> 4;
    dy = (source->y - listener->y) >> 4;
    dz = (source->z - listener->z) >> 4;
    now = isqrt(dx * dx + dy * dy + dz * dz);
    before >>= 1;
    now >>= 1;
    before -= now; before <<= 4;
    speed = sdiv((before + 3500) << 8, 3500 - before);
    speed = pitch * speed >> 8;
    if (speed > 0x40000)
        speed = 0x40000;
    else if (speed < 0)
        speed = 0;
    return speed;
}

/* Which plane is near enough to the player for an engine sound */
void act_sfx(struct Object *obj)
{
    struct Object *player, *nearest, *racer;
    s32 i, distance, d, dx, dy, dz;

    if (gGameSetup.phase == 7) {
        player = gRacerObjects[gLocalPlayerIndex];
        distance = 0x800;
        nearest = NULL;
        for (i = 0; i < gGameSetup.racerCount; i++) {
            if (i != gLocalPlayerIndex) {
                racer = gRacerObjects[i];
                dx = (racer->x - player->x) >> 8;
                dy = (racer->y - player->y) >> 8;
                dz = (racer->z - player->z) >> 8;
                d = dx * dx + dy * dy + dz * dz;
                if (d < distance) {
                    nearest = racer;
                    distance = d;
                }
            }
        }
        if (nearest != NULL) {
            RACER_INFO(nearest)->distance = distance;
            RACER_INFO(nearest)->isAudible = 1;
        }
    } else if (((struct CameraData *)gCamera->data)->mode == 4) {
        player = gRacerObjects[gLocalPlayerIndex];
        dx = (player->x - gCamera->x) >> 8;
        dy = (player->y - gCamera->y) >> 8;
        dz = (player->z - gCamera->z) >> 8;
        d = dx * dx + dy * dy + dz * dz;
        if (d <= 0xFFFF) {
            RACER_INFO(player)->distance = d;
            RACER_INFO(player)->isAudible = 1;
        }
    }
}
