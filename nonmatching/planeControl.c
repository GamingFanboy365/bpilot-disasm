/* What the keys do to a player's plane: turning, banking, pitch, stunts, boosts, the autopilot
   (draft, does not match) */
#include "plane.h"

extern const struct Checkpoint *gAutopilotPoints;   /* 0x020162F8, 12 bytes each */

extern s16 ram_atan2(s32 x, s32 y) MATH_CODE;

/* Eases a value to another one, twice per call */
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
    } else if (RACER_INFO(obj)->flags & (RACER_AUTOPILOT | RACER_HIT_SPIN)) {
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
        if (RACER_INFO(obj)->flags & RACER_CAUGHT)
            RACER_INFO(obj)->flags |= RACER_LOOP_ESCAPE;
        RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags | RACER_LOOP) & ~RACER_CAUGHT;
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
    if (diff > 0) {
        if (pad->held & PAD_R)
            step = racer->turnAccel * 300;
        else
            step = racer->turnAccel * 200;
        step <<= 1;
    } else if (diff < 0) {
        if (pad->held & PAD_R)
            step = racer->turnAccel * -300;
        else
            step = racer->turnAccel * -200;
        step <<= 1;
    }
    if (step) {
        racer->turnRate += step;
        if (step > 0 && racer->turnRate > wanted)
            racer->turnRate = wanted;
        else if (step < 0 && racer->turnRate < wanted)
            racer->turnRate = wanted;
    }

    rate = 0;
    for (i = 0; i < 13; i++) {
        if (gTurnSteps[i].low <= racer->turnRate && racer->turnRate <= gTurnSteps[i].high)
            rate = gTurnSteps[i].value;
    }
    turn = racer->turnFactor * rate >> 8;
    turn <<= 1;
#ifdef VERSION_PROTO
    RACER_INFO(obj)->heading += turn;
#else
    if (racer->edgeTurn != 0) {
        if ((racer->edgeTurn ^ turn) < 0) {
            /* steering against the wall loses its effect in eight calls */
            turn = turn * racer->edgeSteer >> 8;
            RACER_INFO(obj)->heading += turn;
            racer->edgeSteer -= 32;
            if (racer->edgeSteer < 0)
                racer->edgeSteer = 0;
        } else {
            RACER_INFO(obj)->heading += turn;
            racer->edgeSteer = 0x100;
        }
    } else {
        RACER_INFO(obj)->heading += turn;
        racer->edgeSteer = 0x100;
    }
#endif
    RACER_INFO(obj)->heading += racer->edgeTurn;
    RACER_INFO(obj)->lean += angle_diff_iwram(rate << 5, RACER_INFO(obj)->lean) >> 3;
    RACER_INFO(obj)->lean += angle_diff_iwram(rate << 5, RACER_INFO(obj)->lean) >> 3;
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
        if (racer->edgeTurn < -64 || racer->edgeTurn > 64) {
            if (racer->edgeList == 1 && pad->steer >= 0)
                wanted = 0x1AA8;
            else if (racer->edgeList == 2 && pad->steer <= 0)
                wanted = -0x1AA8;
        } else if (racer->edgeList == 1) {
            if (pad->steer > 0)
                wanted = 0;
        } else if (racer->edgeList == 2) {
            if (pad->steer < 0)
                wanted = 0;
        }
    }
    if (racer->bankSwing[BANK_WANTED] != wanted) {
        if (wanted == 0x2800 || wanted == -0x2800) {
            racer->bankSwing[BANK_SCALE] = 64;
            racer->bankSwing[BANK_COUNT] = 3;
            swing = 256;
        } else if (wanted == 0x1AA8 || wanted == -0x1AA8) {
            racer->bankSwing[BANK_SCALE] = 64;
            racer->bankSwing[BANK_COUNT] = 1;
            swing = 128;
        } else if (wanted == 0) {
            swing = racer->bankSwing[BANK_SCALE] = 64;
            racer->bankSwing[BANK_COUNT] = 3;
        } else {
            racer->bankSwing[BANK_SCALE] = 256;
            racer->bankSwing[BANK_COUNT] = 0;
            swing = 0;
        }
        if (racer->bankSwing[BANK_WANTED] < wanted)
            racer->bankSwing[BANK_OVERSHOOT] = swing << 4;
        else if (racer->bankSwing[BANK_WANTED] > wanted)
            racer->bankSwing[BANK_OVERSHOOT] = -(swing << 12) >> 8;
        else
            racer->bankSwing[BANK_OVERSHOOT] = 0;
    }
    racer->bankSwing[BANK_WANTED] = wanted;
    level = wanted == 0;
    wanted += racer->bankSwing[BANK_OVERSHOOT];
    diff = wanted - racer->bank;
    /* twice as strong while the plane still swings the other way */
    if (pad->steer == 0) {
        if (diff < 0 && racer->bankSpeed > 0)
            accel = -(racer->levelAccel << 11) >> 8;
        else if (diff > 0 && racer->bankSpeed < 0)
            accel = (racer->levelAccel << 11) >> 8;
        else if (diff > 0)
            accel = (racer->levelAccel << 10) >> 8;
        else if (diff < 0)
            accel = -(racer->levelAccel << 10) >> 8;
        else
            accel = 0;
    } else {
        if (diff < 0 && racer->bankSpeed > 0)
            accel = -(racer->turnAccel << 11) >> 8;
        else if (diff > 0 && racer->bankSpeed < 0)
            accel = (racer->turnAccel << 11) >> 8;
        else if (diff > 0)
            accel = (racer->turnAccel << 10) >> 8;
        else if (diff < 0)
            accel = -(racer->turnAccel << 10) >> 8;
        else
            accel = 0;
    }
    if (racer->bankSwing[BANK_COUNT] == 0)
        accel = accel * racer->bankSwing[BANK_SCALE] >> 8;
    old = racer->bank;
    next = old + (racer->bankSpeed << 1) + (accel << 1);
    if ((racer->bankSpeed > 0 && diff > 0) || (racer->bankSpeed < 0 && diff < 0)) {
        stop = stop_distance(racer->bankSpeed, -accel);
        diff = wanted - next;
        if ((racer->bankSpeed > 0 && stop >= diff) || (racer->bankSpeed < 0 && stop <= diff))
            accel = -accel;
    }
    if (old != next && ((old <= wanted && wanted <= next) || (old >= wanted && wanted >= next))) {
        if (racer->bankSwing[BANK_COUNT]) {
            if (pad->held & PAD_R)
                damping = 160;
            else if (pad->steer)
                damping = 128;
            else
                damping = 64;
            damping = racer->bankSwing[BANK_OVERSHOOT] * -damping >> 8;
            racer->bankSwing[BANK_COUNT]--;
            if (racer->bankSwing[BANK_COUNT] == 0 && level)
                racer->bankSwing[BANK_OVERSHOOT] = 0;
            else
                racer->bankSwing[BANK_OVERSHOOT] = damping;
        } else {
            racer->bankSwing[BANK_OVERSHOOT] = -racer->bankSwing[BANK_OVERSHOOT];
        }
    }
    if (wanted == 0 && racer->bankSwing[BANK_COUNT] == 0) {
        racer->bank = 0;
        racer->bankSpeed = 0;
    } else {
        racer->bankSpeed += accel << 1;
        racer->bank = next;
    }
    RACER_INFO(obj)->leanHeading += angle_diff_iwram(RACER_INFO(obj)->lean * 3 >> 3, RACER_INFO(obj)->leanHeading) >> 4;
    RACER_INFO(obj)->leanHeading += angle_diff_iwram(RACER_INFO(obj)->lean * 3 >> 3, RACER_INFO(obj)->leanHeading) >> 4;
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
    racer->noseView = next >> 2;
}

/* L and left or right: a barrel roll, the plane slides to that side */
static inline void plane_roll(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 step, next, angle, speed;

    if (racer->hitState == 0 && (pad->held & PAD_L) && pad->steer) {
        racer->stuntSpeed = 0;
        racer->hitState = 1;
        racer->stuntAccel = -(pad->steer << 7) >> 8;
        racer->rollAngle = 0;
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            gamesfx_play_voice(obj, 9, 1);
        RACER_INFO(obj)->flags |= RACER_ROLL;
        racer->engineState = 5;
    }
    if (racer->hitState == 1) {
        step = (racer->stuntSpeed << 1) + (racer->stuntAccel << 1);
        speed = racer->stuntSpeed + (racer->stuntAccel << 1);
        angle = racer->rollAngle;
        next = angle + step;
        if ((step > 0 && angle <= 0x10000 && next >= 0x10000) || (step < 0 && angle >= -0x10000 && next <= -0x10000)) {
            racer->bankSwing[BANK_SCALE] = 128;
            racer->bankSwing[BANK_COUNT] = 3;
            if (speed > 0)
                racer->bankSwing[BANK_OVERSHOOT] = speed * speed >> 5;
            else
                racer->bankSwing[BANK_OVERSHOOT] = -(speed * speed) >> 5;
            racer->stuntSpeed = 0;
            racer->hitState = 0;
            racer->stuntAccel = 0;
            RACER_INFO(obj)->flags &= ~RACER_ROLL;
            racer->engineState = 1;
            next = 0;
        } else {
            racer->stuntSpeed = speed;
            stunt_slow_down(racer, angle, next);
        }
        racer->slideSpeed = (racer->stuntSpeed << 13) >> 16;
        racer->rollAngle = next;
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
        if (racer->boostStunt == 2)
            racer->stuntAccel = -0x100;
        else
            racer->stuntAccel = 0x100;
        racer->hitState = 5;
        racer->stuntSpeed = 0;
        racer->boostStunt = 0;
    }
    if (racer->hitState != 5)
        return;
    speed = racer->stuntSpeed;
    accel = racer->stuntAccel;
    angle = racer->boostRollAngle;
    step = (accel + speed) << 1;
    next = angle + step;
    if (racer->boostState == 4 && !racer->boostRollEnds)
        racer->boostRollEnds = 1;
    if (racer->boostRollEnds) {
        /* on to the next whole turn */
        if (speed > 0)
            goal = (angle >> 16 << 16) + 0x10000;
        else
            goal = angle >> 16 << 16;
        if ((step > 0 && angle <= goal && goal <= next) || (step < 0 && angle >= goal && goal >= next)) {
            accel = 0;
            speed = 0;
            racer->hitState = 0;
            racer->stuntAccel = 0;
            racer->boostRollEnds = 0;
            next = 0;
        } else {
            rest = goal - next;
            if (rest) {
                accel = stop_distance(speed, rest);
                if (accel) {
                    racer->stuntAccel = accel;
                } else {
                    accel = 0;
                    speed = 0;
                    racer->stuntAccel = 0;
                    racer->boostRollEnds = 0;
                    racer->hitState = 0;
                    next = 0;
                }
            }
        }
    }
    speed += accel << 1;
    if (speed < -0x800)
        racer->stuntSpeed = -0x800;
    else if (speed > 0x800)
        racer->stuntSpeed = 0x800;
    else
        racer->stuntSpeed = speed;
    racer->boostRollAngle = next;
}

/* Every other call leaves a new piece of the trail */
#define BOOST_TRAIL()                                                                   \
    racer->trailTimer -= 2;                                                             \
    if (racer->trailTimer <= 0) {                                                       \
        racer->trailTimer = 4;                                                          \
        newTrail = 1;                                                                   \
    }

/* The four parts of a boost: 1 the plane is held back, 2 the power rises, 3 full power, 4 it fades */
static inline void plane_boost_update(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    struct Object *trail;
    s32 extra, newTrail = 0;

    if (racer->boostState == 0)
        return;
    switch (racer->boostState) {
    case 1:
        EASE_UP(RACER_INFO(obj)->cameraDistance, -0x9000, 3);
        if (racer->boostKind == 2) {
            /* let go of A, wait, press it again at the right time */
            if (!(pad->held & PAD_A) && racer->repressStage == 0)
                racer->repressStage = 1;
            if (racer->repressStage == 1) {
                if (RACER_INFO(obj)->keyTime < 0xFF)
                    RACER_INFO(obj)->keyTime += 2;
                if (pad->held & PAD_A)
                    racer->repressStage = 2;
            }
        }
        racer->boostTime -= 2;
        if (racer->boostTime <= 0) {
            racer->boostState = 2;
            racer->trailTimer = 0;
            if ((u16)(RACER_INFO(obj)->keyTime - 6) <= 14) {
                racer->boostKind = 3;
                racer->trailKind = 2;
            }
        }
        if (racer->boostSteers) {
            racer->nose -= angle_diff_iwram(racer->nose, 0) >> 3;
            RACER_INFO(obj)->heading -= angle_diff_iwram(RACER_INFO(obj)->heading, racer->boostHeading) >> 3;
            racer->nose -= angle_diff_iwram(racer->nose, 0) >> 3;
            RACER_INFO(obj)->heading -= angle_diff_iwram(RACER_INFO(obj)->heading, racer->boostHeading) >> 3;
            pad->steer = 0;
            pad->pitch = 0;
        }
        break;
    case 2:
        EASE_UP(RACER_INFO(obj)->cameraDistance, 0x10000, 4);
        racer->boostPower += 0x3332;
        if (racer->boostPower > 0xFFFF) {
            racer->boostPower = 0x10000;
            racer->boostState = 3;
            if (racer->trailKind == 1) {
                racer->boostTime = racer->boostBase;
            } else {
                extra = racer_item_level(obj) * 0x2492;
                racer->boostTime = racer->boostBase + (extra * racer->boostExtra >> 16);
                if (racer->boostKind == 1 || racer->boostKind == 2)
                    racer->boostTime = racer->boostTime * 0xCCCC >> 16;
            }
        }
        BOOST_TRAIL();
        break;
    case 3:
        EASE_UP(RACER_INFO(obj)->cameraDistance, 0x10000, 4);
        racer->boostTime -= 2;
        if (racer->boostTime <= 0) {
            racer->boostState = 4;
            RACER_INFO(obj)->flags &= ~RACER_BOOST_HOLDS;
        }
        BOOST_TRAIL();
        break;
    case 4:
        racer->boostPower -= 0x1000;
        if (racer->boostPower <= 0)
            racer->boostPower = 0;
        EASE_UP(RACER_INFO(obj)->cameraDistance, 0, 4);
        if (RACER_INFO(obj)->cameraDistance <= 0)
            RACER_INFO(obj)->cameraDistance = 0;
        if (racer->boostPower == 0 && RACER_INFO(obj)->cameraDistance == 0) {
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
        ((s32 *)trail->data)[3] = racer->trailKind;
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

    if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_WOBBLE)) && !bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_HIT_SPIN))) {
        if (!racer->wobbling) {
            racer->wobbling = 1;
            racer->wobble[WOBBLE_ROLL_TARGET] = (s16)rng_b_u16() >> 3;
            racer->wobble[WOBBLE_YAW_TARGET] = (s16)rng_b_u16() >> 3;
            racer->wobble[WOBBLE_PITCH_TARGET] = (s16)rng_b_u16() >> 3;
        }
        WOBBLE_AXIS(racer->wobble[WOBBLE_ROLL_TARGET], racer->wobble[WOBBLE_ROLL], racer->wobble[WOBBLE_ROLL_SPEED]);
        WOBBLE_AXIS(racer->wobble[WOBBLE_YAW_TARGET], racer->wobble[WOBBLE_YAW], racer->wobble[WOBBLE_YAW_SPEED]);
        WOBBLE_AXIS(racer->wobble[WOBBLE_PITCH_TARGET], racer->wobble[WOBBLE_PITCH], racer->wobble[WOBBLE_PITCH_SPEED]);
    } else {
        roll = racer->wobble[WOBBLE_ROLL];
        roll -= roll >> 3;
        yaw = racer->wobble[WOBBLE_YAW];
        yaw -= yaw >> 3;
        pitch = racer->wobble[WOBBLE_PITCH];
        pitch -= pitch >> 3;
        roll -= roll >> 3;
        racer->wobble[WOBBLE_ROLL] = roll;
        yaw -= yaw >> 3;
        racer->wobble[WOBBLE_YAW] = yaw;
        pitch -= pitch >> 3;
        racer->wobble[WOBBLE_PITCH] = pitch;
    }
}

/* The plane stands askew while it flashes */
static inline void plane_ease_offsets(struct Object *obj, struct Racer *racer)
{
    if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_SHAKE))) {
        if (!racer->shaking) {
            racer->shaking = 1;
            racer->shakeRollTarget = (s16)rng_b_u16() >> 2;
            racer->shakeYawTarget = (s16)rng_b_u16() >> 2;
            racer->shakePitchTarget = (s16)rng_b_u16() >> 2;
        }
        racer->shakeRoll -= (racer->shakeRoll - racer->shakeRollTarget) >> 3;
        racer->shakeYaw -= (racer->shakeYaw - racer->shakeYawTarget) >> 3;
        racer->shakePitch -= (racer->shakePitch - racer->shakePitchTarget) >> 3;
        racer->shakeRoll -= (racer->shakeRoll - racer->shakeRollTarget) >> 3;
        racer->shakeYaw -= (racer->shakeYaw - racer->shakeYawTarget) >> 3;
        racer->shakePitch -= (racer->shakePitch - racer->shakePitchTarget) >> 3;
    } else {
        racer->shakeRoll -= racer->shakeRoll >> 3;
        racer->shakeYaw -= racer->shakeYaw >> 3;
        racer->shakePitch -= racer->shakePitch >> 3;
        racer->shakeRoll -= racer->shakeRoll >> 3;
        racer->shakeYaw -= racer->shakeYaw >> 3;
        racer->shakePitch -= racer->shakePitch >> 3;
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
#define AUTOPILOT_ANGLES()                                                              \
    old = racer->autopilotShownHeading;                                                 \
    racer->autopilotShownHeading -= angle_diff_iwram(racer->autopilotShownHeading, racer->autopilotHeading) >> 2; \
    turn = racer->autopilotShownHeading - old;                                          \
    racer->autopilotNose -= angle_diff_iwram(racer->autopilotNose, ram_atan2(-racer->autopilotAimY, \
        isqrt(racer->autopilotAimX * racer->autopilotAimX + racer->autopilotAimZ * racer->autopilotAimZ))) >> 3; \
    racer->autopilotBank -= angle_diff_iwram(racer->autopilotBank, turn << 4) >> 3

/* Flies the plane along the points of the autopilot, then lets go of it */
static inline void plane_autopilot(struct Object *obj, struct Racer *racer)
{
    const struct Checkpoint *point, *last, *end;
    s32 x, y, z, t, turn, first, p0, p1, p2, p3, accel, step, limit, speedStep, old, found, heading;
    s32 lineX, lineZ, side, forward, friction, speed;
    s32 dx, dz, xAxis, before, after;
    s32 sinHeading, cosHeading, sinNose, cosNose, sinBank, cosBank, sinBankCosHeading, cosBankSinHeading;

    t = racer->aimTime;
    first = racer->firstPoint;
    CURVE_VALUE(x, curveX);
    CURVE_VALUE(y, curveY);
    CURVE_VALUE(z, curveZ);

    if (racer->autopilotStage != 2) {
        /* the aim runs ahead of the plane: faster when it is near, slower when it is far */
        dx = (x - obj->x) >> 8;
        dz = (z - obj->z) >> 8;
        accel = (dx * dx >> 8) + (dz * dz >> 8) > 50 ? -32 : 32;
        racer->autopilotAimX = x - obj->x;
        racer->autopilotAimY = y - obj->y;
        racer->autopilotAimZ = z - obj->z;
        step = (racer->aimSpeed << 1) + (accel << 1);
        racer->aimSpeed += accel << 1;
        if (racer->aimSpeed < 0)
            racer->aimSpeed = 0;
        if (step > 0)
            racer->aimTime += step;
        if (racer->aimTime > 0xFFF) {
            point = &gAutopilotPoints[racer->curvePoint];
            if (racer->autopilotStage == 0 && point->leave) {
                racer->autopilotStage = 1;
                racer->autopilotTimer = 120;
                RACER_INFO(obj)->invincibleTimer = 120;
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    music_jingle_set_timer(120);
                last = point;
                found = 0;
                while (!found) {
                    if (last->next == -1) {
                        end = &gAutopilotPoints[last->end];
                        racer->leaveHeading = (s16)ram_atan2((last->x - end->x) << 8, (last->z - end->z) << 8);
                        found = 1;
                    } else {
                        last = &gAutopilotPoints[last->next];
                    }
                }
            }
            if (point->next != -1) {
                racer->curvePoint = point->next;
                point = &gAutopilotPoints[racer->curvePoint];
                racer->curveX[racer->firstPoint] = point->x << 8;
                racer->curveY[racer->firstPoint] = point->y << 8;
                racer->curveZ[racer->firstPoint] = point->z << 8;
                racer->firstPoint = (racer->firstPoint + 1) % 4;
                racer->aimTime = 0;
            } else {
                racer->aimTime = 0x1000;
                racer->autopilotStage = 2;
            }
        }
    }

    heading = ram_atan2(racer->autopilotAimX, racer->autopilotAimZ);
    racer->autopilotHeading -= angle_diff_iwram(racer->autopilotHeading, heading) >> 2;

    speedStep = 0;
    limit = 0;
    if (racer->autopilotStage == 0) {
        RACER_INFO(obj)->invincibleTimer = 122;
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        RACER_INFO(obj)->cameraHeading += 0x200;
        if (RACER_INFO(obj)->cameraHeight < 3000) {
            RACER_INFO(obj)->cameraHeight += 100;
            if (RACER_INFO(obj)->cameraHeight > 3000)
                RACER_INFO(obj)->cameraHeight = 3000;
        }
        AUTOPILOT_ANGLES();
        limit = racer->autopilotSpeed;
        speedStep = 655;
    } else if (racer->autopilotStage == 1) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        if (RACER_INFO(obj)->cameraHeight > 0 && racer->autopilotTimer < 60) {
            RACER_INFO(obj)->cameraHeight -= 100;
            if (RACER_INFO(obj)->cameraHeight < 0)
                RACER_INFO(obj)->cameraHeight = 0;
        }
        if (racer->autopilotTimer > 0) {
            step = angle_diff_iwram(racer->leaveHeading, RACER_INFO(obj)->cameraHeading);
            if (step < 0)
                step += 0x10000;
            racer->viewTurnStep = sdiv(step, racer->autopilotTimer);
            RACER_INFO(obj)->cameraHeading += racer->viewTurnStep * 2;
        } else {
            RACER_INFO(obj)->invincibleTimer = 4;
        }
        AUTOPILOT_ANGLES();
        racer->autopilotTimer -= 2;
        if (racer->autopilotTimer <= 0)
            racer->autopilotTimer = 0;
        limit = 0x10000;
        speedStep = -655;
    } else if (racer->autopilotStage == 2) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        RACER_INFO(obj)->invincibleTimer = 4;
        AUTOPILOT_ANGLES();
        /* the plane has crossed the line through the last point */
        lineX = (s16)sin_fx((s16)racer->autopilotShownHeading);
        lineZ = (s16)cos_fx((s16)racer->autopilotShownHeading);
        dx = x - obj->prevX;
        dz = z - obj->prevZ;
        before = dx * lineX + dz * lineZ;
        dx = x - obj->x;
        dz = z - obj->z;
        after = dx * lineX + dz * lineZ;
        if ((before <= 0 && after >= 0) || (before >= 0 && after <= 0)) {
            RACER_INFO(obj)->flags &= ~RACER_AUTOPILOT;
            racer->autopilotShownHeading = racer->leaveHeading;
        }
    }

    friction = obj->sideSpeed > 0 ? -5 : obj->sideSpeed < 0 ? 5 : 0;
    forward = (racer->speed << 1) + (speedStep << 1);
    forward = (forward * racer->topSpeed >> 16) + (racer->boostPower * 0x780 >> 16);
    side = (obj->sideSpeed << 1) + (friction << 1) + (racer->slideSpeed << 1);
    cosBank = (s16)cos_fx((s16)racer->autopilotBank);
    sinBank = (s16)sin_fx((s16)racer->autopilotBank);
    cosNose = (s16)cos_fx((s16)racer->autopilotNose);
    sinNose = (s16)sin_fx((s16)racer->autopilotNose);
    cosHeading = (s16)cos_fx(racer->autopilotHeading);
    sinHeading = (s16)sin_fx(racer->autopilotHeading);
    xAxis = (sinNose * (sinHeading * sinBank >> 12) >> 12) + (cosBank * cosHeading >> 12);
    sinBankCosHeading = cosHeading * sinBank >> 12;
    cosBankSinHeading = cosBank * sinHeading >> 12;
    obj->speedX = (side * xAxis >> 12) + (forward * (sinHeading * cosNose >> 12) >> 12);
    obj->speedY = (side * (sinBank * cosNose >> 12) >> 12) - (sinNose * forward >> 12);
    obj->speedZ = (side * ((sinBankCosHeading * sinNose >> 12) - cosBankSinHeading) >> 12)
        + (forward * (cosNose * cosHeading >> 12) >> 12);
    RACER_INFO(obj)->heading = racer->autopilotShownHeading;
    racer->nose = racer->autopilotNose;
    racer->bank = racer->autopilotBank;
    speed = racer->speed + (speedStep << 1);
    if (speedStep > 0) {
        if (speed > limit)
            speed = limit;
    } else if (speedStep < 0) {
        if (speed < limit)
            speed = limit;
    }
    racer->speed = speed;
    obj->forwardSpeed = forward >> 1;
    RACER_INFO(obj)->relativeSpeed = (forward >> 1) * racer->speedScale >> 12;
}

/* Turns an angle that nothing holds any more back to 0 */
#define ANGLE_BACK(angle)                                                               \
    if (angle) {                                                                        \
        s32 rest = angle - (angle_diff_iwram(angle, 0) >> 3);                           \
                                                                                        \
        if (rest == 7)                                                                  \
            angle = 0;                                                                  \
        else                                                                            \
            angle = rest;                                                               \
    }

/* The angles of the picture: what the flight model wants plus all the swinging, rolling and wobbling */
static inline void plane_set_angles(struct Object *obj, struct Racer *racer)
{

    RACER_INFO(obj)->bobPhase += (racer->speed << 12) >> 16;
    RACER_INFO(obj)->bobPhaseY += (racer->speed << 11) >> 16;
    ((s16 *)&obj->bob)[0] = (s16)sin_fx((s16)RACER_INFO(obj)->bobPhase) * ((racer->speed << 9) >> 16) >> 12;
    ((s16 *)&obj->bob)[1] = (s16)sin_fx((s16)RACER_INFO(obj)->bobPhaseY) * ((racer->speed << 9) >> 16) >> 12;
    if (racer->hitState != 1)
        ANGLE_BACK(racer->rollAngle);
    if (racer->hitState != 5)
        ANGLE_BACK(racer->boostRollAngle);
    if (racer->hitState != 2)
        ANGLE_BACK(RACER_INFO(obj)->loopAngle);
    obj->yaw = racer->nose + RACER_INFO(obj)->loopAngle + racer->hitYaw + racer->wobble[WOBBLE_YAW] + racer->shakeYaw;
    obj->pitch = RACER_INFO(obj)->leanHeading + RACER_INFO(obj)->heading + racer->spinPitch + racer->wobble[WOBBLE_PITCH] + racer->shakePitch;
    obj->roll = racer->bank + RACER_INFO(obj)->extraRoll + racer->rollAngle + racer->wobble[WOBBLE_ROLL] + racer->shakeRoll + racer->boostRollAngle;
    ((s16 *)&RACER_INFO(obj)->bankAndNose)[0] = racer->bank;
    ((s16 *)&RACER_INFO(obj)->bankAndNose)[1] = racer->nose;
    RACER_INFO(obj)->flightHeading = RACER_INFO(obj)->heading;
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
    if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_AUTOPILOT)))
        plane_autopilot(obj, racer);
    else
        planePlayer(obj, racer, pad);
    plane_set_angles(obj, racer);
}
