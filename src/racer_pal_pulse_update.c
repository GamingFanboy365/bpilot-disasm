/* The pulsing colours of a racer */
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

/* One step of the colours that go back and forth while a racer is invincible */
void racer_pal_pulse_update(struct Object *obj)
{
    s32 racer = RACER_INFO(obj)->index;
    s32 t = (s16)sin_fx((u32)(gRacerPulse[racer].phase << 6) >> 17);
    const struct PulseColor *color;
    u16 *palette;
    s32 i, r, g, b, time, half, end, way, phase;

    t = t * t >> 12;
    color = gRacerPulse[racer].colors;
    palette = gRacerPulse[racer].palette;
    for (i = 0; i < 16; i++) {
        r = color[i].r;
        g = color[i].g;
        b = color[i].b;
        r += t * color[i].dr >> 12;
        g += t * color[i].dg >> 12;
        b += t * color[i].db >> 12;
        r >>= 10;
        g >>= 10;
        b >>= 10;
        palette[i] = b << 10 | g << 5 | r;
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
