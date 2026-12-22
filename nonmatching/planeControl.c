/* What the keys do to a player's plane: turning, banking, pitch, stunts, boosts, the autopilot
   (draft, does not match) */
#include "plane.h"

extern const struct Checkpoint *gAutopilotPoints;   /* 0x020162F8, 12 bytes each */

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
        if (racer->edgeList == 1 && pad->steer >= 0)
            pad->held &= ~PAD_R;
        else if (racer->edgeList == 2 && pad->steer <= 0)
            pad->held &= ~PAD_R;
        pad->held &= ~PAD_L;
    }
    if (RACER_INFO(obj)->flags & RACER_HIT) {
        pad->steer >>= 1;
        pad->pitch = 0;
        pad->held = 0;
        pad->pressed = 0;
    } else if (RACER_INFO(obj)->flags & (0x800000 | RACER_HIT_SPIN)) {
        pad->steer = 0;
        pad->pitch = 0;
        pad->held = 0;
        pad->pressed = 0;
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
    struct RacerInfo *info = RACER_INFO(obj);
    s32 wanted, diff, step, rate, turn;

    if (pad->steer) {
        if (pad->held & PAD_L)
            wanted = racer->turnRate;
        else if (pad->held & PAD_R)
            wanted = -(pad->steer * 3 << 15) >> 8;
        else
            wanted = -(pad->steer * 0xFFFF) >> 8;
    } else {
        wanted = 0;
    }
    diff = wanted - racer->turnRate;
    step = 0;
    if (diff > 0)
        step = racer->unk1E8 * (pad->held & PAD_R ? 300 : 200) * 2;
    else if (diff < 0)
        step = racer->unk1E8 * (pad->held & PAD_R ? -300 : -200) * 2;
    if (step) {
        rate = racer->turnRate + step;
        if ((step > 0 && rate > wanted) || (step < 0 && rate < wanted))
            rate = wanted;
        racer->turnRate = rate;
    }

    rate = curve_step(gTurnSteps, racer->turnRate);
    turn = (racer->unk1E4 * rate >> 8) * 2;
    if (racer->edgeTurn == 0) {
        info->heading += turn;
        racer->unkC = 0x100;
    } else if ((racer->edgeTurn ^ turn) >= 0) {
        info->heading += turn;
        racer->unkC = 0x100;
    } else {
        /* steering against the wall loses its effect in eight calls */
        info->heading += turn * racer->unkC >> 8;
        racer->unkC -= 32;
        if (racer->unkC < 0)
            racer->unkC = 0;
    }
    info->heading += racer->edgeTurn;
    info->unk10 += angle_diff_iwram(rate << 5, info->unk10) >> 3;
    info->unk10 += angle_diff_iwram(rate << 5, info->unk10) >> 3;
}

/* Banks to the angle that belongs to the turn rate and swings past it a few times */
static inline void plane_bank(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 wanted, level, diff, accel, next, swing, damping;

    wanted = curve_step(gBankSteps, racer->turnRate);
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
        switch (wanted) {
        case 0x2800:
        case -0x2800:
            racer->bankScale = 64;
            racer->bankSwings = 3;
            swing = 256;
            break;
        case 0x1AA8:
        case -0x1AA8:
            racer->bankScale = 64;
            racer->bankSwings = 1;
            swing = 128;
            break;
        case 0:
            racer->bankScale = 64;
            racer->bankSwings = 3;
            swing = 64;
            break;
        default:
            racer->bankScale = 256;
            racer->bankSwings = 0;
            swing = 0;
            break;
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
    accel = 0;
    if (diff) {
        accel = pad->steer ? racer->unk1E8 : racer->unk1EC;
        if ((diff > 0 && racer->bankSpeed < 0) || (diff < 0 && racer->bankSpeed > 0))
            accel <<= 11;
        else
            accel <<= 10;
        if (diff < 0)
            accel = -accel;
        accel >>= 8;
    }
    if (racer->bankSwings == 0)
        accel = accel * racer->bankScale >> 8;
    next = racer->bank + racer->bankSpeed * 2 + accel * 2;
    accel = brake_for(racer->bank, racer->bankSpeed, accel, wanted);
    if (racer->bank != next && ((racer->bank <= wanted && wanted <= next) || (racer->bank >= wanted && wanted >= next))) {
        if (racer->bankSwings == 0) {
            racer->bankOvershoot = -racer->bankOvershoot;
        } else {
            damping = pad->held & PAD_R ? 160 : pad->steer ? 128 : 64;
            racer->bankSwings--;
            racer->bankOvershoot = racer->bankOvershoot * -damping >> 8;
            if (racer->bankSwings == 0 && level)
                racer->bankOvershoot = 0;
        }
    }
    if (wanted == 0 && racer->bankSwings == 0) {
        racer->bankSpeed = 0;
        racer->bank = 0;
    } else {
        racer->bankSpeed += accel * 2;
        racer->bank = next;
    }
    info->unk18 += angle_diff_iwram(info->unk10 * 3 >> 3, info->unk18) >> 4;
    info->unk18 += angle_diff_iwram(info->unk10 * 3 >> 3, info->unk18) >> 4;
}

/* The nose goes to 0x1800 up or down, not when the plane is already at the end of its height */
static inline void plane_pitch_input(struct Racer *racer, struct Pad *pad)
{
    s32 wanted = 0, diff, accel, nose, next;

    if (pad->pitch && !(pad->pitch < 0 && racer->atBottom > 1) && !(pad->pitch > 0 && racer->atTop))
        wanted = -(pad->pitch * 3 << 11) >> 8;
    nose = racer->nose;
    diff = wanted - nose;
    accel = diff > 0 ? 128 : diff < 0 ? -128 : 0;
    next = nose + racer->noseSpeed * 2 + accel * 2;
    accel = brake_for(nose, racer->noseSpeed, accel, wanted);
    racer->noseSpeed += accel * 2;
    if (wanted == 0 && ((nose <= 0 && next >= 0) || (nose >= 0 && next <= 0)))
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
    } else if (racer->slideSpeed > 0) {
        racer->slideSpeed -= 16;
        if (racer->slideSpeed < 0)
            racer->slideSpeed = 0;
    } else if (racer->slideSpeed < 0) {
        racer->slideSpeed += 16;
        if (racer->slideSpeed > 0)
            racer->slideSpeed = 0;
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
    struct RacerInfo *info = RACER_INFO(obj);
    struct Object *trail;
    s32 newTrail = 0;

    if (racer->boostState == 0)
        return;
    switch (racer->boostState) {
    case 1:
        EASE_UP(info->unk2C, -0x9000, 3);
        if (racer->boostKind == 2) {
            /* let go of A, wait, press it again at the right time */
            if (!(pad->held & PAD_A) && racer->unk50 == 0)
                racer->unk50 = 1;
            if (racer->unk50 == 1) {
                if (info->unk5A < 0xFF)
                    info->unk5A += 2;
                if (pad->held & PAD_A)
                    racer->unk50 = 2;
            }
        }
        racer->boostTime -= 2;
        if (racer->boostTime <= 0) {
            racer->trailTimer = 0;
            racer->boostState = 2;
            if ((u16)(info->unk5A - 6) <= 14) {
                racer->boostKind = 3;
                racer->unk40 = 2;
            }
        }
        if (racer->boostSteers) {
            EASE_ANGLE(racer->nose, 0, 3);
            EASE_ANGLE(info->heading, racer->boostHeading, 3);
            pad->steer = 0;
            pad->pitch = 0;
        }
        break;
    case 2:
        EASE_UP(info->unk2C, 0x10000, 4);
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
        EASE_UP(info->unk2C, 0x10000, 4);
        racer->boostTime -= 2;
        if (racer->boostTime <= 0) {
            racer->boostState = 4;
            info->flags &= ~0x1000000;
        }
        newTrail = boost_trail(racer);
        break;
    case 4:
        racer->boostPower -= 0x1000;
        if (racer->boostPower <= 0)
            racer->boostPower = 0;
        EASE_UP(info->unk2C, 0, 4);
        if (info->unk2C <= 0)
            info->unk2C = 0;
        if (racer->boostPower == 0 && info->unk2C == 0) {
            racer->boostState = 0;
            racer->trailTimer = 0;
            info->flags &= ~RACER_BOOST;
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

/* {wanted, value, speed}: a value that swings to a random target, then to the next one */
static inline void wobble_axis(s32 *axis)
{
    s32 old = axis[1];
    s32 diff = axis[0] - old;
    s32 accel = diff > 0 ? 64 : diff < 0 ? -64 : 0;
    s32 next = old + axis[2] * 2 + accel * 2;

    accel = brake_for(old, axis[2], accel, axis[0]);
    axis[2] += accel * 2;
    axis[1] = next;
    if ((axis[0] >= old && axis[0] <= next) || (axis[0] <= old && axis[0] >= next))
        axis[0] = (s16)rng_b_u16() >> 3;
}

static inline void plane_wobble(struct Object *obj, struct Racer *racer)
{
    if (bit_get(RACER_INFO(obj)->flags, 13) && !bit_get(RACER_INFO(obj)->flags, 8)) {
        if (!racer->unk124) {
            racer->unk124 = 1;
            racer->unkEC[5] = (s16)rng_b_u16() >> 3;
            racer->unkEC[8] = (s16)rng_b_u16() >> 3;
            racer->unkEC[11] = (s16)rng_b_u16() >> 3;
        }
        wobble_axis(&racer->unkEC[5]);
        wobble_axis(&racer->unkEC[8]);
        wobble_axis(&racer->unkEC[11]);
    } else {
        EASE(racer->unkEC[9], 0, 3);
        EASE(racer->unkEC[6], 0, 3);
        EASE(racer->unkEC[12], 0, 3);
    }
}

/* The plane stands askew while it flashes */
static inline void plane_ease_offsets(struct Object *obj, struct Racer *racer)
{
    if (bit_get(RACER_INFO(obj)->flags, 21)) {
        if (!racer->unk140) {
            racer->unk140 = 1;
            racer->unk128 = (s16)rng_b_u16() >> 2;
            racer->unk130 = (s16)rng_b_u16() >> 2;
            racer->unk138 = (s16)rng_b_u16() >> 2;
        }
        EASE(racer->unk134, racer->unk130, 3);
        EASE(racer->unk12C, racer->unk128, 3);
        EASE(racer->unk13C, racer->unk138, 3);
    } else {
        EASE(racer->unk12C, 0, 3);
        EASE(racer->unk134, 0, 3);
        EASE(racer->unk13C, 0, 3);
    }
}

/* Curve through p1 and p2, t 0-0x1000 */
static inline s32 curve_value(s32 p0, s32 p1, s32 p2, s32 p3, s32 t)
{
    s32 cubic = ((p1 * 3 - p0 - p2 * 3 + p3) * t >> 12) * t >> 12;
    s32 square = (t * (p0 * 2 - p1 * 5 + p2 * 4 - p3) >> 12) * t >> 12;

    return ((t * cubic >> 12) + square + ((p2 - p0) * t >> 12) + p1 * 2) >> 1;
}

/* Flies the plane along the points of the autopilot, then lets go of it */
static inline void plane_autopilot(struct Object *obj, struct Racer *racer)
{
    struct RacerInfo *info = RACER_INFO(obj);
    const struct Checkpoint *point;
    s32 x, y, z, t, dx, dz, p0, p1, p2, p3, accel, step, limit, speedStep, old, turn, side, forward, friction, speed;
    s32 sinHeading, cosHeading, sinNose, cosNose, sinBank, cosBank;

    p0 = racer->unk1D8;
    p1 = (p0 + 1) % 4;
    p2 = (p0 + 2) % 4;
    p3 = (p0 + 3) % 4;
    t = racer->unk19C[1];
    x = curve_value(racer->curveX[p0], racer->curveX[p1], racer->curveX[p2], racer->curveX[p3], t);
    y = curve_value(racer->curveY[p0], racer->curveY[p1], racer->curveY[p2], racer->curveY[p3], t);
    z = curve_value(racer->curveZ[p0], racer->curveZ[p1], racer->curveZ[p2], racer->curveZ[p3], t);

    if (racer->unk14C != 2) {
        /* the aim runs ahead of the plane: faster when it is near, slower when it is far */
        dx = (x - obj->x) >> 8;
        dz = (z - obj->z) >> 8;
        accel = (dx * dx >> 8) + (dz * dz >> 8) <= 50 ? 32 : -32;
        racer->unk16C[0] = x - obj->x;
        racer->unk16C[1] = y - obj->y;
        racer->unk16C[2] = z - obj->z;
        step = racer->unk19C[0] * 2 + accel * 2;
        racer->unk19C[0] += accel * 2;
        if (racer->unk19C[0] < 0)
            racer->unk19C[0] = 0;
        if (step > 0)
            racer->unk19C[1] += step;
        if (racer->unk19C[1] > 0xFFF) {
            point = &gAutopilotPoints[racer->curvePoint];
            if (racer->unk14C == 0 && POINT_LEAVE(point)) {
                racer->unk14C = 1;
                racer->unk150[0] = 120;
                info->invincibleTimer = 120;
                if (info->index == gLocalPlayerIndex)
                    music_jingle_set_timer(120);
                while (POINT_NEXT(point) != -1)
                    point = &gAutopilotPoints[POINT_NEXT(point)];
                racer->unk16C[3] = (s16)ram_atan2((point->x - gAutopilotPoints[POINT_END(point)].x) << 8,
                                                  (point->z - gAutopilotPoints[POINT_END(point)].z) << 8);
                point = &gAutopilotPoints[racer->curvePoint];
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

    racer->unk15C -= angle_diff_iwram(racer->unk15C, ram_atan2(racer->unk16C[0], racer->unk16C[2])) >> 2;
    old = racer->unk168;
    racer->unk168 -= angle_diff_iwram(racer->unk168, racer->unk15C) >> 2;
    turn = racer->unk168 - old;
    racer->unk164 -= angle_diff_iwram(racer->unk164, ram_atan2(-racer->unk16C[1],
        isqrt(racer->unk16C[0] * racer->unk16C[0] + racer->unk16C[2] * racer->unk16C[2]))) >> 3;
    racer->unk160 -= angle_diff_iwram(racer->unk160, turn << 4) >> 3;

    speedStep = 0;
    limit = 0;
    if (racer->unk14C == 0) {
        info->invincibleTimer = 122;
        if (info->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        info->unk38 += 0x200;
        if (info->unk34 < 3000) {
            info->unk34 += 100;
            if (info->unk34 > 3000)
                info->unk34 = 3000;
        }
        speedStep = 655;
        limit = racer->autopilotSpeed;
    } else if (racer->unk14C == 1) {
        if (info->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        if (info->unk34 > 0 && racer->unk150[0] < 60) {
            info->unk34 -= 100;
            if (info->unk34 < 0)
                info->unk34 = 0;
        }
        if (racer->unk150[0] > 0) {
            step = angle_diff_iwram(racer->unk16C[3], info->unk38);
            if (step < 0)
                step += 0x10000;
            racer->unk150[1] = sdiv(step, racer->unk150[0]);
            info->unk38 += racer->unk150[1] * 2;
        } else {
            info->invincibleTimer = 4;
        }
        racer->unk150[0] -= 2;
        if (racer->unk150[0] <= 0)
            racer->unk150[0] = 0;
        speedStep = -655;
        limit = 0x10000;
    } else if (racer->unk14C == 2) {
        if (info->index == gLocalPlayerIndex)
            music_jingle_set_timer(4);
        info->invincibleTimer = 4;
        /* the plane has crossed the line through the last point */
        sinHeading = (s16)sin_fx((s16)racer->unk168);
        cosHeading = (s16)cos_fx((s16)racer->unk168);
        step = (x - obj->prevX) * sinHeading + (z - obj->prevZ) * cosHeading;
        old = (x - obj->x) * sinHeading + (z - obj->z) * cosHeading;
        if ((step >= 0 && old <= 0) || (step <= 0 && old >= 0)) {
            info->flags &= ~0x800000;
            racer->unk168 = racer->unk16C[3];
        }
    }

    friction = obj->unk48 > 0 ? -5 : obj->unk48 < 0 ? 5 : 0;
    side = (racer->slideSpeed + friction + obj->unk48) * 2;
    forward = ((racer->speed * 2 + speedStep * 2) * racer->topSpeed >> 16) + (racer->boostPower * 0x780 >> 16);
    sinHeading = (s16)sin_fx(racer->unk15C);
    cosHeading = (s16)cos_fx(racer->unk15C);
    sinNose = (s16)sin_fx(racer->unk164);
    cosNose = (s16)cos_fx(racer->unk164);
    sinBank = (s16)sin_fx(racer->unk160);
    cosBank = (s16)cos_fx(racer->unk160);
    obj->speedX = (((sinNose * (sinBank * sinHeading >> 12) >> 12) + (cosHeading * cosBank >> 12)) * side >> 12)
        + ((cosNose * sinHeading >> 12) * forward >> 12);
    obj->speedY = (side * (cosNose * sinBank >> 12) >> 12) - (forward * sinNose >> 12);
    obj->speedZ = (side * ((sinNose * (sinBank * cosHeading >> 12) >> 12) - (cosBank * sinHeading >> 12)) >> 12)
        + ((cosHeading * cosNose >> 12) * forward >> 12);
    info->heading = racer->unk168;
    racer->nose = racer->unk164;
    racer->bank = racer->unk160;
    speed = racer->speed + speedStep * 2;
    if ((speedStep > 0 && speed > limit) || (speedStep < 0 && speed < limit))
        speed = limit;
    racer->speed = speed;
    obj->unk50 = forward >> 1;
    info->unk48 = racer->speedScale * (forward >> 1) >> 12;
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
    struct RacerInfo *info = RACER_INFO(obj);

    info->unk20 += racer->speed >> 4;
    info->unk24 += racer->speed >> 5;
    obj->unk90[1] = (racer->speed >> 7) * (s16)sin_fx((s16)info->unk20) >> 12;
    ((s16 *)obj->unk90)[3] = (racer->speed >> 7) * (s16)sin_fx((s16)info->unk24) >> 12;
    if (racer->hitState != 1)
        ANGLE_BACK(racer->rollAngle);
    if (racer->hitState != 5)
        ANGLE_BACK(racer->boostRollAngle);
    if (racer->hitState != 2)
        ANGLE_BACK(info->unk14);
    obj->yaw = racer->unk134 + racer->unkEC[9] + racer->nose + info->unk14 + HIT_YAW(racer);
    obj->pitch = racer->unk13C + racer->unkEC[12] + info->unk18 + info->heading + SPIN_PITCH(racer);
    obj->roll = racer->boostRollAngle + racer->unk12C + racer->unkEC[6] + racer->rollAngle + racer->bank + info->unk1C;
    info->unk54 = racer->bank;
    *(s16 *)((u8 *)info + 0x56) = racer->nose;
    info->unk58 = info->heading;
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
