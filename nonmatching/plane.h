/* Helpers of the flight model, shared by the drafts planePlayer.c and planeControl.c.
   All motion advances by two steps of 1/60 s per call, that is why everything appears doubled. */
#include "racer.h"

#define PAD_A 0x001
#define PAD_R 0x100
#define PAD_L 0x200

struct CurveStep {
    s32 low;
    s32 high;
    s32 value;
};
extern const struct CurveStep gTurnSteps[13];
extern const struct CurveStep gBankSteps[13];
extern const s32 gFloorSlowdownCurve[33];
extern const u32 gFloorParticlePictures[10];

void planePlayer(struct Object *obj, struct Racer *racer, struct Pad *pad);
s32 hits_floor_type(struct Object *obj, s32 *type);
void obj_initialise(struct Object *obj, s32 priority);
void music_jingle_set_timer(s32 time);

/* the way needed to stop from a speed */
static inline s32 stop_distance(s32 speed, s32 accel)
{
    return sdiv(-(speed * speed), accel * 2);
}

static inline s32 curve_step(const struct CurveStep *steps, s32 x)
{
    s32 i, value = 0;

    for (i = 0; i < 13; i++) {
        if (steps[i].low <= x && x <= steps[i].high)
            value = steps[i].value;
    }
    return value;
}

/* pos + speed * 2 + accel * 2, but the acceleration turns round when the plane could no longer stop at the target */
static inline s32 brake_for(s32 pos, s32 speed, s32 accel, s32 target)
{
    s32 next = pos + speed * 2 + accel * 2;
    s32 rest = target - pos;

    if ((speed > 0 && rest > 0) || (speed < 0 && rest < 0)) {
        s32 stop = stop_distance(speed, -accel);

        rest = target - next;
        if ((speed > 0 && stop >= rest) || (speed < 0 && stop <= rest))
            accel = -accel;
    }
    return accel;
}

static inline s32 angle_reaches(s32 step, s32 angle, s32 next, s32 goal)
{
    return (step > 0 && angle <= goal && next >= goal) || (step < 0 && angle >= -goal && next <= -goal);
}

/* From the half on, a turn of 0x10000 slows down so that it stops at its end */
static inline void stunt_slow_down(struct Racer *racer, s32 angle, s32 next)
{
    if (racer->stuntAccel > 0 && angle <= 0x8000 && next > 0x7FFF)
        racer->stuntAccel = stop_distance(racer->stuntSpeed, 0x10000 - next);
    else if (racer->stuntAccel < 0 && angle >= -0x8000 && next <= -0x8000)
        racer->stuntAccel = stop_distance(racer->stuntSpeed, -0x10000 - next);
}
