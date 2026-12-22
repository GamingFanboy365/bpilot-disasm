/* The blue zinger follows the middle of the track until it is near the leader */
#include "racer.h"
#include "weapon.h"
#include "act_race_monitor.h"

/* The place on the track ahead of the zinger, where its path begins */
void blue_zinger_set_velocity(struct Object *obj)
{
    const struct TrackNode *node, *next, *after;
    s32 index, last;
    s32 angle = obj->pitch;
    s32 cos = (s16)cos_fx(angle);
    s32 sin = (s16)sin_fx(angle);
    s32 x, z;
    s32 dx, dz, a, b, nx, nz, d, found;

    dx = sin * 20000;
    dz = cos * 20000;
    dx >>= 12;
    dz >>= 12;
    x = obj->x + dx;
    z = obj->z + dz;
    node = &gTrackNodes[BLUE_ZINGER(obj)->startNode];
    index = node->next;
    next = &gTrackNodes[index];
    found = 0;
    do {
        nx = node->normalX;
        nz = node->normalZ;
        d = node->distance;
        a = (x * nx >> 8) + (z * nz >> 8) + d;
        nx = next->normalX;
        nz = next->normalZ;
        d = next->distance;
        b = (x * nx >> 8) + (z * nz >> 8) + d;
        if (a >= 0 && b <= 0) {
            found = 1;
        } else {
            node = &gTrackNodes[index];
            index = next->next;
            next = &gTrackNodes[index];
        }
    } while (!found);
    last = next->next;
    after = &gTrackNodes[last];
    BLUE_ZINGER(obj)->pathX[0] = node->x << 8;
    BLUE_ZINGER(obj)->pathX[1] = x;
    BLUE_ZINGER(obj)->pathX[2] = next->x << 8;
    BLUE_ZINGER(obj)->pathX[3] = after->x << 8;
    BLUE_ZINGER(obj)->pathZ[0] = node->z << 8;
    BLUE_ZINGER(obj)->pathZ[1] = z;
    BLUE_ZINGER(obj)->pathZ[2] = next->z << 8;
    BLUE_ZINGER(obj)->pathZ[3] = after->z << 8;
    BLUE_ZINGER(obj)->node = last;
    BLUE_ZINGER(obj)->pathFirst = 0;
    BLUE_ZINGER(obj)->pathTime = 0;
}

/* Turns towards a point that runs ahead along the track */
void blue_zinger_steer(struct Object *obj)
{
    s32 t = BLUE_ZINGER(obj)->pathTime;
    s32 first = BLUE_ZINGER(obj)->pathFirst;
    s32 x0, x1, x2, x3, x, z, dx, dz, accel;
    const struct TrackNode *node;

    x0 = BLUE_ZINGER(obj)->pathX[first];
    x1 = BLUE_ZINGER(obj)->pathX[(first + 1) % 4];
    x2 = BLUE_ZINGER(obj)->pathX[(first + 2) % 4];
    x3 = BLUE_ZINGER(obj)->pathX[(first + 3) % 4];
    x = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    x0 = BLUE_ZINGER(obj)->pathZ[first];
    x1 = BLUE_ZINGER(obj)->pathZ[(first + 1) % 4];
    x2 = BLUE_ZINGER(obj)->pathZ[(first + 2) % 4];
    x3 = BLUE_ZINGER(obj)->pathZ[(first + 3) % 4];
    z = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    dx = (x - obj->x) >> 8;
    dz = (z - obj->z) >> 8;
    accel = (dx * dx >> 8) + (dz * dz >> 8) > 50 ? -0x20 : 0x20;
    if (BLUE_ZINGER(obj)->pathSpeed + BLUE_ZINGER(obj)->pathSpeed + accel * 2 > 0)
        BLUE_ZINGER(obj)->pathTime += BLUE_ZINGER(obj)->pathSpeed + BLUE_ZINGER(obj)->pathSpeed + accel * 2;
    if (BLUE_ZINGER(obj)->pathTime > 0xFFF) {
        node = &gTrackNodes[BLUE_ZINGER(obj)->node];
        node = &gTrackNodes[node->next];
        BLUE_ZINGER(obj)->node = gTrackNodes[BLUE_ZINGER(obj)->node].next;
        BLUE_ZINGER(obj)->pathX[BLUE_ZINGER(obj)->pathFirst] = node->x << 8;
        BLUE_ZINGER(obj)->pathZ[BLUE_ZINGER(obj)->pathFirst] = node->z << 8;
        BLUE_ZINGER(obj)->pathFirst = (BLUE_ZINGER(obj)->pathFirst + 1) % 4;
        BLUE_ZINGER(obj)->pathTime = 0;
        BLUE_ZINGER(obj)->progress++;
    }
    BLUE_ZINGER(obj)->pathSpeed += accel * 2;
    if (BLUE_ZINGER(obj)->pathSpeed < 0)
        BLUE_ZINGER(obj)->pathSpeed = 0;
    dx = x - obj->x;
    dz = z - obj->z;
    obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
    obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
}
