/* Moves a player's plane: height, speed, the loop and both kinds of crash (draft, does not match) */
#include "plane.h"

static inline void plane_sfx(struct Object *obj, s32 sfx, s32 volume)
{
    if (RACER_INFO(obj)->index == gLocalPlayerIndex && gGameSetup.phase == 7)
        gamesfx_play(sfx, volume, 0x10000, 1, 10, 0);
    else
        gamesfx_play_at(obj->x, obj->y, obj->z, sfx, volume, 0x10000, 2, 10, 0);
}

/* The plane touches the ground with its belly: a ring of eight particles, cruising speed */
static inline void plane_belly_landing(struct Object *obj, struct Racer *racer)
{
    struct Particle *part;
    s32 i, sin, cos, forward, vx, vz, dx, dz;

    racer->verticalSpeed = 0;
    obj->y = racer->minY;
    racer->speed = racer->cruiseSpeed;
    racer->unkE4 >>= 1;
    plane_sfx(obj, 0x8E, 70);
    if (racer->boostState)
        racer->boostState = 4;
    sin = (s16)sin_fx(RACER_INFO(obj)->heading);
    cos = (s16)cos_fx(RACER_INFO(obj)->heading);
    forward = racer->topSpeed * racer->speed >> 16;
    vx = (cos * racer->unkE4 >> 12) + (sin * forward >> 12);
    vz = (sin * -racer->unkE4 >> 12) + (cos * forward >> 12);
    for (i = -4; i < 4; i++) {
        part = particle_new_reserved();
        if (part) {
            dx = (s16)sin_fx((s16)(i << 13)) * 1000;
            dz = (s16)cos_fx((s16)(i << 13)) * 1000;
            part->x = obj->x + (dx >> 12);
            part->y = obj->y;
            part->z = obj->z + (dz >> 12);
            part->vx = vx + (dx >> 16);
            part->vy = 100;
            part->vz = vz + (dz >> 16);
            part->life = 30;
            part->flags = 0x529;
        }
    }
}

/* Height. The plane may fly between minY and maxY + 1000; within 500 of both ends it is slowed down so that
   it stops there, and without a key it drifts back out of these zones. */
static inline void plane_vertical(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 bottom = racer->minY;
    s32 top = racer->maxY + 1000;
    s32 bottomZone = racer->minY + 500;
    s32 topZone = racer->maxY + 500;
    s32 zone, accel, target, diff, next, step, stop;

    if ((RACER_INFO(obj)->flags & RACER_ON_ROUTE) && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN)))
        racer->verticalSpeed = obj->unk4C;
    zone = 0;
    accel = 0;
    if (pad->pitch > 0) {
        target = racer->atTop ? 0 : racer->climbSpeed;
        racer->atBottom = 0;
    } else if (pad->pitch < 0) {
        target = racer->atBottom > 1 ? 0 : -racer->diveSpeed;
        racer->atTop = 0;
    } else {
        target = 0;
    }
    diff = target - racer->verticalSpeed;

    if (racer->verticalSpeed < 0 && obj->y <= bottom) {
        if (racer->verticalSpeed + 20 <= 0) {
            plane_belly_landing(obj, racer);
            zone = 2;
        } else {
            racer->verticalSpeed = 0;
            obj->y = bottom;
            zone = 1;
        }
        target = 0;
    } else if (racer->verticalSpeed < 0 && obj->y <= bottomZone && racer->verticalSpeed < -racer->diveSpeed) {
        zone = 3;
        target = racer->verticalSpeed;
    } else if (racer->verticalSpeed < 0 && obj->y <= bottomZone && racer->atBottom == 0) {
        accel = stop_distance(racer->verticalSpeed, bottom - obj->y);
        target = 0;
        if (diff > 0) {
            target = racer->climbSpeed;
            accel += racer->climbAccel;
        }
        zone = 4;
    } else if (racer->verticalSpeed >= 0 && obj->y < bottomZone && diff <= 0) {
        target = racer->climbSpeed;
        accel = racer->riseAccel;
        if (racer->verticalSpeed > 0) {
            stop = stop_distance(racer->verticalSpeed, -accel);
            if (stop > bottomZone - obj->y)
                accel = -accel;
        }
        zone = 5;
    } else if (racer->verticalSpeed > 0 && obj->y >= top) {
        racer->verticalSpeed = 0;
        obj->y = top;
        zone = 6;
        target = 0;
    } else if (racer->verticalSpeed > 0 && obj->y >= topZone) {
        accel = stop_distance(racer->verticalSpeed, top - obj->y);
        target = 0;
        if (diff < 0) {
            target = -racer->diveSpeed;
            accel -= racer->diveAccel;
        }
        zone = 7;
    } else if (racer->verticalSpeed <= 0 && obj->y > topZone && diff >= 0) {
        target = -racer->diveSpeed;
        accel = -racer->sinkAccel;
        if (racer->verticalSpeed < 0) {
            stop = stop_distance(racer->verticalSpeed, -accel);
            if (stop < topZone - obj->y)
                accel = -accel;
        }
        zone = 8;
    } else if (diff > 0) {
        accel = pad->pitch ? racer->climbAccel : racer->riseAccel;
    } else if (diff < 0) {
        accel = pad->pitch ? -racer->diveAccel : -racer->sinkAccel;
    }

    step = racer->verticalSpeed * 2 + accel * 2;
    if (zone == 5) {
        if (obj->y + step > bottomZone)
            racer->atBottom++;
    } else if (zone == 8) {
        if (obj->y + step > topZone)
            racer->atTop = 1;
    }
    next = racer->verticalSpeed + accel * 2;
    if ((racer->verticalSpeed < target && next < target) || (racer->verticalSpeed > target && next > target))
        racer->verticalSpeed = next;
    else
        racer->verticalSpeed = target;
    obj->unk4C = racer->verticalSpeed;
    obj->speedY = step;
}

/* L and down: a circle; after three quarters a booster that was collected before the loop goes off */
static inline void plane_loop(struct Object *obj, struct Racer *racer)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 step, angle, next;

    step = racer->stuntSpeed * 2 + racer->stuntAccel * 2;
    racer->stuntSpeed += racer->stuntAccel * 2;
    angle = info->unk14;
    next = angle + step;
    if (angle_reaches(step, angle, next, 0x10000)) {
        racer->stuntAccel = 0;
        racer->stuntSpeed = 0;
        racer->hitState = 0;
        info->flags &= ~0x4010;
        racer->engineState = 1;
        next = 0;
    } else if (step < 0 && angle >= -0xC000 && next <= -0xC000) {
        if (info->flags & 0x400000) {
            info->flags &= ~0x400000;
            if (info->index == gLocalPlayerIndex)
                gamesfx_play(0x8C, 0x7F, 0x10000, 1, 10, 0);
            racer->boostStunt = 2;
            racer->boostState = 1;
            racer->boostTime = 20;
            racer->boostHeading = 0;
            racer->unk44 = 20;
            racer->boostSteers = 0;
            racer->unk40 = 1;
            racer->boostKind = 0;
            racer->unk50 = 0;
            info->flags = (info->flags & ~0xC00) | 0x1000040;
            info->unk5A = 0;
        }
    } else {
        stunt_slow_down(racer, angle, next);
    }
    RACER_INFO(obj)->unk14 = next;
    step = 0;
    if (racer->hitState == 2)
        step = racer->loopY + ((s16)sin_fx((s16)(next >> 1)) * -3000 >> 12) - obj->y;
    obj->speedY = step;
}

/* kind 1-3: the first contact with the ground, the bounces after it */
static inline void plane_impact(struct Object *obj, struct Racer *racer, s32 water, s32 volume, s32 vy)
{
    struct Particle *part;
    s32 i, sfx, vx, vz, dx, dz;
    u32 picture;

    vx = obj->speedX >> 1;
    vz = obj->speedZ >> 1;
    if (racer->unk144[0] == 2) {
        sfx = water;
        picture = gFloorParticlePictures[3];
    } else {
        sfx = 0x8E;
        picture = gFloorParticlePictures[racer->unk144[0]];
    }
    plane_sfx(obj, sfx, volume);
    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
        for (i = -8; i < 8; i++) {
            part = particle_new_reserved();
            if (part) {
                dx = (s16)sin_fx((s16)(i << 13)) * 500;
                dz = (s16)cos_fx((s16)(i << 13)) * 500;
                part->x = obj->x + (dx >> 12);
                part->y = 0;
                part->z = obj->z + (dz >> 12);
                part->vx = vx + (dx >> 16);
                part->vz = vz + (dz >> 16);
                part->vy = vy + (vy * (s32)((rng_a_u16() - 0x8000) >> 1) >> 16);
                part->life = 40;
                part->flags = picture | 0x510;
            }
        }
    }
}

static inline void plane_smoke(struct Object *obj, s32 dx, s32 dy, s32 dz)
{
    struct Particle *part = particle_new_reserved();

    if (part) {
        part->x = obj->x + dx;
        part->y = obj->y + dy;
        part->z = obj->z + dz;
        part->vx = rng_a_u16() >> 9;
        part->vy = rng_a_u16() >> 9;
        part->vz = rng_a_u16() >> 9;
        part->life = 40;
        part->flags = 0x513;
    }
}

#define HIT_YAW(racer) (*(s16 *)((u8 *)(racer) + 0x66))
#define SPIN_PITCH(racer) (*(s16 *)((u8 *)(racer) + 0x6E))

static inline s32 tumble_floor(struct Racer *racer, s32 yaw)
{
    s32 sin = (s16)sin_fx((s16)(yaw >> 1));

    return racer->minY + ((sin * sin >> 12) * 2000 >> 12);
}

/* Shot down: falls to the ground, then rolls over twice */
static inline void plane_tumble(struct Object *obj, struct Racer *racer)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 step, floor, yaw, wanted;

    if (racer->hitStage == 0) {
        step = racer->stuntSpeed * 2 + racer->stuntAccel * 2;
        racer->stuntSpeed += racer->stuntAccel * 2;
        floor = tumble_floor(racer, HIT_YAW(racer));
        if (obj->y + step > floor) {
            wanted = racer->stuntSpeed * -50;
            if (wanted > 0x4000)
                wanted = 0x4000;
            HIT_YAW(racer) -= angle_diff_iwram(HIT_YAW(racer), wanted) >> 3;
            HIT_YAW(racer) -= angle_diff_iwram(HIT_YAW(racer), wanted) >> 3;
            if (info->index == gLocalPlayerIndex) {
                plane_smoke(obj, 0, 0, 0);
                plane_smoke(obj, obj->speedX >> 2, obj->speedY >> 2, obj->speedZ >> 2);
            }
        } else {
            s32 vy = -racer->stuntSpeed;

            step = floor - obj->y;
            racer->stuntSpeed = 0;
            racer->hitStage = 1;
            plane_impact(obj, racer, 0xD7, 127, vy);
        }
    } else if (racer->hitStage == 1) {
        yaw = HIT_YAW(racer) + 0x1000;
        step = tumble_floor(racer, yaw) - obj->y;
        if (HIT_YAW(racer) < 0 && yaw >= 0) {
            racer->hitBounces++;
            if (racer->hitBounces == 1) {
                HIT_YAW(racer) = yaw;
                plane_impact(obj, racer, 0xD8, 96, 200);
            } else if (racer->hitBounces == 2) {
                step = 0;
                HIT_YAW(racer) = 0;
                racer->engineState = 1;
                racer->hitStage = 0;
                racer->atTop = 0;
                racer->hitBounces = 0;
                racer->hitState = 0;
                racer->atBottom = 2;
                info->flags &= ~RACER_HIT;
                plane_impact(obj, racer, 0xD8, 64, 100);
            } else {
                HIT_YAW(racer) = yaw;
            }
        } else {
            HIT_YAW(racer) = yaw;
        }
    } else {
        step = 0;
    }
    obj->speedY = step;
}

/* Hit and spinning: hops over the ground twice */
static inline void plane_spin(struct Object *obj, struct Racer *racer)
{
    s32 step, pitch, next, vy;

    step = racer->stuntSpeed * 2 + racer->stuntAccel * 2;
    racer->stuntSpeed += racer->stuntAccel * 2;
    if (obj->y + step <= racer->minY) {
        vy = -racer->stuntSpeed;
        racer->stuntSpeed = 100;
        step = racer->minY - obj->y;
        plane_impact(obj, racer, racer->spinBounces ? 0xD8 : 0xD7, racer->spinBounces ? 64 : 127, vy);
        racer->spinPitchSpeed = racer->spinPitchSpeed > 0 ? 0xCCC : -0xCCC;
        racer->spinBounces++;
    }
    pitch = SPIN_PITCH(racer);
    next = pitch + racer->spinPitchSpeed * 2;
    if (racer->spinBounces == 2 && ((pitch <= 0 && next >= 0) || (pitch >= 0 && next <= 0))) {
        racer->spinBounces = 0;
        racer->hitState = 0;
        RACER_INFO(obj)->flags &= ~RACER_HIT_SPIN;
        next = 0;
        step = 0;
    }
    SPIN_PITCH(racer) = next;
    obj->speedY = step;
}

/* Speed. 0x10000 is the top speed of the character, 0x13333 with the invincibility, 0x8000 while it wobbles */
static inline void plane_forward(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 speed, accel, limit, friction, step, floor, slow, level, side, forward, sin, cos, next;

    if (info->flags & RACER_ON_ROUTE)
        speed = obj->unk50 * racer->speedScale >> 12;
    else
        speed = racer->speed;
    step = speed >> 11;

    if (info->flags & RACER_INVINCIBLE) {
        if (speed < 0) {
            limit = 0x13333;
            accel = 655;
        } else if (speed <= racer->cruiseSpeed) {
            if (pad->held & PAD_A) {
                limit = 0x13333;
                accel = 655;
            } else {
                limit = racer->cruiseSpeed;
                accel = 328;
            }
        } else {
            accel = speed > 0x13333 || !(pad->held & PAD_A) ? -655 : 655;
            limit = pad->held & PAD_A ? 0x13333 : racer->cruiseSpeed;
        }
    } else if (bit_get(info->flags, 13)) {
        if (speed < 0) {
            limit = 0x8000;
            accel = 655;
        } else if (speed <= racer->cruiseSpeed) {
            if (pad->held & PAD_A) {
                limit = 0x8000;
                accel = 655;
            } else {
                limit = racer->cruiseSpeed;
                accel = 328;
            }
        } else if (speed <= 0x8000) {
            if (pad->held & PAD_A) {
                limit = 0x8000;
                accel = throttleCurve(racer)[step];
            } else {
                limit = racer->cruiseSpeed;
                accel = brakeCurve(racer)[step];
            }
        } else {
            accel = speed <= 0x10000 ? brakeCurve(racer)[step] : brakeCurve(racer)[32];
            limit = pad->held & PAD_A ? 0x8000 : racer->cruiseSpeed;
        }
    } else {
        if (speed < 0) {
            limit = 0x10000;
            accel = 655;
        } else if (speed <= racer->cruiseSpeed) {
            if (pad->held & PAD_A) {
                limit = 0x10000;
                accel = 655;
            } else {
                limit = racer->cruiseSpeed;
                accel = 328;
            }
        } else if (speed <= 0x10000) {
            if (pad->held & PAD_A) {
                limit = 0x10000;
                accel = throttleCurve(racer)[step];
            } else {
                limit = racer->cruiseSpeed;
                accel = brakeCurve(racer)[step];
            }
        } else {
            accel = brakeCurve(racer)[32];
            limit = pad->held & PAD_A ? 0x10000 : racer->cruiseSpeed;
        }
    }

    /* no more than the top speed in a sharp turn */
    if ((pad->held & (PAD_R | PAD_A)) == (PAD_R | PAD_A) && pad->steer) {
        limit = 0x10000;
        if (speed > 0x10000)
            accel = brakeCurve(racer)[(speed - 0x10000) >> 11] * 2;
        else if (speed < 0x10000)
            accel = throttleCurve(racer)[step];
        else
            accel = 0;
    } else if (speed == limit) {
        accel = 0;
    }

    if (obj->unk48 > 0)
        friction = -5;
    else if (obj->unk48 < 0)
        friction = 5;
    else
        friction = 0;

    floor = hits_floor_type(obj, &racer->unk144[0]);
    if (floor && !(info->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE | RACER_WOBBLE)) && gGameSetup.phase > 6) {
        level = 7 - racer_item_level(obj);
        slow = floor * (level * 0x2492) >> 8;
        if (speed > 0x10000 - slow) {
            accel = gFloorSlowdownCurve[step] * slow >> 16;
            limit = 0x10000 - slow;
        } else if (pad->held & PAD_A) {
            limit = 0x10000 - slow;
        } else {
            limit = racer->cruiseSpeed;
        }
        racer->unk184 = (slow * speed >> 16) * 600 >> 16;
        if (level * 0x2492) {
            if (!(RACER_INFO(obj)->flags & 0x200))
                RACER_INFO(obj)->flags |= 0x200;
            if (racer->engineState == 2)
                racer->engineState = 10;
        } else if (racer->engineState == 11) {
            racer->engineState = 1;
        }
    } else if (RACER_INFO(obj)->flags & 0x200) {
        RACER_INFO(obj)->flags &= ~0x200;
        if (racer->engineState == 11)
            racer->engineState = 1;
    }

    side = obj->unk48 * 2 + friction * 2 + racer->slideSpeed * 2;
    forward = (((speed + racer->nose * 2) * 2 + accel * 2) * racer->topSpeed >> 16) + (racer->boostPower * 0x780 >> 16);
    if (racer->hitState == 2) {
        forward += forward * (s16)sin_fx((s16)(RACER_INFO(obj)->unk14 >> 1)) >> 13;
        forward = forward * (s16)cos_fx((s16)RACER_INFO(obj)->unk14) >> 12;
    }
    sin = (s16)sin_fx(RACER_INFO(obj)->heading);
    cos = (s16)cos_fx(RACER_INFO(obj)->heading);
    obj->speedX = (cos * side >> 12) + (sin * forward >> 12);
    obj->speedZ = (sin * -side >> 12) + (cos * forward >> 12);

    speed += accel * 2;
    if ((accel > 0 && speed > limit) || (accel < 0 && speed < limit))
        speed = limit;
    racer->speed = speed;
    obj->unk50 = forward >> 1;
    RACER_INFO(obj)->unk48 = racer->speedScale * (forward >> 1) >> 12;
    next = obj->unk48 + friction * 2;
    if ((friction > 0 && next > 0) || (friction <= 0 && next < 0))
        next = 0;
    obj->unk48 = next;
    RACER_INFO(obj)->unk38 = RACER_INFO(obj)->heading;
}

void planePlayer(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    switch (racer->hitState) {
    case 0:
    case 5:
        plane_vertical(obj, racer, pad);
        break;
    case 3:
        plane_tumble(obj, racer);
        break;
    case 2:
        plane_loop(obj, racer);
        break;
    case 4:
        plane_spin(obj, racer);
        break;
    default:                    /* in a barrel roll the height does not change */
        obj->speedY = 0;
        break;
    }
    plane_forward(obj, racer, pad);
}
