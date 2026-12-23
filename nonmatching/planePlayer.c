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
    racer->sideSpeed >>= 1;
    racer->speed = racer->cruiseSpeed;
    plane_sfx(obj, 0x8E, 70);
    if (racer->boostState)
        racer->boostState = 4;
    cos = (s16)cos_fx(RACER_INFO(obj)->heading);
    sin = (s16)sin_fx(RACER_INFO(obj)->heading);
    forward = racer->speed * racer->topSpeed >> 16;
    vx = (cos * racer->sideSpeed >> 12) + (sin * forward >> 12);
    vz = (sin * -racer->sideSpeed >> 12) + (cos * forward >> 12);
    for (i = -4; i < 4; i++) {
        part = particle_new_reserved();
        if (part) {
            cos = (s16)cos_fx((s16)(i << 13));
            sin = (s16)sin_fx((s16)(i << 13));
            dx = sin * 1000;
            dz = cos * 1000;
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
    s32 accel, topZone, bottomZone, top, bottom;
    s32 zone, target, diff, next, step;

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
        if (racer->atBottom > 1)
            target = 0;
        else
            target = -racer->diveSpeed;
        racer->atTop = 0;
    } else {
        target = 0;
    }
    diff = target - racer->verticalSpeed;

    if (racer->verticalSpeed < 0 && obj->y <= bottom) {
        if (racer->verticalSpeed <= -20) {
            target = 0;
            accel = 0;
            plane_belly_landing(obj, racer);
            zone = 2;
        } else {
            obj->y = bottom;
            racer->verticalSpeed = 0;
            accel = 0;
            target = 0;
            zone = 1;
        }
    } else if (racer->verticalSpeed < 0 && obj->y <= bottomZone) {
        if (racer->verticalSpeed < -racer->diveSpeed) {
            accel = 0;
            target = racer->verticalSpeed;
            zone = 3;
        } else if (racer->atBottom == 0) {
            accel = stop_distance(racer->verticalSpeed, bottom - obj->y);
            if (diff <= 0) {
                target = 0;
            } else {
                target = racer->climbSpeed;
                accel += racer->climbAccel;
            }
            zone = 4;
        }
    } else if (racer->verticalSpeed >= 0 && obj->y < bottomZone && diff <= 0) {
        accel = racer->riseAccel;
        target = racer->climbSpeed;
        if (racer->verticalSpeed > 0) {
            if (stop_distance(racer->verticalSpeed, -accel) > bottomZone - obj->y)
                accel = -accel;
        }
        zone = 5;
    } else if (racer->verticalSpeed > 0 && obj->y >= top) {
        racer->verticalSpeed = 0;
        accel = 0;
        obj->y = top;
        target = 0;
        zone = 6;
    } else if (racer->verticalSpeed > 0 && obj->y >= topZone) {
        accel = stop_distance(racer->verticalSpeed, top - obj->y);
        if (diff < 0) {
            target = -racer->diveSpeed;
            accel -= racer->diveAccel;
        } else {
            target = 0;
        }
        zone = 7;
    } else if (racer->verticalSpeed <= 0 && obj->y > topZone && diff >= 0) {
        accel = -racer->sinkAccel;
        target = -racer->diveSpeed;
        if (racer->verticalSpeed < 0) {
            if (stop_distance(racer->verticalSpeed, -accel) < topZone - obj->y)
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

    step = (accel << 1) + (racer->verticalSpeed << 1);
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
    s32 step, angle, next;

    step = (racer->stuntSpeed << 1) + (racer->stuntAccel << 1);
    racer->stuntSpeed += racer->stuntAccel << 1;
    angle = RACER_INFO(obj)->loopAngle;
    next = angle + step;
    if ((step > 0 && angle <= 0x10000 && next >= 0x10000) || (step < 0 && angle >= -0x10000 && next <= -0x10000)) {
        racer->stuntAccel = 0;
        racer->stuntSpeed = 0;
        racer->hitState = 0;
        next = 0;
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
    step = 0;
    if (racer->hitState == 2)
        step = racer->loopY + ((s16)sin_fx((s16)(next >> 1)) * -3000 >> 12) - obj->y;
    obj->speedY = step;
}

/* On the ground: a sound of the floor and a ring of particles */
static inline void plane_impact(struct Object *obj, struct Racer *racer, s32 sfx, u32 picture, s32 volume, s32 vx, s32 vy, s32 vz)
{
    struct Particle *part;
    s32 i, dx, dz, sin, cos, up;

    plane_sfx(obj, sfx, volume);
    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
        for (i = -8; i < 8; i++) {
            part = particle_new_reserved();
            if (part) {
                cos = (s16)cos_fx((s16)(i << 13));
                sin = (s16)sin_fx((s16)(i << 13));
                dz = cos * 500 >> 12;
                dx = sin * 500 >> 12;
                up = vy + (vy * (s32)(((rng_a_u16() & 0xFFFF) - 0x8000) >> 1) >> 16);
                part->x = obj->x + dx;
                part->y = 0;
                part->z = obj->z + dz;
                part->vx = vx + (dx >> 4);
                part->vy = up;
                part->vz = vz + (dz >> 4);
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
        part->vx = (s32)rng_a_u16() >> 9;
        part->vy = (s32)rng_a_u16() >> 9;
        part->vz = (s32)rng_a_u16() >> 9;
        part->life = 40;
        part->flags = 0x513;
    }
}

static inline s32 tumble_floor(struct Racer *racer, s32 yaw)
{
    s32 sin = (s16)sin_fx((s16)yaw >> 1);

    return racer->minY + ((sin * sin >> 12) * 2000 >> 12);
}

/* Shot down: falls to the ground, then rolls over twice */
static inline void plane_tumble(struct Object *obj, struct Racer *racer)
{
    s32 step = 0;
    s32 impact = 0;
    s32 floor, fall, yaw, wanted, volume, vx, vy, vz;
    s32 smokeX, smokeZ, smokeY, sfx;
    u32 picture;

    if (racer->hitStage == 0) {
        floor = tumble_floor(racer, (u16)racer->hitYaw);
        fall = (racer->stuntAccel << 1) + (racer->stuntSpeed << 1);
        racer->stuntSpeed += racer->stuntAccel << 1;
        step = fall;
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
            wanted = racer->stuntSpeed * -50;
            if (wanted > 0x4000)
                wanted = 0x4000;
            yaw = (u16)racer->hitYaw;
            yaw -= angle_diff_iwram(yaw, wanted) >> 3;
            yaw -= angle_diff_iwram(yaw, wanted) >> 3;
            racer->hitYaw = yaw;
            if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
                smokeX = obj->speedX >> 2;
                smokeY = obj->speedY >> 2;
                smokeZ = obj->speedZ >> 2;
                plane_smoke(obj, 0, 0, 0);
                plane_smoke(obj, smokeX, smokeY, smokeZ);
            }
        }
    } else if (racer->hitStage == 1) {
        yaw = racer->hitYaw + 0x1000;
        step = tumble_floor(racer, yaw) - obj->y;
        if (!(racer->hitYaw < 0 && yaw >= 0)) {
            racer->hitYaw = yaw;
        } else {
            racer->hitBounces++;
            if (racer->hitBounces == 1) {
                vy = 200;
                racer->hitYaw = yaw;
                vx = obj->speedX >> 1;
                vz = obj->speedZ >> 1;
                volume = 96;
                impact = 2;
            } else if (racer->hitBounces == 2) {
                step = 0;
                vx = obj->speedX >> 1;
                vz = obj->speedZ >> 1;
                racer->hitYaw = 0;
                racer->engineState = 1;
                racer->hitStage = 0;
                racer->atTop = 0;
                vy = 100;
                racer->hitBounces = 0;
                racer->hitState = 0;
                racer->atBottom = 2;
                RACER_INFO(obj)->flags &= ~RACER_HIT;
                volume = 64;
                impact = 3;
            } else {
                racer->hitYaw = yaw;
            }
        }
    }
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
        plane_impact(obj, racer, sfx, picture, volume, vx, vy, vz);
    }
    obj->speedY = step;
}

/* Hit and spinning: hops over the ground twice */
static inline void plane_spin(struct Object *obj, struct Racer *racer)
{
    s32 step, fall, pitch, next, vy, vx, vz, sfx, volume;
    u32 picture;

    fall = (racer->stuntSpeed << 1) + (racer->stuntAccel << 1);
    racer->stuntSpeed += racer->stuntAccel << 1;
    if (obj->y + fall <= racer->minY) {
        vy = -racer->stuntSpeed;
        step = racer->minY - obj->y;
        racer->stuntSpeed = 100;
        vx = obj->speedX >> 1;
        vz = obj->speedZ >> 1;
        volume = 127;
        if (racer->spinBounces)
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
        plane_impact(obj, racer, sfx, picture, volume, vx, vy, vz);
        racer->spinPitchSpeed = racer->spinPitchSpeed > 0 ? 0xCCC : -0xCCC;
        racer->spinBounces++;
    } else {
        step = fall;
    }
    pitch = racer->spinPitch;
    next = pitch + racer->spinPitchSpeed * 2;
    if (racer->spinBounces == 2 && ((pitch <= 0 && next >= 0) || (pitch >= 0 && next <= 0))) {
        next = 0;
        racer->spinBounces = 0;
        racer->hitState = 0;
        RACER_INFO(obj)->flags &= ~RACER_HIT_SPIN;
        step = 0;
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

        level = (7 - racer_item_level(obj)) * 0x2492;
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

    next = speed + racer->nose * 2;
    sin = (s16)sin_fx(RACER_INFO(obj)->heading);
    cos = (s16)cos_fx(RACER_INFO(obj)->heading);
    forward = (next << 1) + (accel << 1);
    forward = (forward * racer->topSpeed >> 16) + (racer->boostPower * 0x780 >> 16);
    next = (obj->sideSpeed << 1) + (friction << 1) + (racer->slideSpeed << 1);
    if (racer->hitState == 2) {
        forward += forward * (s16)sin_fx((s16)(RACER_INFO(obj)->loopAngle >> 1)) >> 13;
        forward = forward * (s16)cos_fx((s16)RACER_INFO(obj)->loopAngle) >> 12;
    }
    vx = (cos * next >> 12) + (sin * forward >> 12);
    vz = (-sin * next >> 12) + (cos * forward >> 12);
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
