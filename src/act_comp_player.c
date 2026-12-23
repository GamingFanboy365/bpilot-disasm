/* The computer racers */
#include "racer.h"
#include "weapon.h"

#define PLACE(index) gGameSetup.currentPlace[index]            /* 0 leads */
#define RACER_AT(place) gGameSetup.ranking.order[place]        /* who is at that place */
#define ABS_BELOW(x, limit) ((u32)((x) + (limit) - 1) <= ((limit) - 1) * 2)

extern s16 ram_atan2(s32 x, s32 y) __attribute__((long_call, const));
extern vu32 gRaceFlags;
extern s32 gRacePlayerCount;

void racer_setup_sprite(struct Object *obj);
void racer_restore_palette(struct Object *obj);
void racer_flash_update(struct Object *obj);
void weaponManager(struct Object *obj);
void comp_engine_sound(struct Object *obj, struct AiRacer *ai);

#define NODE_SIDE(node, x, z) (((x) * (node)->normalX >> 8) + ((z) * (node)->normalZ >> 8) + (node)->distance)
#define SFX(volume) gamesfx_play_at(obj->x, obj->y, obj->z, 0x8E, volume, 0x10000, 2, 10, 0)

#define AXES(nose)                                                                      \
    cosB = (s16)cos_fx(ai->bank);                                                       \
    sinB = (s16)sin_fx(ai->bank);                                                       \
    cosN = (s16)cos_fx(nose);                                                           \
    sinN = (s16)sin_fx(nose);                                                           \
    cosH = (s16)cos_fx(ai->heading);                                                    \
    sinH = (s16)sin_fx(ai->heading)

/* The speed of a plane whose axes are turned: to its side, upwards, forwards */
#define SPEED_X (side * ((sinN * (sinB * sinH >> 12) >> 12) + (cosB * cosH >> 12)) >> 12)                     \
        + (((sinN * (cosB * sinH >> 12) >> 12) - (sinB * cosH >> 12)) * up >> 12)                               \
        + ((cosN * sinH >> 12) * forward >> 12)
#define SPEED_Y (side * (sinB * cosN >> 12) >> 12) + ((cosB * cosN >> 12) * up >> 12) - (sinN * forward >> 12)
#define SPEED_Z (side * ((sinN * (sinB * cosH >> 12) >> 12) - (cosB * sinH >> 12)) >> 12)                     \
        + ((((cosH * cosB >> 12) * sinN >> 12) + (sinH * sinB >> 12)) * up >> 12)                               \
        + ((cosN * cosH >> 12) * forward >> 12)

#define TRAIL                                                                           \
    ai->trailTimer -= 2;                                                                \
    if (ai->trailTimer <= 0) {                                                          \
        struct Object *trail = obj_new(0x25);                                           \
                                                                                        \
        ((s32 *)trail->data)[2] = RACER_INFO(obj)->index;                               \
        ((s32 *)trail->data)[3] = ai->trailKind;                                        \
        obj_initialise(trail, 0);                                                       \
        ai->trailTimer = 4;                                                             \
    }

#define WOBBLE(target, value, speed) {                                                              \
    s32 old = value;                                                                                \
    s32 diff = target - old;                                                                        \
    s32 change, next, newSpeed;                                                                     \
                                                                                                    \
    if (diff > 0)                                                                                   \
        change = 32;                                                                                \
    else if (diff < 0)                                                                              \
        change = -32;                                                                               \
    else                                                                                            \
        change = 0;                                                                                 \
    next = value + (speed << 1) + (change << 1);                                                    \
    newSpeed = speed + change * 2;                                                                  \
    if (newSpeed > 512)                                                                             \
        speed = 512;                                                                                \
    else if (newSpeed < -512)                                                                       \
        speed = -512;                                                                               \
    else                                                                                            \
        speed = newSpeed;                                                                           \
    value = next;                                                                                   \
    if ((target >= old && target <= next) || (target <= old && target >= next))                     \
        target = (s16)rng_b_u16() >> 3;                                                             \
}

/* catches up faster the more it is behind */
#define CATCH_UP(other) {                                                               \
    s32 half = ai->spread >> 1;                                                         \
    s32 lead = (other)->progress - RACER_INFO(obj)->progress;                             \
                                                                                        \
    if (lead > 0)                                                                       \
        limit = (0x10000 - half) * lead >> 4;                                           \
    else if (lead == 0 && RACER_INFO(obj)->nodeDistance <= (other)->nodeDistance)       \
        limit = (0x10000 - half) >> 4;                                                  \
    else                                                                                \
        limit = 0;                                                                      \
    change = limit - ai->handicap > 0 ? 128 : limit - ai->handicap < 0 ? -64 : 0;       \
}

/* Eases the handicap to the limit and returns the forward speed with it */
static inline s32 comp_apply_handicap(struct AiRacer *ai, s32 change, s32 limit, s32 thrust)
{
    ai->handicap += change * 2;
    if (change > 0 && ai->handicap > limit)
        ai->handicap = limit;
    else if (change < 0 && ai->handicap < limit)
        ai->handicap = limit;
    return (ai->handicap + 0x10000) * thrust >> 16;
}

struct Pos16 {
    s16 x, y, z;
};

static inline void comp_advance(struct Object *obj, struct AiRacer *ai)
{
    obj->yaw = ai->nose * 8 + ai->hitYaw + ai->wobbleYaw + ai->shakeYaw;
    if (obj->yaw > 0x3000)
        obj->yaw = 0x3000;
    else if (obj->yaw < -0x3000)
        obj->yaw = -0x3000;
    obj->pitch = ai->shownHeading + ai->spinPitch + ai->wobblePitch + ai->shakePitch;
    obj->roll = ai->bank + ai->wobbleRoll + ai->shakeRoll;
    ((struct Pos16 *)&RACER_INFO(obj)->bankAndNose)->x = ai->bank;
    ((struct Pos16 *)&RACER_INFO(obj)->bankAndNose)->y = ai->nose;
    ((struct Pos16 *)&RACER_INFO(obj)->bankAndNose)->z = ai->heading;
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
}

/* Flies a computer racer's plane */
void act_comp_player(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    s32 dx, dy, dz, x, y, z, x0, x1, x2, x3, t, accel, farX, farZ;

    if (ai->state == 0) {
        ai->state = 1;
        racer_setup_sprite(obj);
        racer_restore_palette(obj);
    }
    if (bit_get(gRaceFlags, 1) && ai->state == 1) {
        ai->state = 2;
        ai->engineState = 1;
    }

    /* the aim flies ahead on a curve through the gates: faster when the plane is near, slower when it is far */
    t = ai->aimTime;
    x0 = ai->gateX[ai->firstGate];
    x1 = ai->gateX[(ai->firstGate + 1) % 4];
    x2 = ai->gateX[(ai->firstGate + 2) % 4];
    x3 = ai->gateX[(ai->firstGate + 3) % 4];
    x = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    x0 = ai->gateY[ai->firstGate];
    x1 = ai->gateY[(ai->firstGate + 1) % 4];
    x2 = ai->gateY[(ai->firstGate + 2) % 4];
    x3 = ai->gateY[(ai->firstGate + 3) % 4];
    y = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    x0 = ai->gateZ[ai->firstGate];
    x1 = ai->gateZ[(ai->firstGate + 1) % 4];
    x2 = ai->gateZ[(ai->firstGate + 2) % 4];
    x3 = ai->gateZ[(ai->firstGate + 3) % 4];
    z = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    farX = (x - obj->x) >> 8;
    farZ = (z - obj->z) >> 8;
    accel = (farX * farX >> 8) + (farZ * farZ >> 8) > 50 ? -32 : 32;
    if (ai->aimSpeed + ai->aimSpeed + accel * 2 > 0)
        ai->aimTime += ai->aimSpeed + ai->aimSpeed + accel * 2;
    if (ai->aimTime > 0xFFF) {
        const struct AiPathNode *node;
        s32 fraction;

        /* the next gate of the path takes the place of the oldest one */
        ai->node = ai_choose_next_node(obj, ai, ai->node);
        node = &gAiPathNodes[ai->node];
        fraction = ai_pick_gate_fraction(obj, ai, node);
        ai->gateX[ai->firstGate] = (node->gateX << 8) + (node->gateDX * fraction >> 8);
        ai->gateY[ai->firstGate] = ai_pick_gate_height(obj, ai, node);
        ai->gateZ[ai->firstGate] = (node->gateZ << 8) + (node->gateDZ * fraction >> 8);
        ai->firstGate = (ai->firstGate + 1) % 4;
        ai->aimTime = 0;
        if (ai->yellowAhead == 0 && node->yellowZone) {
            ai->yellowEnter = ai->node;
            ai->yellowAhead = 1;
        }
        if (ai->yellowAhead == 1 && !node->yellowZone) {
            ai->yellowLeave = ai->node;
            ai->yellowAhead = 0;
        }
        if (ai->redAhead == 0 && node->redZone) {
            ai->redEnter = ai->node;
            ai->redAhead = 1;
        }
        if (ai->redAhead == 1 && !node->redZone) {
            ai->redLeave = ai->node;
            ai->redAhead = 0;
        }
        if (ai->turboAhead == 0 && node->turboZone) {
            ai->turboEnter = ai->node;
            ai->turboAhead = 1;
        }
        if (ai->turboAhead == 1 && !node->turboZone) {
            ai->turboLeave = ai->node;
            ai->turboAhead = 0;
        }
        if (ai->itemEnter == -1 && ai->itemLeave == -1 && ((const u8 *)node)[18]) {
            ai->itemEnter = ai->node;
            ai->itemLeave = ai->node;
        }
        if (ai->unk90[1] == -1 && ai->unk90[2] == -1 && ((const u8 *)node)[19])
            ai->unk90[1] = ai->node;
        if (ai->unk90[1] != -1 && ai->unk90[2] == -1 && !((const u8 *)node)[19])
            ai->unk90[2] = ai->node;
    }
    ai->aimSpeed += accel * 2;
    if (ai->aimSpeed < 0)
        ai->aimSpeed = 0;
    dx = x - obj->x;
    dy = y - obj->y;
    dz = z - obj->z;

    if (gRaceFlags & 2) {
        s32 thrust, forward, cosB, sinB, cosN, sinN, cosH, sinH, side, up;
        s32 angle, newAngle, next, change, power;

        if (RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN)) {
            if (ai->turnSpeed > 0)
                change = -32;
            else if (ai->turnSpeed < 0)
                change = 32;
            else
                change = 0;
            next = ai->heading + (ai->turnSpeed << 1) + (change << 1);

            ai->turnSpeed += change * 2;
            ai->heading = next;
        } else {
            /* turns towards the aim, so that it stops turning when it looks at it */
            s32 speed, wanted, diff, stop;

            wanted = ram_atan2(dx, dz);
            diff = angle_diff_iwram(wanted, ai->heading);
            if (diff > 0)
                change = 32;
            else if (diff < 0)
                change = -32;
            else
                change = 0;
            next = ai->heading + (ai->turnSpeed << 1) + (change << 1);
            speed = ai->turnSpeed;
            if ((speed > 0 && diff > 0) || (speed < 0 && diff < 0)) {
                stop = sdiv(-(speed * speed), -change << 1);
                diff = angle_diff_iwram(wanted, next);
                if ((speed > 0 && stop >= diff) || (speed < 0 && stop <= diff))
                    change = -change;
            }
            ai->turnSpeed += change * 2;
            ai->heading = next;
        }

        {
            s32 speed, change, limit, index;

            if (RACER_INFO(obj)->flags & RACER_ON_ROUTE)
                speed = obj->forwardSpeed * ai->speedScale >> 12;
            else
                speed = ai->speed;
            if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_HIT_SPIN)) || (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_HIT)) && ai->hitStage > 0)) {
                limit = ai->cruiseSpeed;
                if (speed < 0) {
                    change = 655;
                } else if (speed >= 0 && speed <= ai->cruiseSpeed) {
                    index = speed >> 11;
                    change = ai->throttleCurve[index];
                } else if (speed > ai->cruiseSpeed && speed <= 0x10000) {
                    index = speed >> 11;
                    change = ai->brakeCurve[index];
                } else {
                    change = ai->brakeCurve[32];
                }
            } else if (RACER_INFO(obj)->flags & RACER_INVINCIBLE) {
                if (speed < 0) {
                    change = 655;
                    limit = 0x13333;
                } else if (speed >= 0 && speed <= 0x13333) {
                    change = 655;
                    limit = 0x13333;
                } else {
                    change = -655;
                    limit = 0x13333;
                }
            } else if (!(RACER_INFO(obj)->flags & RACER_WOBBLE)) {
                if (speed < 0) {
                    change = 655;
                    limit = 0x10000;
                } else if (speed >= 0 && speed <= 0x10000) {
                    index = speed >> 11;
                    change = ai->throttleCurve[index];
                    limit = 0x10000;
                } else {
                    change = ai->brakeCurve[32];
                    limit = 0x10000;
                }
            } else {
                limit = 0x8000;
                if (speed < 0) {
                    change = 655;
                } else if (speed >= 0 && speed <= ai->cruiseSpeed) {
                    change = 655;
                } else if (speed > ai->cruiseSpeed && speed <= 0x8000) {
                    index = speed >> 11;
                    change = ai->throttleCurve[index];
                } else if (speed >= 0x8000 && speed <= 0x10000) {
                    index = speed >> 11;
                    change = ai->brakeCurve[index];
                } else {
                    change = ai->brakeCurve[32];
                }
            }
            thrust = ((speed << 1) + (change << 1)) * ai->topSpeed >> 16;
            speed += change * 2;
            if (change > 0) {
                if (speed > limit)
                    speed = limit;
            } else if (change < 0) {
                if (speed < limit)
                    speed = limit;
            }
            ai->speed = speed;
        }
        {
            s32 speed, change;

            if (RACER_INFO(obj)->flags & RACER_ON_ROUTE)
                speed = obj->sideSpeed;
            else
                speed = ai->sideSpeed;
            change = speed < 0 ? 5 : speed > 0 ? -5 : 0;
            side = (speed << 1) + (change << 1);
            speed += change * 2;
            if (change > 0) {
                if (speed > 0)
                    speed = 0;
            } else if (speed < 0)
                speed = 0;
            ai->sideSpeed = speed;
        }
        {
            s32 speed, change, limit;

            if ((RACER_INFO(obj)->flags & RACER_ON_ROUTE) && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN)))
                speed = obj->verticalSpeed;
            else
                speed = ai->verticalSpeed;
            if (((RACER_INFO(obj)->flags & RACER_HIT) && ai->hitStage == 0) || (RACER_INFO(obj)->flags & RACER_HIT_SPIN)) {
                change = -10;
                limit = -300;
            } else {
                change = speed < 0 ? 5 : speed > 0 ? -5 : 0;
                limit = 0;
            }
            up = (speed << 1) + (change << 1);
            speed += change * 2;
            if (change > 0) {
                if (speed > limit)
                    speed = limit;
            } else if (speed < limit) {
                speed = limit;
            }
            ai->verticalSpeed = speed;
        }

        /* rubber band: in mode 4 the last racer counts, else the first player */
        {
            s32 change, limit;
            struct Object *other;

            if (gGameSetup.mode == 4) {
                s32 place = 0, last = -1, i;

                for (i = 0; i < gRacePlayerCount; i++) {
                    other = gRacerObjects[i];
                    if (PLACE(RACER_INFO(other)->index) > place) {
                        place = PLACE(RACER_INFO(other)->index);
                        last = i;
                    }
                }
                other = gRacerObjects[last];
                CATCH_UP(RACER_INFO(other))
                forward = comp_apply_handicap(ai, change, limit, thrust);
            } else {
                other = gRacerObjects[0];
                if (PLACE(RACER_INFO(other)->index) > 3) {
                    if (gGameSetup.raceKind == 4 || gGameSetup.raceKind == 5 || gGameSetup.raceKind == 1
                        || gGameSetup.raceKind == 2 || gGameSetup.raceKind == 3) {
                        change = 0;
                        limit = 0;
                    } else {
                        /* the first player is in the second half of the field: no catching up; after 20 seconds in the
                           last place, go for half speed until the player has passed somebody */
                        limit = RACER_INFO(other)->lastTicks > 1199 ? -0x8000 : 0;
                        change = limit - ai->handicap > 0 ? 32 : limit - ai->handicap < 0 ? -32 : 0;
                    }
                } else {
                    CATCH_UP(RACER_INFO(other))
                }
                forward = comp_apply_handicap(ai, change, limit, thrust);
            }
        }

        /* 1 the power of the boost rises, 2 full power, 3 it fades */
        if (ai->boostState) {
            switch (ai->boostState) {
            case 1:
                power = ai->boostPower + 0x3332;
                if (power > 0xFFFF) {
                    s32 time, share;
                    s32 *length = &ai->boostTime;

                    ai->boostPower = 0x10000;
                    ai->boostState = 2;
                    share = 0x10000 / 7;
                    share *= PLACE(RACER_INFO(obj)->index);
                    time = ai->boostBase + (ai->boostExtra * share >> 16);
                    if (ai->boostShort)
                        *length = time * 0xCCCC >> 16;
                    else
                        *length = time;
                } else {
                    ai->boostPower = power;
                }
                TRAIL
                break;
            case 2:
                ai->boostTime -= 2;
                if (ai->boostTime <= 0) {
                    ai->boostState = 3;
                    RACER_INFO(obj)->flags &= ~RACER_BOOST_HOLDS;
                }
                TRAIL
                break;
            case 3:
                power = ai->boostPower - 0x1000;
                if (power <= 0) {
                    ai->boostState = 0;
                    ai->boostPower = 0;
                    RACER_INFO(obj)->flags &= ~RACER_BOOST;
                } else {
                    ai->boostPower = power;
                }
                break;
            }
            forward += ai->boostPower * 0x780 >> 16;
        }

        if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_HIT))) {
            /* shot down: falls, then rolls over twice */
            if (ai->hitStage == 0) {
                s32 wanted = ai->verticalSpeed * -50;

                if (wanted > 0x4000)
                    wanted = 0x4000;
                ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
                ai->nose -= angle_diff_iwram(ai->nose, wanted) >> 2;
                ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
                AXES(ai->nose);
                obj->speedX = SPEED_X;
                obj->speedY = SPEED_Y;
                obj->speedZ = SPEED_Z;
                if (obj->y + obj->speedY < ai->minY) {
                    obj->speedY = ai->minY - obj->y;
                    ai->speed = ai->cruiseSpeed;
                    ai->verticalSpeed = 0;
                    ai->sideSpeed >>= 1;
                    ai->hitStage = 1;
                    SFX(70);
                }
            } else {
                s32 sin;

                ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
                ai->nose = 0;
                ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
                AXES(ai->nose);
                obj->speedX = SPEED_X;
                obj->speedY = 0;
                obj->speedZ = SPEED_Z;
                angle = ai->hitYaw;
                newAngle = angle + 0x1000;
                ai->hitYaw = newAngle;
                sin = (s16)sin_fx((s16)newAngle >> 1);
                obj->speedY = ((sin * sin >> 12) * 2000 >> 12) - obj->y;
                if (angle < 0 && newAngle >= 0) {
                    ai->hitStage++;
                    if (ai->hitStage == 2) {
                        SFX(70);
                    } else if (ai->hitStage == 3) {
                        SFX(34);
                        obj->speedY = 0;
                        ai->hitYaw = 0;
                        ai->hitStage = 0;
                        ai->nose = 0;
                        RACER_INFO(obj)->flags &= ~RACER_HIT;
                        ai->engineState = 1;
                    }
                }
            }
        } else if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_HIT_SPIN))) {
            /* hit and spinning: hops over the ground twice */

            ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
            ai->nose -= angle_diff_iwram(ai->nose, 0) >> 2;
            ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
            AXES(ai->nose);
            obj->speedX = SPEED_X;
            obj->speedY = SPEED_Y;
            obj->speedZ = SPEED_Z;
            if (obj->y + obj->speedY <= ai->minY) {
                if (ai->spinBounces == 0)
                    SFX(70);
                else
                    SFX(34);
                obj->speedY = ai->minY - obj->y;
                ai->verticalSpeed = 100;
                ai->spinPitchSpeed = ai->spinPitchSpeed > 0 ? 0xCCC : -0xCCC;
                ai->spinBounces++;
            }
            angle = ai->spinPitch;
            newAngle = angle + ai->spinPitchSpeed * 2;
            if (ai->spinBounces == 2 && ((angle <= 0 && newAngle >= 0) || (angle >= 0 && newAngle <= 0))) {
                newAngle = 0;
                ai->spinBounces = 0;
                RACER_INFO(obj)->flags &= ~RACER_HIT_SPIN;
            }
            ai->spinPitch = newAngle;
        } else {
            /* the nose points at the aim, that is how the plane climbs and dives; the bank follows from the turning */
            ai->bank -= angle_diff_iwram(ai->bank, ai->turnSpeed << 6) >> 5;
            ai->nose -= angle_diff_iwram(ai->nose, ram_atan2(-dy, isqrt(dx * dx + dz * dz))) >> 4;
            ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
            AXES(ai->nose);
            obj->speedX = SPEED_X;
            obj->speedY = SPEED_Y;
            obj->speedZ = SPEED_Z;
            if (ai->minY > obj->y + obj->speedY) {
                if (obj->y > ai->minY)
                    SFX(70);
                obj->speedY = ai->minY - obj->y;
                ai->verticalSpeed = -(ai->verticalSpeed >> 1);
                ai->speed = ai->cruiseSpeed;
                ai->sideSpeed >>= 1;
            }
        }
        obj->forwardSpeed = forward >> 1;

        if ((RACER_INFO(obj)->flags & RACER_WOBBLE) && !(RACER_INFO(obj)->flags & RACER_HIT_SPIN)) {
            if (!ai->wobbling) {
                ai->wobbling = 1;
                ai->wobbleRollTarget = (s16)rng_b_u16() >> 3;
                ai->wobbleYawTarget = (s16)rng_b_u16() >> 3;
                ai->wobblePitchTarget = (s16)rng_b_u16() >> 3;
            }
            WOBBLE(ai->wobbleRollTarget, ai->wobbleRoll, ai->wobbleRollSpeed)
            WOBBLE(ai->wobbleYawTarget, ai->wobbleYaw, ai->wobbleYawSpeed)
            WOBBLE(ai->wobblePitchTarget, ai->wobblePitch, ai->wobblePitchSpeed)
        } else {
            s32 roll = ai->wobbleRoll - (ai->wobbleRoll >> 3);
            s32 yaw = ai->wobbleYaw - (ai->wobbleYaw >> 3);
            s32 pitch = ai->wobblePitch - (ai->wobblePitch >> 3);

            ai->wobbleRoll = roll - (roll >> 3);
            ai->wobbleYaw = yaw - (yaw >> 3);
            ai->wobblePitch = pitch - (pitch >> 30);
        }
        if (RACER_INFO(obj)->flags & RACER_SHAKE) {
            if (!ai->shaking) {
                ai->shaking = 1;
                ai->shakeRollTarget = (s16)rng_b_u16() >> 2;
                ai->shakeYawTarget = (s16)rng_b_u16() >> 2;
                ai->shakePitchTarget = (s16)rng_b_u16() >> 2;
            }
            ai->shakeRoll -= (ai->shakeRoll - ai->shakeRollTarget) >> 3;
            ai->shakeYaw -= (ai->shakeYaw - ai->shakeYawTarget) >> 3;
            ai->shakePitch -= (ai->shakePitch - ai->shakePitchTarget) >> 3;
            ai->shakeRoll -= (ai->shakeRoll - ai->shakeRollTarget) >> 3;
            ai->shakeYaw -= (ai->shakeYaw - ai->shakeYawTarget) >> 3;
            ai->shakePitch -= (ai->shakePitch - ai->shakePitchTarget) >> 3;
        } else {
            ai->shakeRoll -= ai->shakeRoll >> 3;
            ai->shakeYaw -= ai->shakeYaw >> 3;
            ai->shakePitch -= ai->shakePitch >> 3;
            ai->shakeRoll -= ai->shakeRoll >> 3;
            ai->shakeYaw -= ai->shakeYaw >> 3;
            ai->shakePitch -= ai->shakePitch >> 3;
        }
    } else {
        s32 forward = (ai->speed * ai->topSpeed >> 16) * 2;
        s32 sinH = (s16)sin_fx(ai->heading);
        s32 cosH = (s16)cos_fx(ai->heading);

        obj->speedX = sinH * forward >> 12;
        obj->speedY = 0;
        obj->speedZ = cosH * forward >> 12;
    }

    comp_advance(obj, ai);
    RACER_INFO(obj)->flags &= ~(RACER_ON_ROUTE | RACER_AIMED_AT);
    OBJ_TOUCHED(obj) = NULL;

    if ((u32)gGameSetup.phase > 6) {
        const struct AiPathNode *node;
        s32 random;

        if (!ai->yellowNow) {
            if (ai->yellowEnter != -1) {
                node = &gAiPathNodes[ai->yellowEnter];
                if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                    ai->yellowNow = 1;
                    ai->yellowEnter = -1;
                }
            }
        } else if (ai->yellowLeave != -1) {
            node = &gAiPathNodes[ai->yellowLeave];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                ai->yellowNow = 0;
                ai->yellowLeave = -1;
            }
        }
        if (!ai->redNow) {
            if (ai->redEnter != -1) {
                node = &gAiPathNodes[ai->redEnter];
                if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                    ai->redNow = 1;
                    ai->redEnter = -1;
                }
            }
        } else if (ai->redLeave != -1) {
            node = &gAiPathNodes[ai->redLeave];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                ai->redNow = 0;
                ai->redLeave = -1;
            }
        }
        if (!ai->turboNow) {
            if (ai->turboEnter != -1) {
                node = &gAiPathNodes[ai->turboEnter];
                if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                    ai->turboNow = 1;
                    ai->turboEnter = -1;
                }
            }
        } else if (ai->turboLeave != -1) {
            node = &gAiPathNodes[ai->turboLeave];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                ai->turboNow = 0;
                ai->turboLeave = -1;
            }
        }
        if (!ai->itemNow && ai->itemEnter != -1) {
            node = &gAiPathNodes[ai->itemEnter];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < -60000 && NODE_SIDE(node, obj->x, obj->z) >= -60000) {
                ai->itemNow = 1;
                ai->itemEnter = -1;
            }
        } else if (ai->itemNow && ai->itemLeave != -1) {
            node = &gAiPathNodes[ai->itemLeave];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < -20000 && NODE_SIDE(node, obj->x, obj->z) >= -20000) {
                ai->itemNow = 0;
                ai->itemLeave = -1;
            }
        }

        /* when to use the item */
        if ((u16)RACER_INFO(obj)->item == 1 || (u16)RACER_INFO(obj)->item == 9 || (u16)RACER_INFO(obj)->item == 2) {
            if (!(RACER_INFO(obj)->flags & RACER_CAUGHT)) {
                s32 i;

                if (RACER_AT(RACER_INFO(obj)->index) && ai->itemNow) {
                    RACER_INFO(obj)->flags |= RACER_USE_ITEM;
                } else {
                    /* somebody close behind that flies in the same direction */
                    for (i = PLACE(RACER_INFO(obj)->index) + 1; i < gGameSetup.racerCount; i++) {
                        struct Object *other = gRacerObjects[RACER_AT(i)];
                        s32 sideX = obj->x - other->x;
                        s32 nearZ;

                        x3 = obj->z - other->z;
                        accel = sideX >> 8;
                        nearZ = x3 >> 8;
                        if (accel * accel + nearZ * nearZ <= 1999) {
                            dy = ram_atan2(sideX, x3);
                            if (ABS_BELOW(obj->pitch - dy, 0x1000) && ABS_BELOW(obj->pitch - other->pitch, 0x1000))
                                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
                        }
                    }
                }
                if (!bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_USE_ITEM)) && ai->yellowNow && obj->y <= 6000 && (random = rng_b_u16() & 0xFFFF) < 1000)
                    RACER_INFO(obj)->flags |= RACER_USE_ITEM;
            } else {
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
            }
        } else if ((u16)RACER_INFO(obj)->item == 8) {
            if (PLACE(RACER_INFO(obj)->index) || ai->itemNow)
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        } else if ((u16)RACER_INFO(obj)->item == 3 || (u16)RACER_INFO(obj)->item == 10 || (u16)RACER_INFO(obj)->item == 4) {
            if (ai->redNow)
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        } else if ((u16)RACER_INFO(obj)->item == 5) {
            if (ai->turboNow && !bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_BOOST)) && (random = rng_b_u16() & 0xFFFF) < 1000)
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        } else if ((u16)RACER_INFO(obj)->item == 6) {
            if (PLACE(RACER_INFO(obj)->index))
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
            else if (ai->itemNow || (RACER_INFO(obj)->flags & RACER_CAUGHT))
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        } else if ((u16)RACER_INFO(obj)->item == 7) {
            RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        }
    }
    weaponManager(obj);
    if (RACER_INFO(obj)->flags & RACER_INVINCIBLE) {
        if ((s16)(RACER_INFO(obj)->invincibleTimer - 2) <= 0) {
            RACER_INFO(obj)->invincibleTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_INVINCIBLE;
            ai->engineState = 1;
            racer_pal_pulse_end(obj);
        } else {
            RACER_INFO(obj)->invincibleTimer -= 2;
            racer_pal_pulse_update(obj);
        }
    }
    if (RACER_INFO(obj)->flags & RACER_WOBBLE) {
        if ((s16)(RACER_INFO(obj)->wobbleTimer - 2) <= 0) {
            RACER_INFO(obj)->wobbleTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_WOBBLE;
            ai->wobbling = 0;
            ai->engineState = 1;
        } else {
            RACER_INFO(obj)->wobbleTimer -= 2;
        }
    }
    if (RACER_INFO(obj)->flags & RACER_SHAKE) {
        if ((s16)(RACER_INFO(obj)->hitShakeTimer - 2) <= 0) {
            RACER_INFO(obj)->hitShakeTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_SHAKE;
            ai->shaking = 0;
        } else {
            RACER_INFO(obj)->hitShakeTimer -= 2;
        }
    }
    if (RACER_INFO(obj)->flags & RACER_FLASH)
        racer_flash_update(obj);
    if ((u32)gGameSetup.phase > 6)
        comp_engine_sound(obj, ai);
    RACER_INFO(obj)->isAudible = 0;
    if (RACER_INFO(obj)->isGhost)
        racer_pal_pulse_update(obj);
}

void comp_start_invincible(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 index = info->index;
    struct AiRacer *ai;
    s32 bonus = 0x10000 / 7;

    bonus *= gGameSetup.currentPlace[index];
    info->invincibleTimer = ((bonus * 300) >> 16) + 300;
    info->flags |= RACER_INVINCIBLE;
    ai = &gAiRacers[index];
    ai->engineState = 6;
    racer_pal_pulse_reset(obj);
}

void comp_start_boost(struct Object *obj, s32 a, s32 b, s32 c)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];

    ai->boostState = 1;
    RACER_INFO(obj)->flags |= RACER_BOOST | RACER_BOOST_HOLDS;
    ai->trailTimer = 0;
    ai->boostBase = a;
    ai->boostExtra = b;
    ai->boostShort = c;
    ai->trailKind = 0;
}

void comp_on_hit(struct Object *obj)
{
    struct AiRacer *ai;

#ifdef VERSION_PROTO
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 0x7F, 0x10000, 2, 4, 0);
#else
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 0x3F, 0x10000, 2, 4, 0);
#endif
    if (RACER_INFO(obj)->flags & RACER_INVINCIBLE)
        return;
    racer_flash_palette(obj);
    if (!(RACER_INFO(obj)->flags & (RACER_BEATEN | RACER_HIT | RACER_HIT_SPIN | RACER_WOBBLE))) {
        ai = &gAiRacers[RACER_INFO(obj)->index];
        RACER_INFO(obj)->flags |= RACER_SHAKE;
        RACER_INFO(obj)->hitShakeTimer = 20;
        ai->shaking = 0;
        if (ai->speed > ai->hitSpeed)
            ai->speed = ai->hitSpeed;
    }
}

void free_comp_player(struct Object *obj)
{
    gAiRacers[RACER_INFO(obj)->index].engineState = 0;
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
}

void comp_finish(struct Object *obj)
{
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
    RACER_INFO(obj)->flags |= RACER_FINISHED;
}

s32 comp_hit(struct Object *obj, s32 attacker, s32 spin)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    s32 hit = 0;
    s32 gravity, time;

    if (!(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE))) {
        if (!spin) {
            RACER_INFO(obj)->flags |= RACER_HIT;
            ai->hitStage = 0;
        } else {
            RACER_INFO(obj)->flags |= RACER_HIT_SPIN;
            gravity = -10;
            time = (ai->minY - obj->y) * gravity;
            time = sdiv(isqrt(time * 2) << 8, 10);
            ai->spinPitchSpeed = sdiv(0x1800000, time);
            if (rng_b_u16() & 1)
                ai->spinPitchSpeed = -ai->spinPitchSpeed;
        }
        ai->engineState = 3;
        hit = 1;
    }
    if (ai->boostState)
        ai->boostState = 3;
    return hit;
}
