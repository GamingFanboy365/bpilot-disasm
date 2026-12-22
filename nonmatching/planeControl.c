/* What the keys do to a player's plane: turning, banking, pitch, stunts, boosts, the autopilot
   (draft, does not match) */
#include "plane.h"

extern const struct Checkpoint *gAutopilotPoints;   /* 0x020162F8, 12 bytes each */

extern s16 ram_atan2(s32 x, s32 y) MATH_CODE;

#define POINT_NEXT(point) ((point)->unk6[0])
#define POINT_END(point) ((point)->unk6[1])         /* the last point holds the heading to leave with: from there */
#define POINT_LEAVE(point) ((point)->unk6[2])
#define HIT_YAW(racer) (*(s16 *)((u8 *)(racer) + 0x66))
#define SPIN_PITCH(racer) (*(s16 *)((u8 *)(racer) + 0x6E))

/* Eases an angle to another one, twice per call */
#define EASE_ANGLE(angle, wanted, shift)                                                \
    angle -= angle_diff_iwram(angle, wanted) >> shift;                                  \
    angle -= angle_diff_iwram(angle, wanted) >> shift
#define EASE(value, wanted, shift)                                                      \
    value -= (value - (wanted)) >> shift;                                               \
    value -= (value - (wanted)) >> shift
#define EASE_UP(value, wanted, shift)                                                   \
    value += ((wanted) - value) >> shift;                                               \
    value += ((wanted) - value) >> shift

/* A wall next to the plane: no steering into it with R, no stunts. A hit plane steers half as well. */
static inline void plane_limit_keys(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    if (racer->edgeList) {
        if (racer->edgeList == 1) {
            if (pad->steer >= 0)
                pad->held &= ~PAD_R;
        } else if (racer->edgeList == 2) {
            if (pad->steer <= 0)
                pad->held &= ~PAD_R;
        }
        pad->held &= ~PAD_L;
    }
    if (RACER_INFO(obj)->flags & RACER_HIT) {
        pad->steer >>= 1;
        pad->pressed = pad->held = pad->pitch = 0;
    } else if (RACER_INFO(obj)->flags & (0x800000 | RACER_HIT_SPIN)) {
        pad->steer = 0;
        pad->pressed = pad->held = pad->pitch = 0;
    }
}

/* L and down begin a loop */
static inline void plane_start_loop(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    if (racer->hitState == 0 && (pad->held & PAD_L) && pad->pitch > 0) {
        racer->verticalSpeed = 0;
        racer->stuntSpeed = 0;
        racer->loopY = obj->y;
        racer->stuntAccel = -(pad->pitch << 5) >> 8;
        racer->hitState = 2;
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            gamesfx_play_voice(obj, 10, 1);
        if (RACER_INFO(obj)->flags & 0xC00)
            RACER_INFO(obj)->flags |= 0x4000;
        RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags | 0x10) & ~0xC00;
        racer->engineState = 3;
    }
}

/* The turn rate runs to +-0xFFFF, with R to +-0x18000 and half as fast again. L keeps it as it is. */
static inline void plane_turn(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 wanted, diff, step, rate, turn, i;

    wanted = 0;
    if (pad->steer) {
        if (pad->held & PAD_L)
            wanted = racer->turnRate;
        else if (pad->held & PAD_R)
            wanted = -(pad->steer * 3 << 15) >> 8;
        else
            wanted = -(pad->steer * 0xFFFF) >> 8;
    }
    diff = wanted - racer->turnRate;
    step = 0;
    if (diff > 0)
        step = (racer->unk1E8 * (pad->held & PAD_R ? 300 : 200)) << 1;
    else if (diff < 0)
        step = (racer->unk1E8 * (pad->held & PAD_R ? -300 : -200)) << 1;
    if (step) {
        rate = racer->turnRate + step;
        if ((step > 0 && rate > wanted) || (step < 0 && rate < wanted))
            racer->turnRate = wanted;
        else
            racer->turnRate = rate;
    }

    rate = 0;
    for (i = 0; i < 13; i++) {
        if (gTurnSteps[i].low <= racer->turnRate && racer->turnRate <= gTurnSteps[i].high)
            rate = gTurnSteps[i].value;
    }
    turn = (racer->unk1E4 * rate >> 8) << 1;
    if (racer->edgeTurn == 0) {
        RACER_INFO(obj)->heading += turn;
        racer->unkC = 0x100;
    } else if ((racer->edgeTurn ^ turn) >= 0) {
        RACER_INFO(obj)->heading += turn;
        racer->unkC = 0x100;
    } else {
        /* steering against the wall loses its effect in eight calls */
        RACER_INFO(obj)->heading += turn * racer->unkC >> 8;
        racer->unkC -= 32;
        if (racer->unkC < 0)
            racer->unkC = 0;
    }
    RACER_INFO(obj)->heading += racer->edgeTurn;
    RACER_INFO(obj)->unk10 += angle_diff_iwram(rate << 5, RACER_INFO(obj)->unk10) >> 3;
    RACER_INFO(obj)->unk10 += angle_diff_iwram(rate << 5, RACER_INFO(obj)->unk10) >> 3;
}

/* Banks to the angle that belongs to the turn rate and swings past it a few times */
static inline void plane_bank(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 old, wanted, level, diff, accel, next, swing, damping, stop, i;

    wanted = 0;
    for (i = 0; i < 13; i++) {
        if (gBankSteps[i].low <= racer->turnRate && racer->turnRate <= gBankSteps[i].high)
            wanted = gBankSteps[i].value;
    }
    if (racer->edgeList) {
        if ((u32)(racer->edgeTurn + 64) <= 128) {
            if ((racer->edgeList == 1 && pad->steer > 0) || (racer->edgeList == 2 && pad->steer < 0))
                wanted = 0;
        } else if (racer->edgeList == 1 && pad->steer >= 0) {
            wanted = 0x1AA8;
        } else if (racer->edgeList == 2 && pad->steer <= 0) {
            wanted = -0x1AA8;
        }
    }
    if (racer->bankWanted != wanted) {
        if (wanted == 0x2800 || wanted == -0x2800) {
            racer->bankScale = 64;
            racer->bankSwings = 3;
            swing = 256;
        } else if (wanted == 0x1AA8 || wanted == -0x1AA8) {
            racer->bankScale = 64;
            racer->bankSwings = 1;
            swing = 128;
        } else if (wanted == 0) {
            racer->bankScale = 64;
            racer->bankSwings = 3;
            swing = 64;
        } else {
            racer->bankScale = 256;
            racer->bankSwings = 0;
            swing = 0;
        }
        if (racer->bankWanted < wanted)
            racer->bankOvershoot = swing << 4;
        else if (racer->bankWanted > wanted)
            racer->bankOvershoot = -(swing << 12) >> 8;
        else
            racer->bankOvershoot = 0;
    }
    racer->bankWanted = wanted;
    level = wanted == 0;
    wanted += racer->bankOvershoot;
    diff = wanted - racer->bank;
    /* twice as strong while the plane still swings the other way */
    if (pad->steer) {
        if (diff < 0 && racer->bankSpeed > 0)
            accel = -(racer->unk1E8 << 11) >> 8;
        else if (diff > 0 && racer->bankSpeed < 0)
            accel = (racer->unk1E8 << 11) >> 8;
        else if (diff > 0)
            accel = (racer->unk1E8 << 10) >> 8;
        else if (diff < 0)
            accel = -(racer->unk1E8 << 10) >> 8;
        else
            accel = 0;
    } else {
        if (diff < 0 && racer->bankSpeed > 0)
            accel = -(racer->unk1EC << 11) >> 8;
        else if (diff > 0 && racer->bankSpeed < 0)
            accel = (racer->unk1EC << 11) >> 8;
        else if (diff > 0)
            accel = (racer->unk1EC << 10) >> 8;
        else if (diff < 0)
            accel = -(racer->unk1EC << 10) >> 8;
        else
            accel = 0;
    }
    if (racer->bankSwings == 0)
        accel = accel * racer->bankScale >> 8;
    old = racer->bank;
    next = old + (racer->bankSpeed << 1) + (accel << 1);
    if ((racer->bankSpeed > 0 && diff > 0) || (racer->bankSpeed < 0 && diff < 0)) {
        stop = stop_distance(racer->bankSpeed, -accel);
        diff = wanted - next;
        if ((racer->bankSpeed > 0 && stop >= diff) || (racer->bankSpeed < 0 && stop <= diff))
            accel = -accel;
    }
    if (old != next && ((old <= wanted && wanted <= next) || (old >= wanted && wanted >= next))) {
        if (racer->bankSwings) {
            if (pad->held & PAD_R)
                damping = 160;
            else if (pad->steer)
                damping = 128;
            else
                damping = 64;
            damping = racer->bankOvershoot * -damping >> 8;
            racer->bankSwings--;
            if (racer->bankSwings == 0 && level)
                racer->bankOvershoot = 0;
            else
                racer->bankOvershoot = damping;
        } else {
            racer->bankOvershoot = -racer->bankOvershoot;
        }
    }
    if (wanted == 0 && racer->bankSwings == 0) {
        racer->bankSpeed = 0;
        racer->bank = 0;
    } else {
        racer->bankSpeed += accel << 1;
        racer->bank = next;
    }
    RACER_INFO(obj)->unk18 += angle_diff_iwram(RACER_INFO(obj)->unk10 * 3 >> 3, RACER_INFO(obj)->unk18) >> 4;
    RACER_INFO(obj)->unk18 += angle_diff_iwram(RACER_INFO(obj)->unk10 * 3 >> 3, RACER_INFO(obj)->unk18) >> 4;
}

/* The nose goes to 0x1800 up or down, not when the plane is already at the end of its height */
static inline void plane_pitch_input(struct Racer *racer, struct Pad *pad)
{
    s32 wanted = 0, diff, accel, next, stop, old;

    if (pad->pitch && !(pad->pitch < 0 && racer->atBottom > 1) && !(pad->pitch > 0 && racer->atTop))
        wanted = -(pad->pitch * 3 << 11) >> 8;
    diff = wanted - racer->nose;
    if (diff > 0)
        accel = 128;
    else if (diff < 0)
        accel = -128;
    else
        accel = 0;
    old = racer->nose;
    next = old + (racer->noseSpeed << 1) + (accel << 1);
    if ((racer->noseSpeed > 0 && diff > 0) || (racer->noseSpeed < 0 && diff < 0)) {
        stop = stop_distance(racer->noseSpeed, -accel);
        diff = wanted - next;
        if ((racer->noseSpeed > 0 && stop >= diff) || (racer->noseSpeed < 0 && stop <= diff))
            accel = -accel;
    }
    racer->noseSpeed += accel << 1;
    if (wanted == 0 && ((old <= 0 && next >= 0) || (old >= 0 && next <= 0)))
        next = 0;
    racer->nose = next;
    racer->unkA4[6] = next >> 2;
}

/* L and left or right: a barrel roll, the plane slides to that side */
static inline void plane_roll(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 step, next;

    if (racer->hitState == 0 && (pad->held & PAD_L) && pad->steer) {
        racer->stuntSpeed = 0;
        racer->hitState = 1;
        racer->rollAngle = 0;
        racer->stuntAccel = -(pad->steer << 7) >> 8;
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            gamesfx_play_voice(obj, 9, 1);
        RACER_INFO(obj)->flags |= 0x20;
        racer->engineState = 5;
    }
    if (racer->hitState == 1) {
        step = racer->stuntSpeed * 2 + racer->stuntAccel * 2;
        racer->stuntSpeed += racer->stuntAccel * 2;
        next = racer->rollAngle + step;
        if (angle_reaches(step, racer->rollAngle, next, 0x10000)) {
            racer->bankScale = 128;
            racer->bankSwings = 3;
            if (racer->stuntSpeed > 0)
                racer->bankOvershoot = racer->stuntSpeed * racer->stuntSpeed >> 5;
            else
                racer->bankOvershoot = -(racer->stuntSpeed * racer->stuntSpeed) >> 5;
            racer->hitState = 0;
            racer->stuntSpeed = 0;
            racer->stuntAccel = 0;
            RACER_INFO(obj)->flags &= ~0x20;
            racer->engineState = 1;
            next = 0;
        } else {
            stunt_slow_down(racer, racer->rollAngle, next);
        }
        racer->rollAngle = next;
        racer->slideSpeed = (racer->stuntSpeed << 13) >> 16;
    } else if (racer->slideSpeed) {
        if (racer->slideSpeed > 0) {
            racer->slideSpeed -= 16;
            if (racer->slideSpeed < 0)
                racer->slideSpeed = 0;
        } else if (racer->slideSpeed < 0) {
            racer->slideSpeed += 16;
            if (racer->slideSpeed > 0)
                racer->slideSpeed = 0;
        }
    }
}

/* A blue booster makes the plane roll by itself until the boost ends */
static inline void plane_booster_stunt(struct Racer *racer)
{
    s32 accel, speed, angle, step, next, goal, rest;

    if (racer->hitState == 0 && racer->boostStunt && racer->boostState == 2) {
        racer->stuntAccel = racer->boostStunt == 2 ? -0x100 : 0x100;
        racer->hitState = 5;
        racer->stuntSpeed = 0;
        racer->boostStunt = 0;
    }
    if (racer->hitState != 5)
        return;
    accel = racer->stuntAccel;
    speed = racer->stuntSpeed;
    angle = racer->boostRollAngle;
    step = (accel + speed) * 2;
    next = angle + step;
    if (racer->boostState == 4 && !racer->boostRollEnds)
        racer->boostRollEnds = 1;
    if (racer->boostRollEnds) {
        /* on to the next whole turn */
        goal = angle >> 16 << 16;
        if (speed > 0)
            goal += 0x10000;
        if ((step > 0 && angle <= goal && goal <= next) || (step < 0 && angle >= goal && goal >= next)) {
            racer->hitState = 0;
            racer->stuntAccel = 0;
            racer->boostRollEnds = 0;
            accel = 0;
            speed = 0;
            next = 0;
        } else {
            rest = goal - next;
            if (rest) {
                accel = stop_distance(speed, rest);
                racer->stuntAccel = accel;
                if (accel == 0) {
                    racer->boostRollEnds = 0;
                    racer->hitState = 0;
                    speed = 0;
                    next = 0;
                }
            }
        }
    }
    speed += accel * 2;
    if (speed < -0x800)
        speed = -0x800;
    else if (speed > 0x800)
        speed = 0x800;
    racer->stuntSpeed = speed;
    racer->boostRollAngle = next;
}

static inline s32 boost_trail(struct Racer *racer)
{
    racer->trailTimer -= 2;
    if (racer->trailTimer <= 0) {
        racer->trailTimer = 4;
        return 1;
    }
    return 0;
}

/* The four parts of a boost: 1 the plane is held back, 2 the power rises, 3 full power, 4 it fades */
static inline void plane_boost_update(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    struct Object *trail;
    s32 newTrail = 0;

    if (racer->boostState == 0)
        return;
    switch (racer->boostState) {
    case 1:
        EASE_UP(RACER_INFO(obj)->unk2C, -0x9000, 3);
        if (racer->boostKind == 2) {
            /* let go of A, wait, press it again at the right time */
            if (!(pad->held & PAD_A) && racer->unk50 == 0)
                racer->unk50 = 1;
            if (racer->unk50 == 1) {
                if (RACER_INFO(obj)->unk5A < 0xFF)
                    RACER_INFO(obj)->unk5A += 2;
                if (pad->held & PAD_A)
                    racer->unk50 = 2;
            }
        }
        racer->boostTime -= 2;
        if (racer->boostTime <= 0) {
            racer->trailTimer = 0;
            racer->boostState = 2;
            if ((u16)(RACER_INFO(obj)->unk5A - 6) <= 14) {
                racer->boostKind = 3;
                racer->unk40 = 2;
            }
        }
        if (racer->boostSteers) {
            EASE_ANGLE(racer->nose, 0, 3);
            EASE_ANGLE(RACER_INFO(obj)->heading, racer->boostHeading, 3);
            pad->steer = 0;
            pad->pitch = 0;
        }
        break;
    case 2:
        EASE_UP(RACER_INFO(obj)->unk2C, 0x10000, 4);
        racer->boostPower += 0x3332;
        if (racer->boostPower > 0xFFFF) {
            racer->boostPower = 0x10000;
            racer->boostState = 3;
            if (racer->unk40 == 1) {
                racer->boostTime = racer->unk44;
            } else {
                racer->boostTime = racer->unk44 + (racer->unk48 * (racer_item_level(obj) * 0x2492) >> 16);
                if (racer->boostKind == 1 || racer->boostKind == 2)
                    racer->boostTime = racer->boostTime * 0xCCCC >> 16;
            }
        }
        newTrail = boost_trail(racer);
        break;
    case 3:
        EASE_UP(RACER_INFO(obj)->unk2C, 0x10000, 4);
        racer->boostTime -= 2;
        if (racer->boostTime <= 0) {
            racer->boostState = 4;
            RACER_INFO(obj)->flags &= ~0x1000000;
        }
        newTrail = boost_trail(racer);
        break;
    case 4:
        racer->boostPower -= 0x1000;
        if (racer->boostPower <= 0)
            racer->boostPower = 0;
        EASE_UP(RACER_INFO(obj)->unk2C, 0, 4);
        if (RACER_INFO(obj)->unk2C <= 0)
            RACER_INFO(obj)->unk2C = 0;
        if (racer->boostPower == 0 && RACER_INFO(obj)->unk2C == 0) {
            racer->boostState = 0;
            racer->trailTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_BOOST;
            racer->boostKind = 0;
            return;
        }
        break;
    }
    if (racer->boostKind == 3)
        pad->held |= PAD_A;
    if (newTrail) {
        trail = obj_new(0x25);
        ((s32 *)trail->data)[2] = RACER_INFO(obj)->index;
        ((s32 *)trail->data)[3] = racer->unk40;
        obj_initialise(trail, 0);
    }
}

/* A value that swings to a random target, then to the next one */
#define WOBBLE_AXIS(target, value, speed)                                               \
    old = value;                                                                        \
    diff = target - old;                                                                \
    if (diff > 0)                                                                       \
        accel = 64;                                                                     \
    else if (diff < 0)                                                                  \
        accel = -64;                                                                    \
    else                                                                                \
        accel = 0;                                                                      \
    next = value + (speed << 1) + (accel << 1);                                         \
    if ((speed > 0 && diff > 0) || (speed < 0 && diff < 0)) {                           \
        stop = stop_distance(speed, -accel);                                            \
        diff = target - next;                                                           \
        if ((speed > 0 && stop >= diff) || (speed < 0 && stop <= diff))                 \
            accel = -accel;                                                             \
    }                                                                                   \
    speed += accel << 1;                                                                \
    value = next;                                                                       \
    if ((target >= old && target <= next) || (target <= old && target >= next))         \
        target = (s16)rng_b_u16() >> 3

static inline void plane_wobble(struct Object *obj, struct Racer *racer)
{
    s32 diff, accel, next, stop, old, roll, yaw, pitch;

    if (bit_get(RACER_INFO(obj)->flags, 13) && !bit_get(RACER_INFO(obj)->flags, 8)) {
        if (!racer->unk124) {
            racer->unk124 = 1;
            racer->unkEC[5] = (s16)rng_b_u16() >> 3;
            racer->unkEC[8] = (s16)rng_b_u16() >> 3;
            racer->unkEC[11] = (s16)rng_b_u16() >> 3;
        }
        WOBBLE_AXIS(racer->unkEC[5], racer->unkEC[6], racer->unkEC[7]);
        WOBBLE_AXIS(racer->unkEC[8], racer->unkEC[9], racer->unkEC[10]);
        WOBBLE_AXIS(racer->unkEC[11], racer->unkEC[12], racer->unkEC[13]);
    } else {
        roll = racer->unkEC[6];
        yaw = racer->unkEC[9];
        pitch = racer->unkEC[12];
        roll -= roll >> 3;
        yaw -= yaw >> 3;
        pitch -= pitch >> 3;
        roll -= roll >> 3;
        yaw -= yaw >> 3;
        pitch -= pitch >> 3;
        racer->unkEC[6] = roll;
        racer->unkEC[9] = yaw;
        racer->unkEC[12] = pitch;
    }
}

/* The plane stands askew while it flashes */
static inline void plane_ease_offsets(struct Object *obj, struct Racer *racer)
{
    if (bit_get(RACER_INFO(obj)->flags, 21)) {
        s32 roll, yaw, pitch;

        if (!racer->unk140) {
            racer->unk140 = 1;
            racer->unk128 = (s16)rng_b_u16() >> 2;
            racer->unk130 = (s16)rng_b_u16() >> 2;
            racer->unk138 = (s16)rng_b_u16() >> 2;
        }
        roll = racer->unk12C;
        roll -= (roll - racer->unk128) >> 3;
        yaw = racer->unk134;
        yaw -= (yaw - racer->unk130) >> 3;
        pitch = racer->unk13C;
        pitch -= (pitch - racer->unk138) >> 3;
        roll -= (roll - racer->unk128) >> 3;
        racer->unk12C = roll;
        yaw -= (yaw - racer->unk130) >> 3;
        racer->unk134 = yaw;
        pitch -= (pitch - racer->unk138) >> 3;
        racer->unk13C = pitch;
    } else {
        s32 roll, yaw, pitch;

        roll = racer->unk12C;
        roll -= roll >> 3;
        yaw = racer->unk134;
        yaw -= yaw >> 3;
        pitch = racer->unk13C;
        pitch -= pitch >> 3;
        roll -= roll >> 3;
        yaw -= yaw >> 3;
        pitch -= pitch >> 3;
        racer->unk12C = roll;
        racer->unk134 = yaw;
        racer->unk13C = pitch;
    }
}

/* One coordinate of the curve through p1 and p2, t 0-0x1000 */
#define CURVE_VALUE(value, points)                                                      \
    p0 = racer->points[first];                                                          \
    p1 = racer->points[(first + 1) % 4];                                                \
    p2 = racer->points[(first + 2) % 4];                                                \
    p3 = racer->points[(first + 3) % 4];                                                \
    value = (((((p1 * 3 - p0 - p2 * 3 + p3) * t >> 12) * t >> 12) * t >> 12)            \
             + (((p0 * 2 - p1 * 5 + p2 * 4 - p3) * t >> 12) * t >> 12)                  \
             + ((p2 - p0) * t >> 12) + p1 * 2) >> 1

/* Turns the plane to the way it flies along the curve, and banks it into the turn */
static inline void autopilot_angles(struct Racer *racer)
{
    s32 old = racer->unk168;
    s32 turn;

    racer->unk168 -= angle_diff_iwram(racer->unk168, racer->unk15C) >> 2;
    turn = racer->unk168 - old;
    racer->unk164 -= angle_diff_iwram(racer->unk164, ram_atan2(-racer->unk16C[1],
        isqrt(racer->unk16C[0] * racer->unk16C[0] + racer->unk16C[2] * racer->unk16C[2]))) >> 3;
    racer->unk160 -= angle_diff_iwram(racer->unk160, turn << 4) >> 3;
}

/* Flies the plane along the points of the autopilot, then lets go of it */
static inline void plane_autopilot(struct Object *obj, struct Racer *racer)
{
    const struct Checkpoint *point, *last;
    s32 x, y, z, t, dx, dz, first, p0, p1, p2, p3, accel, step, limit, speedStep, old, found, heading, lineX, lineZ, side, forward, friction, speed;
    s32 sinHeading, cosHeading, sinNose, cosNose, sinBank, cosBank, sinBankCosHeading, cosBankSinHeading;

    first = racer->unk1D8;
    t = racer->unk19C[1];
    CURVE_VALUE(x, curveX);
    CURVE_VALUE(y, curveY);
    CURVE_VALUE(z, curveZ);

    if (racer->unk14C != 2) {
        /* the aim runs ahead of the plane: faster when it is near, slower when it is far */
        dx = (x - obj->x) >> 8;
        dz = (z - obj->z) >> 8;
        accel = (dx * dx >> 8) + (dz * dz >> 8) > 50 ? -32 : 32;
        racer->unk16C[0] = x - obj->x;
        racer->unk16C[1] = y - obj->y;
        racer->unk16C[2] = z - obj->z;
        step = (racer->unk19C[0] << 1) + (accel << 1);
        racer->unk19C[0] += accel << 1;
        if (racer->unk19C[0] < 0)
            racer->unk19C[0] = 0;
        if (step > 0)
            racer->unk19C[1] += step;
        if (racer->unk19C[1] > 0xFFF) {
            point = &gAutopilotPoints[racer->curvePoint];
            if (racer->unk14C == 0 && POINT_LEAVE(point)) {
                racer->unk14C = 1;
                racer->unk150[0] = 120;
                RACER_INFO(obj)->invincibleTimer = 120;
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    music_jingle_set_timer(120);
                last = point;
                found = 0;
                while (!found) {
                    if (POINT_NEXT(last) == -1) {
                        racer->unk16C[3] = (s16)ram_atan2((last->x - gAutopilotPoints[POINT_END(last)].x) << 8,
                                                          (last->z - gAutopilotPoints[POINT_END(last)].z) << 8);
                        found = 1;
                    } else {
                        last = &gAutopilotPoints[POINT_NEXT(last)];
                    }
                }
            }
            if (POINT_NEXT(point) == -1) {
                racer->unk19C[1] = 0x1000;
                racer->unk14C = 2;
            } else {
                racer->curvePoint = POINT_NEXT(point);
                point = &gAutopilotPoints[racer->curvePoint];
                racer->curveX[racer->unk1D8] = point->x << 8;
                racer->curveY[racer->unk1D8] = point->y << 8;
                racer->curveZ[racer->unk1D8] = point->z << 8;
                racer->unk1D8 = (racer->unk1D8 + 1) % 4;
                racer->unk19C[1] = 0;
            }
        }
    }

    heading = ram_atan2(racer->unk16C[0], racer->unk16C[2]);
    racer->unk15C -= angle_diff_iwram(racer->unk15C, heading) >> 2;

    speedStep = 0;
    limit = 0;
    if (racer->unk14C == 0) {
        RACER_INFO(obj)->invincibleTimer = 122;
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        RACER_INFO(obj)->unk38 += 0x200;
        if (RACER_INFO(obj)->unk34 < 3000) {
            RACER_INFO(obj)->unk34 += 100;
            if (RACER_INFO(obj)->unk34 > 3000)
                RACER_INFO(obj)->unk34 = 3000;
        }
        autopilot_angles(racer);
        speedStep = 655;
        limit = racer->autopilotSpeed;
    } else if (racer->unk14C == 1) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        if (RACER_INFO(obj)->unk34 > 0 && racer->unk150[0] < 60) {
            RACER_INFO(obj)->unk34 -= 100;
            if (RACER_INFO(obj)->unk34 < 0)
                RACER_INFO(obj)->unk34 = 0;
        }
        if (racer->unk150[0] > 0) {
            step = angle_diff_iwram(racer->unk16C[3], RACER_INFO(obj)->unk38);
            if (step < 0)
                step += 0x10000;
            racer->unk150[1] = sdiv(step, racer->unk150[0]);
            RACER_INFO(obj)->unk38 += racer->unk150[1] * 2;
        } else {
            RACER_INFO(obj)->invincibleTimer = 4;
        }
        autopilot_angles(racer);
        racer->unk150[0] -= 2;
        if (racer->unk150[0] <= 0)
            racer->unk150[0] = 0;
        speedStep = -655;
        limit = 0x10000;
    } else if (racer->unk14C == 2) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        RACER_INFO(obj)->invincibleTimer = 4;
        autopilot_angles(racer);
        /* the plane has crossed the line through the last point */
        lineX = (s16)sin_fx((s16)racer->unk168);
        lineZ = (s16)cos_fx((s16)racer->unk168);
        step = (x - obj->prevX) * lineX + (z - obj->prevZ) * lineZ;
        old = (x - obj->x) * lineX + (z - obj->z) * lineZ;
        if ((step >= 0 && old <= 0) || (step <= 0 && old >= 0)) {
            RACER_INFO(obj)->flags &= ~0x800000;
            racer->unk168 = racer->unk16C[3];
        }
    }

    friction = obj->unk48 > 0 ? -5 : obj->unk48 < 0 ? 5 : 0;
    forward = (racer->speed << 1) + (speedStep << 1);
    forward = (forward * racer->topSpeed >> 16) + (racer->boostPower * 0x780 >> 16);
    side = (racer->slideSpeed + (friction + obj->unk48)) * 2;
    cosBank = (s16)cos_fx((s16)racer->unk160);
    sinBank = (s16)sin_fx((s16)racer->unk160);
    cosNose = (s16)cos_fx((s16)racer->unk164);
    sinNose = (s16)sin_fx((s16)racer->unk164);
    cosHeading = (s16)cos_fx(racer->unk15C);
    sinHeading = (s16)sin_fx(racer->unk15C);
    obj->speedX = (side * ((sinNose * (sinHeading * sinBank >> 12) >> 12) + (cosBank * cosHeading >> 12)) >> 12)
        + (forward * (sinHeading * cosNose >> 12) >> 12);
    sinBankCosHeading = cosHeading * sinBank >> 12;
    cosBankSinHeading = cosBank * sinHeading >> 12;
    obj->speedY = (side * (sinBank * cosNose >> 12) >> 12) - (sinNose * forward >> 12);
    obj->speedZ = (side * ((sinNose * sinBankCosHeading >> 12) - cosBankSinHeading) >> 12)
        + (forward * (cosNose * cosHeading >> 12) >> 12);
    RACER_INFO(obj)->heading = racer->unk168;
    racer->nose = racer->unk164;
    racer->bank = racer->unk160;
    speed = racer->speed + (speedStep << 1);
    if (speedStep > 0) {
        if (speed > limit)
            speed = limit;
    } else if (speedStep < 0) {
        if (speed < limit)
            speed = limit;
    }
    racer->speed = speed;
    obj->unk50 = forward >> 1;
    RACER_INFO(obj)->unk48 = (forward >> 1) * racer->speedScale >> 12;
}

/* Turns an angle that nothing holds any more back to 0 */
#define ANGLE_BACK(angle)                                                               \
    if (angle) {                                                                        \
        s32 rest = angle - (angle_diff_iwram(angle, 0) >> 3);                           \
                                                                                        \
        if (rest == 7)                                                                  \
            rest = 0;                                                                   \
        angle = rest;                                                                   \
    }

/* The angles of the picture: what the flight model wants plus all the swinging, rolling and wobbling */
static inline void plane_set_angles(struct Object *obj, struct Racer *racer)
{

    RACER_INFO(obj)->unk20 += (racer->speed << 12) >> 16;
    RACER_INFO(obj)->unk24 += (racer->speed << 11) >> 16;
    ((s16 *)obj->unk90)[2] = (s16)sin_fx((s16)RACER_INFO(obj)->unk20) * ((racer->speed << 9) >> 16) >> 12;
    ((s16 *)obj->unk90)[3] = (s16)sin_fx((s16)RACER_INFO(obj)->unk24) * ((racer->speed << 9) >> 16) >> 12;
    if (racer->hitState != 1)
        ANGLE_BACK(racer->rollAngle);
    if (racer->hitState != 5)
        ANGLE_BACK(racer->boostRollAngle);
    if (racer->hitState != 2)
        ANGLE_BACK(RACER_INFO(obj)->unk14);
    obj->yaw = racer->nose + RACER_INFO(obj)->unk14 + HIT_YAW(racer) + racer->unkEC[9] + racer->unk134;
    obj->pitch = RACER_INFO(obj)->unk18 + RACER_INFO(obj)->heading + SPIN_PITCH(racer) + racer->unkEC[12] + racer->unk13C;
    obj->roll = racer->bank + RACER_INFO(obj)->unk1C + racer->rollAngle + racer->unkEC[6] + racer->unk12C + racer->boostRollAngle;
    RACER_INFO(obj)->unk54 = racer->bank;
    *(s16 *)((u8 *)RACER_INFO(obj) + 0x56) = racer->nose;
    RACER_INFO(obj)->unk58 = RACER_INFO(obj)->heading;
}

void planeControl(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    gSprites[obj->sprite].anim = 0;
    plane_limit_keys(obj, racer, pad);
    plane_start_loop(obj, racer, pad);
    plane_turn(obj, racer, pad);
    plane_bank(obj, racer, pad);
    plane_pitch_input(racer, pad);
    plane_roll(obj, racer, pad);
    plane_booster_stunt(racer);
    plane_boost_update(obj, racer, pad);
    plane_wobble(obj, racer);
    plane_ease_offsets(obj, racer);
    if (bit_get(RACER_INFO(obj)->flags, 23))
        plane_autopilot(obj, racer);
    else
        planePlayer(obj, racer, pad);
    plane_set_angles(obj, racer);
}
