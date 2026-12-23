/* Moves a player's plane: height, speed, the loop and both kinds of crash (draft, does not match) */
#include "plane.h"

/* only reads: the original compiler knew this from the same file */
s32 racer_item_level(struct Object *obj) __attribute__((pure));

/* rough ground: the prototype only slows the plane during the race, not after it */
#ifdef VERSION_PROTO
#define FLOOR_SLOWS gGameSetup.phase == 7
#else
#define FLOOR_SLOWS (u32)gGameSetup.phase > 6
#endif

#define PLANE_SFX(obj, sfx, volume)                                                                 \
    if (RACER_INFO(obj)->index == gLocalPlayerIndex && gGameSetup.phase == 7)                       \
        gamesfx_play(sfx, volume, 0x10000, 1, 10, 0);                                               \
    else                                                                                            \
        gamesfx_play_at(obj->x, obj->y, obj->z, sfx, volume, 0x10000, 2, 10, 0)

/* Height. The plane may fly between minY and maxY + 1000; within 500 of both ends it is slowed down so that
   it stops there, and without a key it drifts back out of these zones. */
static inline void plane_vertical(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 accel, topZone, bottomZone, top, bottom;
    s32 zone, target, diff, next, step, rest, stop;

    top = racer->maxY + 1000;
    topZone = racer->maxY + 500;
    bottom = racer->minY;
    bottomZone = racer->minY + 500;
    accel = 0;
    zone = 0;

    if ((RACER_INFO(obj)->flags & RACER_ON_ROUTE) && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN)))
        racer->verticalSpeed = obj->verticalSpeed;
    if (pad->pitch > 0) {
        if (racer->atTop == 0)
            target = racer->climbSpeed;
        else
            target = 0;
        racer->atBottom = 0;
    } else if (pad->pitch < 0) {
        if (racer->atBottom <= 1)
            target = -racer->diveSpeed;
        else
            target = 0;
        racer->atTop = 0;
    } else {
        target = 0;
    }
    diff = target - racer->verticalSpeed;

    if (racer->verticalSpeed < 0 && obj->y <= bottom) {
        if (racer->verticalSpeed > -20) {
            racer->verticalSpeed = 0;
            accel = 0;
            target = 0;
            obj->y = bottom;
            zone = 1;
        } else {
            struct Particle *part;
            s32 i, sin, cos, forward, vx, vz, dx, dz;

            /* the plane touches the ground with its belly: a ring of eight particles, cruising speed */
            racer->verticalSpeed = 0;
            accel = 0;
            target = 0;
            obj->y = bottom;
            racer->speed = racer->cruiseSpeed;
            racer->sideSpeed >>= 1;
            PLANE_SFX(obj, 0x8E, 70);
            if (racer->boostState)
                racer->boostState = 4;
            cos = (s16)cos_fx(RACER_INFO(obj)->heading);
            sin = (s16)sin_fx(RACER_INFO(obj)->heading);
            forward = racer->speed * racer->topSpeed >> 16;
            vx = (cos * racer->sideSpeed >> 12) + (forward * sin >> 12);
            vz = (sin * -racer->sideSpeed >> 12) + (cos * forward >> 12);
            for (i = -4; i < 4; i++) {
                part = particle_new_reserved();
                if (part) {
                    cos = (s16)cos_fx((s16)(i << 13));
                    sin = (s16)sin_fx((s16)(i << 13));
                    dx = sin * 1000 >> 12;
                    dz = cos * 1000 >> 12;
                    part->x = obj->x + dx;
                    part->y = obj->y;
                    part->z = obj->z + dz;
                    part->vx = vx + (dx >> 4);
                    part->vy = 100;
                    part->vz = vz + (dz >> 4);
                    part->life = 30;
                    part->flags = 0x529;
                }
            }
            zone = 2;
        }
    } else if (racer->verticalSpeed < 0 && obj->y <= bottomZone) {
        if (racer->verticalSpeed < -racer->diveSpeed) {
            accel = 0;
            target = racer->verticalSpeed;
            zone = 3;
        } else if (racer->atBottom == 0) {
            rest = bottom - obj->y;
            stop = stop_distance(racer->verticalSpeed, rest);
            accel = stop;
            if (diff <= 0) {
                target = 0;
            } else {
                target = racer->climbSpeed;
                accel = stop + racer->climbAccel;
            }
            zone = 4;
        }
    } else if (racer->verticalSpeed >= 0 && obj->y < bottomZone && diff <= 0) {
        accel = racer->riseAccel;
        target = racer->climbSpeed;
        if (racer->verticalSpeed > 0) {
            rest = bottomZone - obj->y;
            if (stop_distance(racer->verticalSpeed, -accel) > rest)
                accel = -accel;
        }
        zone = 5;
    } else if (racer->verticalSpeed > 0 && obj->y >= top) {
        racer->verticalSpeed = 0;
        accel = 0;
        target = 0;
        obj->y = top;
        zone = 6;
    } else if (racer->verticalSpeed > 0 && obj->y >= topZone) {
        rest = top - obj->y;
        stop = stop_distance(racer->verticalSpeed, rest);
        accel = stop;
        if (diff >= 0) {
            target = 0;
        } else {
            target = -racer->diveSpeed;
            accel = stop - racer->diveAccel;
        }
        zone = 7;
    } else if (racer->verticalSpeed <= 0 && obj->y > topZone && diff >= 0) {
        accel = -racer->sinkAccel;
        target = -racer->diveSpeed;
        if (racer->verticalSpeed < 0) {
            rest = topZone - obj->y;
            if (stop_distance(racer->verticalSpeed, -accel) < rest)
                accel = -accel;
        }
        zone = 8;
    }
    if (zone == 0) {
        if (diff > 0) {
            if (pad->pitch)
                accel = racer->climbAccel;
            else
                accel = racer->riseAccel;
        } else if (diff < 0) {
            if (pad->pitch)
                accel = -racer->diveAccel;
            else
                accel = -racer->sinkAccel;
        }
    }

    step = (racer->verticalSpeed << 1) + (accel << 1);
    if (zone == 5) {
        if (obj->y + step > bottomZone)
            racer->atBottom++;
    } else if (zone == 8) {
        if (obj->y + step > topZone)
            racer->atTop = 1;
    }
    next = racer->verticalSpeed + (accel << 1);
    if ((racer->verticalSpeed <= target && target <= next) || (racer->verticalSpeed >= target && target >= next))
        racer->verticalSpeed = target;
    else
        racer->verticalSpeed = next;
    obj->verticalSpeed = racer->verticalSpeed;
    obj->speedY = step;
}

/* L and down: a circle; after three quarters it gives a boost if it shook off a zinger at the last moment (RACER_LOOP_REWARD) */
static inline void plane_loop(struct Object *obj, struct Racer *racer)
{
    s32 rise = 0;
    s32 step, angle, next;

    step = (racer->stuntSpeed << 1) + (racer->stuntAccel << 1);
    racer->stuntSpeed += racer->stuntAccel << 1;
    angle = RACER_INFO(obj)->loopAngle;
    next = angle + step;
    if ((step > 0 && angle <= 0x10000 && next >= 0x10000) || (step < 0 && angle >= -0x10000 && next <= -0x10000)) {
        next = 0;
        racer->stuntAccel = 0;
        racer->stuntSpeed = 0;
        racer->hitState = 0;
        RACER_INFO(obj)->flags &= ~(RACER_LOOP | RACER_LOOP_ESCAPE);
        racer->engineState = 1;
    } else if (step < 0 && angle >= -0xC000 && next <= -0xC000) {
        if (RACER_INFO(obj)->flags & RACER_LOOP_REWARD) {
            RACER_INFO(obj)->flags &= ~RACER_LOOP_REWARD;
            if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                gamesfx_play(0x8C, 0x7F, 0x10000, 1, 10, 0);
            racer->boostStunt = 2;
            racer->boostState = 1;
            racer->boostTime = 20;
            racer->boostHeading = 0;
            racer->boostBase = 20;
            racer->boostSteers = 0;
            racer->trailKind = 1;
            racer->boostKind = 0;
            racer->repressStage = 0;
            RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~RACER_CAUGHT) | (RACER_BOOST | RACER_BOOST_HOLDS);
            RACER_INFO(obj)->keyTime = 0;
        }
    } else {
        stunt_slow_down(racer, angle, next);
    }
    RACER_INFO(obj)->loopAngle = next;
    if (racer->hitState == 2) {
        s32 sin, drop;

        sin = (s16)sin_fx((s16)(next >> 1));
        drop = sin * -3000;
        rise = racer->loopY + (drop >> 12) - obj->y;
    }
    obj->speedY = rise;
}

/* On the ground: a sound of the floor and a ring of particles */
#define PLANE_IMPACT()                                                                              \
    PLANE_SFX(obj, sfx, volume);                                                                    \
    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {                                              \
        for (i = -8; i < 8; i++) {                                                                  \
            part = particle_new_reserved();                                                         \
            if (part) {                                                                             \
                cos = (s16)cos_fx((s16)(i << 13));                                                  \
                sin = (s16)sin_fx((s16)(i << 13));                                                  \
                dx = sin * 500 >> 12;                                                               \
                dz = cos * 500 >> 12;                                                               \
                up = vy + (vy * (s32)(((rng_a_u16() & 0xFFFF) - 0x8000) >> 1) >> 16);               \
                part->x = obj->x + dx;                                                              \
                part->y = 0;                                                                        \
                part->z = obj->z + dz;                                                              \
                part->vx = vx + (dx >> 4);                                                          \
                part->vy = up;                                                                      \
                part->vz = vz + (dz >> 4);                                                          \
                part->life = 40;                                                                    \
                part->flags = picture | 0x510;                                                      \
            }                                                                                       \
        }                                                                                           \
    }

/* A particle of smoke at a point next to the plane */
#define PLANE_SMOKE(dx, dy, dz)                 \
    part = particle_new_reserved();             \
    if (part) {                                 \
        part->x = obj->x + dx;                  \
        part->y = obj->y + dy;                  \
        part->z = obj->z + dz;                  \
        part->vx = (s32)rng_a_u16() >> 9;       \
        part->vy = (s32)rng_a_u16() >> 9;       \
        part->vz = (s32)rng_a_u16() >> 9;       \
        part->life = 40;                        \
        part->flags = 0x513;                    \
    }

/* Shot down: falls to the ground, then rolls over twice */
/* The two gotos and the arms that do the same twice give the order of blocks of the ROM; that the source had them is a guess */
static inline void plane_tumble(struct Object *obj, struct Racer *racer)
{
    s32 i;
    s32 impact = 0;
    s32 step = 0;
    s32 vy, vx, vz;
    s32 floor, fall, wanted, volume;
    s32 smokeX, smokeY, smokeZ, sfx;
    s32 dx, dz, sin, cos, up;
    struct Particle *part;
    u32 picture;

    if (racer->hitStage == 0) {
        sin = (s16)sin_fx((s16)(u16)racer->hitYaw >> 1);
        sin = sin * sin >> 12;
        floor = racer->minY + (sin * 2000 >> 12);
        fall = (racer->stuntSpeed << 1) + (racer->stuntAccel << 1);
        racer->stuntSpeed += racer->stuntAccel << 1;
        if (floor >= obj->y + fall) {
            step = floor - obj->y;
            vy = -racer->stuntSpeed;
            racer->stuntSpeed = 0;
            racer->hitStage = 1;
            vx = obj->speedX >> 1;
            vz = obj->speedZ >> 1;
            volume = 127;
            impact = 1;
        } else {
            step = fall;
            wanted = racer->stuntSpeed * -50;
            if (wanted > 0x4000)
                wanted = 0x4000;
            racer->hitYaw -= angle_diff_iwram(racer->hitYaw, wanted) >> 3;
            racer->hitYaw -= angle_diff_iwram(racer->hitYaw, wanted) >> 3;
            if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
                smokeX = obj->speedX >> 2;
                smokeY = obj->speedY >> 2;
                smokeZ = obj->speedZ >> 2;
                PLANE_SMOKE(0, 0, 0)
                PLANE_SMOKE(smokeX, smokeY, smokeZ)
            }
        }
    } else if (racer->hitStage == 1) {
        s32 angle = racer->hitYaw;
        s32 yaw = angle + 0x1000;

        sin = (s16)sin_fx((s16)yaw >> 1);
        sin = sin * sin >> 12;
        step = racer->minY + (sin * 2000 >> 12) - obj->y;
        if (angle < 0 && yaw >= 0) {
            racer->hitBounces++;
            if (racer->hitBounces == 1) {
                racer->hitYaw = yaw;
                vy = 200;
                vx = obj->speedX >> 1;
                vz = obj->speedZ >> 1;
                volume = 96;
                impact = 2;
            } else if (racer->hitBounces == 2) {
                vy = 100;
                vx = obj->speedX >> 1;
                impact = 3;
                vz = obj->speedZ >> 1;
                volume = 64;
                step = 0;
                racer->hitStage = 0;
                racer->hitYaw = 0;
                racer->hitBounces = 0;
                racer->hitState = 0;
                racer->engineState = 1;
                racer->atTop = 0;
                racer->atBottom = 2;
                RACER_INFO(obj)->flags &= ~RACER_HIT;
            } else {
                racer->hitYaw = yaw;
            }
        } else if (angle >= 0) {
            racer->hitYaw = yaw;
        } else {
            racer->hitYaw = yaw;
        }
        goto hit;
    } else {
        impact = 0;
        goto end;
    }
hit:
    if (impact) {
        if (racer->floorType == 2) {
            if (impact == 1) {
                picture = gFloorParticlePictures[3];
                sfx = 0xD7;
            } else {
                picture = gFloorParticlePictures[3];
                sfx = 0xD8;
            }
        } else {
            picture = gFloorParticlePictures[racer->floorType];
            sfx = 0x8E;
        }
        PLANE_IMPACT()
    }
end:
    obj->speedY = step;
}

/* Hit and spinning: hops over the ground twice */
static inline void plane_spin(struct Object *obj, struct Racer *racer)
{
    s32 vy, i, vx, vz, step, y;
    s32 fall, pitch, next, volume, sfx;
    s32 dx, dz, sin, cos, up;
    struct Particle *part;
    u32 picture;

    fall = (racer->stuntSpeed << 1) + (racer->stuntAccel << 1);
    racer->stuntSpeed += racer->stuntAccel << 1;
    y = obj->y + fall;
    if (racer->minY >= y) {
        vy = -racer->stuntSpeed;
        step = racer->minY - obj->y;
        racer->stuntSpeed = 100;
        vx = obj->speedX >> 1;
        vz = obj->speedZ >> 1;
        if (racer->spinBounces == 0)
            volume = 127;
        else
            volume = 64;
        if (racer->floorType == 2) {
            if (racer->spinBounces == 0) {
                picture = gFloorParticlePictures[3];
                sfx = 0xD7;
            } else {
                picture = gFloorParticlePictures[3];
                sfx = 0xD8;
            }
        } else {
            picture = gFloorParticlePictures[racer->floorType];
            sfx = 0x8E;
        }
        PLANE_IMPACT()
        racer->spinPitchSpeed = racer->spinPitchSpeed > 0 ? 0xCCC : -0xCCC;
        racer->spinBounces++;
    } else {
        step = fall;
    }
    pitch = racer->spinPitch;
    next = pitch + racer->spinPitchSpeed * 2;
    if (racer->spinBounces == 2 && ((pitch <= 0 && next >= 0) || (pitch >= 0 && next <= 0))) {
        next = 0;
        step = 0;
        racer->spinBounces = 0;
        racer->hitState = 0;
        RACER_INFO(obj)->flags &= ~RACER_HIT_SPIN;
    }
    racer->spinPitch = next;
    obj->speedY = step;
}

void planePlayer(struct Object *obj, struct Racer *racer, struct Pad *pad)
{
    s32 accel, speed, limit, friction;
    s32 step, floor, level, forward, sin, cos, vx, vz;
    s32 next;                   /* one variable for the speed, the sideways speed and their new values */

    if (racer->hitState == 0 || racer->hitState == 5)
        plane_vertical(obj, racer, pad);
    else if (racer->hitState == 3)
        plane_tumble(obj, racer);
    else if (racer->hitState == 2)
        plane_loop(obj, racer);
    else if (racer->hitState == 4)
        plane_spin(obj, racer);
    else                        /* in a barrel roll the height does not change */
        obj->speedY = 0;

    /* Speed. 0x10000 is the top speed of the character, 0x13333 with the invincibility, 0x8000 while it wobbles */
    if (RACER_INFO(obj)->flags & RACER_ON_ROUTE)
        speed = obj->forwardSpeed * racer->speedScale >> 12;
    else
        speed = racer->speed;
    next = speed;
    step = next >> 11;
    if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_INVINCIBLE))) {
        if (next < 0) {
            accel = 655;
            limit = 0x13333;
        } else if (next <= racer->cruiseSpeed) {
            if (pad->held & PAD_A) {
                accel = 655;
                limit = 0x13333;
            } else {
                accel = 328;
                limit = racer->cruiseSpeed;
            }
        } else if (next <= 0x13333) {
            if (pad->held & PAD_A) {
                accel = 655;
                limit = 0x13333;
            } else {
                accel = -655;
                limit = racer->cruiseSpeed;
            }
        } else {
            accel = -655;
            if (pad->held & PAD_A)
                limit = 0x13333;
            else
                limit = racer->cruiseSpeed;
        }
    } else if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_WOBBLE))) {
        if (next < 0) {
            accel = 655;
            limit = 0x8000;
        } else if (next <= racer->cruiseSpeed) {
            if (pad->held & PAD_A) {
                accel = 655;
                limit = 0x8000;
            } else {
                accel = 328;
                limit = racer->cruiseSpeed;
            }
        } else if (next <= 0x8000) {
            if (pad->held & PAD_A) {
                accel = racer->throttleCurve[step];
                limit = 0x8000;
            } else {
                accel = racer->brakeCurve[step];
                limit = racer->cruiseSpeed;
            }
        } else if (next >= 0x8000 && next <= 0x10000) {
            accel = racer->brakeCurve[step];
            if (pad->held & PAD_A)
                limit = 0x8000;
            else
                limit = racer->cruiseSpeed;
        } else if (next > 0x10000) {
            accel = racer->brakeCurve[32];
            if (pad->held & PAD_A)
                limit = 0x8000;
            else
                limit = racer->cruiseSpeed;
        } else {
            accel = 0;
            limit = 0;
        }
    } else {
        if (next < 0) {
            accel = 655;
            limit = 0x10000;
        } else if (next <= racer->cruiseSpeed) {
            if (pad->held & PAD_A) {
                accel = 655;
                limit = 0x10000;
            } else {
                accel = 328;
                limit = racer->cruiseSpeed;
            }
        } else if (next <= 0x10000) {
            if (pad->held & PAD_A) {
                accel = racer->throttleCurve[step];
                limit = 0x10000;
            } else {
                accel = racer->brakeCurve[step];
                limit = racer->cruiseSpeed;
            }
        } else {
            accel = racer->brakeCurve[32];
            if (pad->held & PAD_A)
                limit = 0x10000;
            else
                limit = racer->cruiseSpeed;
        }
    }

    /* no more than the top speed in a sharp turn */
    if ((pad->held & (PAD_R | PAD_A)) == (PAD_R | PAD_A) && pad->steer) {
        limit = 0x10000;
        if (speed > limit)
            accel = racer->brakeCurve[(speed - limit) >> 11] * 2;
        else if (speed < limit)
            accel = racer->throttleCurve[step];
        else
            accel = 0;
    } else if (speed == limit) {
        accel = 0;
    }

    if (obj->sideSpeed > 0)
        friction = -5;
    else if (obj->sideSpeed < 0)
        friction = 5;
    else
        friction = 0;

    floor = hits_floor_type(obj, &racer->floorType);
    if (floor && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE | RACER_WOBBLE)) && FLOOR_SLOWS) {
        s32 max, drag;

        level = 0x2492;
        level *= 7 - racer_item_level(obj);
        floor = floor * level >> 8;
        max = 0x10000 - floor;
        if (speed > max) {
            accel = gFloorSlowdownCurve[step] * floor >> 16;
            limit = max;
        } else if (pad->held & PAD_A) {
            limit = max;
        } else {
            limit = racer->cruiseSpeed;
        }
        drag = speed * floor >> 16;
        drag = drag * 600 >> 16;
        racer->floorShake = drag;
        if (level) {
            if (!(RACER_INFO(obj)->flags & RACER_SLOW_FLOOR))
                RACER_INFO(obj)->flags |= RACER_SLOW_FLOOR;
            if (racer->engineState == 2)
                racer->engineState = 10;
        } else if (racer->engineState == 11) {
            racer->engineState = 1;
        }
    } else if (RACER_INFO(obj)->flags & RACER_SLOW_FLOOR) {
        RACER_INFO(obj)->flags &= ~RACER_SLOW_FLOOR;
        if (racer->engineState == 11)
            racer->engineState = 1;
    }

    next = speed;
    next += racer->nose << 1;
    sin = (s16)sin_fx(RACER_INFO(obj)->heading);
    cos = (s16)cos_fx(RACER_INFO(obj)->heading);
    forward = (next << 1) + (accel << 1);
    forward = (forward * racer->topSpeed >> 16) + (racer->boostPower * 0x780 >> 16);
    next = (obj->sideSpeed << 1) + (friction << 1) + (racer->slideSpeed << 1);
    if (racer->hitState == 2) {
        forward += forward * (s16)sin_fx((s16)(RACER_INFO(obj)->loopAngle >> 1)) >> 13;
        forward = forward * (s16)cos_fx((s16)RACER_INFO(obj)->loopAngle) >> 12;
    }
    vx = (cos * next >> 12) + (forward * sin >> 12);
    vz = (sin * -next >> 12) + (cos * forward >> 12);
    obj->speedX = vx;
    obj->speedZ = vz;

    next = speed + (accel << 1);
    if (accel > 0) {
        if (next > limit)
            next = limit;
    } else if (accel < 0) {
        if (next < limit)
            next = limit;
    }
    racer->speed = next;
    obj->forwardSpeed = forward >> 1;
    RACER_INFO(obj)->relativeSpeed = racer->speedScale * obj->forwardSpeed >> 12;
    next = obj->sideSpeed + (friction << 1);
    if ((friction > 0 && next > 0) || (friction <= 0 && next < 0))
        next = 0;
    obj->sideSpeed = next;
    RACER_INFO(obj)->cameraHeading = RACER_INFO(obj)->heading;
}
