/* The planes flown by the players */
#include "racer.h"
#include "gba.h"
#include "plane.h"

#ifdef VERSION_PROTO
#define BLUE_VOLUME 0x7F
#define BUMP_SFX 0x8D
#else
#define BLUE_VOLUME 0xC8
#define BUMP_SFX 0x11A
#endif

s32 racer_item_level(struct Object *obj)
{
    s32 level;

    if (gGameSetup.mode == 5) {
        level = gGameSetup.currentPlace[RACER_INFO(obj)->index];
        if (level) {
            level += (RACER_INFO(gRacerObjects[gGameSetup.ranking.order[0]])->progress - RACER_INFO(obj)->progress) >> 1;
            if (level > 7)
                level = 7;
        }
        return level;
    }
    if (gGameSetup.mode == 1)
        return 0;
    return gGameSetup.currentPlace[RACER_INFO(obj)->index];
}

void player_start_boost(struct Object *obj, s32 a, s32 b, s32 c, s32 d, s32 e)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct Racer *racer = &gRacerData[info->index];
    struct Pad *pad;

    if (racer->hitState == 2 || racer->hitState == 3 || racer->boostState == 1)
        return;
    if (info->index == gLocalPlayerIndex)
        gamesfx_play(0x8C, 0xB4, 0x10000, 1, 10, 0);
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        gamesfx_play_voice(obj, 11, 1);
    racer->boostState = 1;
    racer->boostTime = 20;
    racer->boostHeading = b;
    racer->boostSteers = a;
    racer->trailKind = 0;
    racer->boostBase = c;
    racer->boostExtra = d;
    racer->repressStage = 0;
#ifndef VERSION_PROTO
    racer->engineState = 1;
#endif
    info = RACER_INFO(obj);
    info->flags = (info->flags & ~RACER_CAUGHT) | (RACER_BOOST | RACER_BOOST_HOLDS);
    info->keyTime = 0;
    pad = &gPlayerPads[info->index];
    if (e) {
        if (pad->held & 1)
            racer->boostKind = 2;
        else
            racer->boostKind = 1;
    } else {
        racer->boostKind = 0;
    }
}

void music_volume_set_70(void)
{
    sound_set_music_volume(70);
}

void ghost_booster_blue(struct Object *obj, s32 next, s32 stunt, s32 heading, s32 time)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];

    if (racer->hitState == 2 || racer->hitState == 3)
        return;
    if (next == -1)
        racer->boostStunt = stunt;
    racer->boostState = 1;
    racer->boostTime = 20;
    racer->boostHeading = heading;
    racer->boostBase = time;
    racer->boostSteers = 1;
    racer->trailKind = 1;
    racer->boostKind = 0;
    racer->repressStage = 0;
    RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~RACER_CAUGHT) | (RACER_BOOST | RACER_BOOST_HOLDS);
    RACER_INFO(obj)->keyTime = 0;
}

s32 point_line_distance(s32 x, s32 z, s32 lineX, s32 lineZ, s32 dirX, s32 dirZ)
{
    s32 square, scale, nx, nz;

    square = dirX * dirX + dirZ * dirZ; square <<= 8;
    if (square < 0)
        square = -square;
    scale = div(isqrt(square), 0x1000000);
nx = dirX * scale >> 8; nz = dirZ * scale >> 8;
    return (nx * z - nz * x + lineX * nz - lineZ * nx) >> 12;
}

void player_resolve_edges(struct Object *obj, struct Racer *racer)
{
    racer->edgeTurn = 0;
    while (player_track_edges(obj, racer))
        ;
}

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
    s32 zone, target, diff, next, step, rest;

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
            accel = stop_distance(racer->verticalSpeed, rest);
            if (diff > 0) {
                target = racer->climbSpeed;
                accel += racer->climbAccel;
            } else {
                target = 0;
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
        accel = stop_distance(racer->verticalSpeed, rest);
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
            if (racer->spinBounces == 0)
                sfx = 0xD7;
            else
                sfx = 0xD8;
            picture = gFloorParticlePictures[3];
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

#define EDGE_LIST(n) ((const struct EdgeList *)gLevelHeaders[gGameSetup.level].edgeLists[n])

void playerInit(void)
{
    const struct Edge *edge1, *edge2;
    s32 count1, count2, i;
    u16 zero;

    zero = 0;
    CpuSet(&zero, gRacerData, CPU_FILL | sizeof(gRacerData) / 2);
    if (gGameSetup.variant != 1) {
        count1 = EDGE_LIST(0)->count;
        edge1 = EDGE_LIST(0)->edges;
        count2 = EDGE_LIST(1)->count;
        edge2 = EDGE_LIST(1)->edges;
    } else {
        count1 = EDGE_LIST(2)->count;
        edge1 = EDGE_LIST(2)->edges;
        count2 = EDGE_LIST(3)->count;
        edge2 = EDGE_LIST(3)->edges;
    }
    for (i = 0; i < count1; i++) {
        gTrackEdgeCells[i].x = grid_span_mask_sorted(edge1[i].x1, edge1[i].x2, gAreaMinX, gAreaSizeX);
        gTrackEdgeCells[i].z = grid_span_mask_sorted(edge1[i].z1, edge1[i].z2, gAreaMinZ, gAreaSizeZ);
    }
    for (i = 0; i < count2; i++) {
        gTrackEdgeCells2[i].x = grid_span_mask_sorted(edge2[i].x1, edge2[i].x2, gAreaMinX, gAreaSizeX);
        gTrackEdgeCells2[i].z = grid_span_mask_sorted(edge2[i].z1, edge2[i].z2, gAreaMinZ, gAreaSizeZ);
    }
}

void player_hit(struct Object *obj, struct Racer *racer, s32 pieces)
{
    struct Particle *part;
    s32 sin, cos, x, z, dx, dz, i, angle, heading, c, s;

    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
        if (rng_a_u16() & 1)
            gamesfx_play_voice(obj, 8, 1);
        else
            gamesfx_play_voice(obj, 7, 1);
    }
    if (racer->boostState) {
        racer->boostStunt = 0;
        racer->boostState = 4;
    }
    racer->stuntSpeed = racer->verticalSpeed;
    racer->hitState = 3;
    racer->verticalSpeed = 0;
    racer->engineState = 7;
    racer->stuntAccel = -5;
    racer->hitBounces = 0;
    racer->hitStage = 0;
    RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags | RACER_HIT) & ~(RACER_LOOP | RACER_ROLL | RACER_CAUGHT | RACER_LOOP_ESCAPE | RACER_LOOP_REWARD);
    if (!pieces) return; {
        heading = RACER_INFO(obj)->heading;
        cos = (s16)cos_fx(heading);
        sin = (s16)sin_fx(heading);
        x = obj->speedX >> 1;
        z = obj->speedZ >> 1;
        for (i = -4; i < 4; i++) {
            part = particle_new_reserved();
            if (part) {
                angle = (s16)(i << 13);
                c = (s16)cos_fx((s16)angle);
                s = (s16)sin_fx((s16)angle);
                dx = (c * 100) >> 12;
                dz = (s * 100) >> 12;
                part->x = obj->x;
                part->y = obj->y;
                part->z = obj->z;
                part->vx = x + ((cos * dx) >> 12);
                part->vy = dz;
                part->vz = z + ((-sin * dx) >> 12);
                part->life = 40;
                part->flags = 0x529;
            }
        }
    }
}

s32 player_hit_spin(struct Object *obj, s32 attacker, s32 shake, s32 spin)
{
    struct Racer *racer;
    s32 gravity, time, hit;

    hit = 0;
    if (!(RACER_INFO(obj)->flags & (RACER_AUTOPILOT | RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE))) {
        racer = &gRacerData[RACER_INFO(obj)->index];
        if (spin) {
            if (racer->boostState) {
                racer->boostStunt = 0;
                racer->boostState = 4;
            }
            racer->stuntSpeed = 0;
            racer->verticalSpeed = 0;
            racer->hitBounces = 0;
            racer->hitState = 4;
            racer->stuntAccel = -10;
            racer->spinBounces = 0;
            time = sdiv(isqrt((racer->minY - obj->y) * racer->stuntAccel * 2) << 8, 10);
            racer->spinPitchSpeed = sdiv(0x1800000, time);
            if (rng_b_u16() & 1)
                racer->spinPitchSpeed = -racer->spinPitchSpeed;
            racer->engineState = 7;
            RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags | RACER_HIT_SPIN) & ~(RACER_LOOP | RACER_ROLL | RACER_CAUGHT | RACER_LOOP_ESCAPE | RACER_LOOP_REWARD);
#ifndef VERSION_PROTO
            racer->atTop = 0;
#endif
        } else {
            player_hit(obj, racer, 0);
        }
        if (shake)
            racer->hitShake = shake;
        hit = 1;
    }
    return hit;
}

void player_touch_booster_autopilot(struct Object *obj)
{
    struct Racer *racer;
    const struct AutopilotPath *path;
    const struct Checkpoint *p0, *p1, *p2, *p3;
    s32 level, speed;

    if (gGameSetup.mode == 1 && !RACER_INFO(obj)->isGhost)
        ghost_event_add_autopilot();
    racer = &gRacerData[RACER_INFO(obj)->index];
    if (gGameSetup.variant == 1)
        path = (const struct AutopilotPath *)gLevelHeaders[gGameSetup.level].autopilotPaths[1];
    else
        path = (const struct AutopilotPath *)gLevelHeaders[gGameSetup.level].autopilotPaths[0];
    gAutopilotPointCount = path->count;
    gAutopilotPoints = path->points;
    p0 = &path->points[0];
    p1 = &path->points[1];
    p2 = &path->points[2];
    p3 = &path->points[3];
    racer->curveX[0] = p0->x << 8;
    racer->curveX[1] = p1->x << 8;
    racer->curveX[2] = p2->x << 8;
    racer->curveX[3] = p3->x << 8;
    racer->curveY[0] = p0->y << 8;
    racer->curveY[1] = p1->y << 8;
    racer->curveY[2] = p2->y << 8;
    racer->curveY[3] = p3->y << 8;
    racer->curveZ[0] = p0->z << 8;
    racer->curveZ[1] = p1->z << 8;
    racer->curveZ[2] = p2->z << 8;
    racer->curveZ[3] = p3->z << 8;
    racer->firstPoint = 0;
    racer->curvePoint = 3;
    RACER_INFO(obj)->flags |= RACER_AUTOPILOT;
    racer->autopilotStage = 0;
    racer->autopilotHeading = obj->pitch;
    racer->unk158 = 0;
    racer->autopilotBank = 0;
    racer->autopilotNose = 0;
    racer->autopilotShownHeading = obj->pitch;
    RACER_INFO(obj)->invincibleTimer = 122;
    RACER_INFO(obj)->flags |= RACER_INVINCIBLE;
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        music_play_jingle(27, 122);
    else
        racer->engineState = 12;
    racer_pal_pulse_reset(obj);
    level = racer_item_level(obj);
    speed = 0x8000 / 7;
    speed *= level;
    racer->autopilotSpeed = ((speed * 0xE000) >> 15) + 0x16000;
}

void player_touch_booster_blue(struct Object *obj, struct Object *booster)
{
    struct Racer *racer;

    if (gGameSetup.mode == 1 && !RACER_INFO(obj)->isGhost)
        ghost_event_add_blue(((struct BoosterInfo *)booster->data)->next, ((struct BoosterInfo *)booster->data)->stunt,
                             booster->pitch, ((struct BoosterInfo *)booster->data)->boostTime);
    racer = &gRacerData[RACER_INFO(obj)->index];
    if (racer->hitState == 2 || racer->hitState == 3)
        return;
    if (((struct BoosterInfo *)booster->data)->next == -1)
        racer->boostStunt = ((struct BoosterInfo *)booster->data)->stunt;
    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
        if (((struct BoosterInfo *)booster->data)->next == -1) {
#ifdef VERSION_PROTO
            sound_set_music_volume(35);
            gamesfx_play_endcb(music_volume_set_70, 0, 0xE5, 0x7F, 0x10000, 1, -1, 0);
#else
            gamesfx_play(0xE5, 0xAA, 0x10000, 1, -1, 0);
#endif
        }
        else
            gamesfx_play(0xE2, BLUE_VOLUME, 0x12000 + (RACER_INFO(obj)->boostCount << 12), 1, -1, 0);
        gamesfx_play(0x8C, 0x7F, 0x10000, 1, 10, 0);
    }
    racer->boostState = 1;
    racer->boostTime = 20;
    racer->boostHeading = booster->pitch;
    racer->boostBase = ((struct BoosterInfo *)booster->data)->boostTime;
    racer->boostSteers = 1;
    racer->trailKind = 1;
    racer->boostKind = 0;
    racer->repressStage = 0;
    RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~RACER_CAUGHT) | (RACER_BOOST | RACER_BOOST_HOLDS);
    RACER_INFO(obj)->keyTime = 0;
}

void init_player(struct Object *obj)
{
    struct Racer *racer;
    const struct CharInfo *character;
    s32 index;
    u16 zero;
    u32 sprite;

    obj->flags = 1;
    obj->class = CLASS_PLAYER;
    index = RACER_INFO(obj)->index;
    racer = &gRacerData[index];
    character = racer_init_character(obj);
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->speedX = 0;
    obj->speedY = 0;
    obj->speedZ = 0;
    RACER_INFO(obj)->flags = 0;
    obj->forwardSpeed = 0;
    obj->sideSpeed = 0;
    RACER_INFO(obj)->engineSfx = -1;
    RACER_INFO(obj)->cameraShakeY = 0;
    RACER_INFO(obj)->cameraYaw = 0;
    racer->engineSample = character->engineSample;
    racer->rollSample = character->rollSample;
    racer->engineState = 0;
    racer->maxVolume = character->maxVolume;
    racer->maxVolume2 = character->maxVolume2;
    obj->pitch = RACER_INFO(obj)->heading;
    RACER_INFO(obj)->bobPhase = 0;
    RACER_INFO(obj)->bobPhaseY = 0;
    RACER_INFO(obj)->loopAngle = 0;
    RACER_INFO(obj)->leanHeading = 0;
    RACER_INFO(obj)->letters = 0;
    RACER_INFO(obj)->pellets = 6;
    RACER_INFO(obj)->cameraHeading = RACER_INFO(obj)->heading;
    RACER_INFO(obj)->extraRoll = 0;
    RACER_INFO(obj)->state = -1;
    RACER_INFO(obj)->energy = 0x10000;
    racer->unk4[0] = 0xEFFFFFFF;
    racer->unk4[1] = 0xEFFFFFFF;
    racer->throttleCurve = character->throttleCurve;
    racer->brakeCurve = character->brakeCurve;
    zero = 0;
    CpuSet(&zero, &gPlayerPads[index], CPU_FILL | sizeof(struct Pad) / 2);
    for (sprite = obj->sprite; sprite != NO_SPRITE; sprite = gSpriteNext[sprite]) {
        if (bit_get(gSprites[sprite].flags, SPRITE_SHADOW))
            gSprites[sprite].flags |= 0x400;
    }
    racer->hitSpeed = character->hitSpeed;
    racer->topSpeed = character->topSpeed;
    racer->speedScale = sdiv(0x10000000, character->topSpeed);
    racer->cruiseSpeed = character->cruiseSpeed;
    racer->turnFactor = character->turnFactor;
    racer->turnAccel = character->turnAccel;
    racer->levelAccel = character->levelAccel;
    racer->maxY = character->maxY;
    racer->minY = character->minY;
    racer->climbSpeed = character->climbSpeed;
    racer->diveSpeed = character->diveSpeed;
    racer->climbAccel = character->climbAccel;
    racer->diveAccel = character->diveAccel;
    racer->riseAccel = character->riseAccel;
    racer->sinkAccel = character->sinkAccel;
    if (RACER_INFO(obj)->isGhost)
        racer_pal_pulse_reset(obj);
}

/* The plane has run into something */
void react_player(struct Object *obj, struct Object *other)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    struct Object *cloud;

    switch (other->class) {
    case CLASS_PLAYER:
#ifndef VERSION_PROTO
        racer->atBottom = 0;
#endif
        if (obj->forwardSpeed < 0) {
            if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_INVINCIBLE)) && !bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            } else {
                player_hit(obj, racer, 0);
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(BUMP_SFX, 0x7F, 0x10000, 1, 10, 0);
                else
                    gamesfx_play_at(obj->x, obj->y, obj->z, BUMP_SFX, 0x7F, 0x10000, 2, 10, 0);
            }
        } else {
            if (bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
                if (player_hit_spin(obj, RACER_INFO(other)->index, 0, 0)) {
                    voice_hit_victim(other, obj);
                    voice_hit_attacker(other, obj);
                    if (gGameSetup.mode == 6)
                        racer_take_damage(obj, 0x2666);
                }
            } else if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_AIMED_AT))) {
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(0xCE, 0x7F, 0x10000, 1, 10, 0);
                else if (RACER_INFO(other)->index != gLocalPlayerIndex)
                    gamesfx_play_at(obj->x, obj->y, obj->z, 0xCE, 0x7F, 0x10000, 2, 10, 0);
            }
        }
        break;
    case CLASS_COMPUTER:
#ifndef VERSION_PROTO
        racer->atBottom = 0;
#endif
        if (obj->forwardSpeed < 0) {
            if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_INVINCIBLE)) && !bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            } else {
                player_hit(obj, racer, 0);
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(BUMP_SFX, 0x7F, 0x10000, 1, 10, 0);
            }
        } else {
            if (bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
                if (player_hit_spin(obj, RACER_INFO(other)->index, 0, 0)) {
                    voice_hit_victim(other, obj);
                    voice_hit_attacker(other, obj);
                }
            } else if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_AIMED_AT))) {
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(0xCE, 0x7F, 0x10000, 1, 10, 0);
                else
                    gamesfx_play_at(obj->x, obj->y, obj->z, 0xCE, 0x7F, 0x10000, 2, 10, 0);
            }
        }
        break;
    case 4:
        OBJ_TOUCHED(obj) = other;
        if (!(RACER_INFO(obj)->flags & (RACER_AUTOPILOT | RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE))) {
            player_hit(obj, racer, 1);
            if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                gamesfx_play(0x8D, 0x7F, 0x10000, 1, 10, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0x8D, 0x7F, 0x10000, 2, 10, 0);
        }
        break;
    case 20:
        OBJ_TOUCHED(obj) = other;
        player_start_boost(obj, 1, other->pitch, ((s32 *)other->data)[0], ((s32 *)other->data)[1], 1);
        break;
    case 15:
        if (weaponAllocate(obj) && (RACER_INFO(obj)->flags & 1)) {
            cloud = obj_new(33);
            cloud->x = other->x;
            cloud->y = other->y;
            cloud->z = other->z;
            ((struct Object **)cloud->data)[4] = obj;
            obj_initialise(cloud, 0);
        }
        break;
    case 21:
        if (player_hit_spin(obj, ((struct WeaponInfo *)other->data)->owner, 0, 0)) {
            voice_hit_victim(gRacerObjects[((struct WeaponInfo *)other->data)->owner], obj);
            voice_hit_attacker(gRacerObjects[((struct WeaponInfo *)other->data)->owner], obj);
            if (gGameSetup.mode == 6)
                racer_take_damage(obj, 0x1999);
        }
        break;
    case 43:
        player_on_hit(obj);
        break;
#ifdef VERSION_PROTO
    case 45:
#endif
    case 46:
        OBJ_TOUCHED(obj) = other;
        break;
#ifndef VERSION_PROTO
    default:
        OBJ_TOUCHED(obj) = other;
        break;
#endif
    }
}
