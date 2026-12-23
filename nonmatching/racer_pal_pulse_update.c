/* One step of the colours of a racer that go back and forth. Does the same as the ROM; at the start the address of
 * gRacerPulse goes through r0 and not r2, and in the loop red is loaded last instead of before green. */
#include "racer.h"

/* as in src/animation.c */
struct PulseColor {
    s16 r, g, b;
    s16 dr, dg, db;
};

struct RacerPulse {
    /* 00 */ s32 accel;         /* set once, near the end */
    /* 04 */ s32 phase;         /* 26 bits */
    /* 08 */ s32 speed;
    /* 0C */ struct PulseColor colors[16];
    /* CC */ u16 palette[16];
};

extern struct RacerPulse gRacerPulse[8];

void racer_pal_pulse_update(struct Object *obj)
{
    s32 racer = RACER_INFO(obj)->index;
    s32 t = (s16)sin_fx((u32)(gRacerPulse[racer].phase << 6) >> 17);
    const struct PulseColor *color, *first;
    u16 *dst, *palette;
    s32 i, r, g, b, time, half, end, way, phase;

    t = t * t >> 12;
    first = gRacerPulse[racer].colors;
    palette = gRacerPulse[racer].palette;
    dst = palette;
    color = first;
    for (i = 0; i < 16; i++) {
        b = color->b;
        g = color->g;
        r = color->r;
        r += t * color->dr >> 12;
        g += t * color->dg >> 12;
        b += t * color->db >> 12;
        r >>= 10;
        g >>= 10;
        b >>= 10;
        *dst++ = b << 10 | g << 5 | r;
        color++;
    }
    /* so that the phase ends where it should when the time is up */
    time = RACER_INFO(obj)->invincibleTimer;
    if (time < 120 && gRacerPulse[racer].accel == 0) {
        end = gRacerPulse[racer].phase + 0x20000000;
        way = gRacerPulse[racer].speed * time;
        half = time * time;
        gRacerPulse[racer].accel = sdiv(end - way, half >> 1);
    }
    phase = gRacerPulse[racer].phase + ((gRacerPulse[racer].speed << 1) + (gRacerPulse[racer].accel << 1));
    phase &= 0x3FFFFFF;
    gRacerPulse[racer].speed += gRacerPulse[racer].accel << 1;
    gRacerPulse[racer].phase = phase;
    gSprites[obj->sprite].palette = palette;
}
