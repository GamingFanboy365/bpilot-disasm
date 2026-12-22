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
