/* Flies a computer racer's plane (draft, does not match: 8200 of 8260 bytes, frame 0x8C, ROM 0x94).
   Equivalent to the ROM in test/comp_player.py. What differs: which values are kept in registers over the whole function
   (cosH and one more value are on the stack in the ROM, sinB and sinN are swapped), and with it the order of
   the blocks. The "== 1" of some flag tests is a guess that brings that order closer; it changes nothing else. */
#include "racer.h"
#define STATE(ai) (*(u16 *)&(ai)->unk0)

/* what the code proves about the unknown fields of struct AiRacer */
#define state unk0
#define bank unk2
#define nose unk4                       /* nose down is positive */
#define shownHeading unk6
#define turnSpeed unk8
#define heading unkC
#define aimSpeed unk14[0]
#define aimTime unk14[1]                /* place of the aim between the middle two gates, 0-0x1000 */
#define firstGate unk50
#define sideSpeed unkA0
#define verticalSpeed unkA4
#define hitStage unkB8
#define handicap unkBC[0]               /* +0x10000: factor of the speed */
#define wobbles(ai) (&(ai)->unkBC[1])   /* [3] {wanted, value, speed}: bank, nose, heading */
#define wobbling(ai) ((ai)->unkBC[10])
#define offsets(ai) (&(ai)->unkBC[11])  /* [3] {wanted, value} */
#define offsetsOn unk100
#define spinBounces unk114
#define spinPitchSpeed unk118
#define boostPower unk120[0]
#define boostTime unk120[1]
#define trailTimer unk128
#define boostBase unk12C
#define boostExtra unk130
#define boostStart unk134
#define trailKind unk138
#define slowSpeed unk144
#define topSpeed unk148                 /* world speed of speed 0x10000 */
#define speedScale unk14C
#define throttleCurve(ai) ((const s32 *)(ai)->unk150)
#define brakeCurve(ai) ((const s32 *)(ai)->unk154)
#define HIT_YAW(ai) (*(s16 *)&(ai)->unkB4)
#define SPIN_PITCH(ai) (*(s16 *)((u8 *)(ai) + 0x11A))

#define PLACE(index) gGameSetup.unk30[index]            /* 0 leads */
#define RACER_AT(place) ((u8 *)&gGameSetup)[0x41 + (place)]
#define ABS_BELOW(x, limit) ((u32)((x) + (limit) - 1) <= ((limit) - 1) * 2)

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
#define SPEED_X (side * ((sinN * (sinH * sinB >> 12) >> 12) + (cosH * cosB >> 12)) >> 12)                     \
        + (((sinN * (sinH * cosB >> 12) >> 12) - (sinB * cosH >> 12)) * up >> 12)                               \
        + ((sinH * cosN >> 12) * forward >> 12)
#define SPEED_Y (side * (sinB * cosN >> 12) >> 12) + ((cosN * cosB >> 12) * up >> 12) - (forward * sinN >> 12)
#define SPEED_Z (side * ((sinN * (sinB * cosH >> 12) >> 12) - (sinH * cosB >> 12)) >> 12)                     \
        + ((((cosH * cosB >> 12) * sinN >> 12) + (sinH * sinB >> 12)) * up >> 12)                               \
        + ((cosH * cosN >> 12) * forward >> 12)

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

#define WOBBLE(axis) {                                                                  \
    s32 old = (axis)[1];                                                                \
    s32 change = (axis)[0] - old > 0 ? 32 : (axis)[0] - old < 0 ? -32 : 0;              \
    s32 new = (axis)[1] + (axis)[2] * 2 + change * 2;                                   \
    s32 speed = (axis)[2] + change * 2;                                                 \
                                                                                        \
    (axis)[2] = speed > 512 ? 512 : speed < -512 ? -512 : speed;                        \
    (axis)[1] = new;                                                                    \
    if (((axis)[0] >= old && (axis)[0] <= new) || ((axis)[0] <= old && (axis)[0] >= new)) \
        (axis)[0] = (s16)rng_b_u16() >> 3;                                              \
}

#define EASE(value, wanted, shift)                                                      \
    value -= (value - (wanted)) >> shift;                                               \
    value -= (value - (wanted)) >> shift

/* catches up faster the more it is behind */
#define CATCH_UP(other) {                                                               \
    s32 half = ai->spread >> 1;                                                         \
    s32 lead = (other)->score - RACER_INFO(obj)->score;                                 \
                                                                                        \
    if (lead > 0)                                                                       \
        limit = (0x10000 - half) * lead >> 4;                                           \
    else if (lead == 0 && *(s32 *)RACER_INFO(obj)->unk70 <= *(s32 *)(other)->unk70)     \
        limit = (0x10000 - half) >> 4;                                                  \
    else                                                                                \
        limit = 0;                                                                      \
    change = limit - ai->handicap > 0 ? 128 : limit - ai->handicap < 0 ? -64 : 0;       \
}

struct Pos16 {
    s16 x, y, z;
};

void act_comp_player(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    s32 dx, dy, dz, x, y, z, x0, x1, x2, x3, t, accel, farX, farZ;

    if (STATE(ai) == 0) {
        STATE(ai) = 1;
        racer_setup_sprite(obj);
        racer_restore_palette(obj);
    }
    if (bit_get(gRaceFlags, 1) && STATE(ai) == 1) {
        STATE(ai) = 2;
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
        if (ai->unk54 == 0 && node->unkA[3]) {
            ai->unk5C = ai->node;
            ai->unk54 = 1;
        }
        if (ai->unk54 == 1 && !node->unkA[3]) {
            ai->unk60 = ai->node;
            ai->unk54 = 0;
        }
        if (ai->unk64 == 0 && node->unkA[2]) {
            ai->unk6C = ai->node;
            ai->unk64 = 1;
        }
        if (ai->unk64 == 1 && !node->unkA[2]) {
            ai->unk70 = ai->node;
            ai->unk64 = 0;
        }
        if (ai->unk74 == 0 && node->unkA[1]) {
            ai->unk7C = ai->node;
            ai->unk74 = 1;
        }
        if (ai->unk74 == 1 && !node->unkA[1]) {
            ai->unk80 = ai->node;
            ai->unk74 = 0;
        }
        if (ai->unk88 == -1 && ai->unk8C == -1 && ((const u8 *)node)[18]) {
            ai->unk88 = ai->node;
            ai->unk8C = ai->node;
        }
        if (ai->unk90[1] == -1 && ai->unk90[2] == -1 && ((const u8 *)node)[19])
            ai->unk90[1] = ai->node;
        if (ai->unk90[1] != -1 && ai->unk90[2] == -1 && !((const u8 *)node)[19])
            ai->unk90[2] = ai->node;
    }
    if (ai->aimSpeed + accel * 2 < 0)
        ai->aimSpeed = 0;
    else
        ai->aimSpeed += accel * 2;
    dx = x - obj->x;
    dy = y - obj->y;
    dz = z - obj->z;

    if (gRaceFlags & 2) {
        s32 thrust, forward, cosB, sinB, cosN, sinN, cosH, sinH, side, up;

        /* turns towards the aim, so that it stops turning when it looks at it */
        if (!(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN))) {
            s32 speed, wanted, diff, change, next, stop;

            wanted = ram_atan2(dx, dz);
            diff = angle_diff_iwram(wanted, ai->heading);
            change = diff > 0 ? 32 : diff < 0 ? -32 : 0;
            speed = ai->turnSpeed;
            next = ai->heading + (speed << 1) + (change << 1);
            if ((speed > 0 && diff > 0) || (speed < 0 && diff < 0)) {
                stop = sdiv(-(speed * speed), -change << 1);
                diff = angle_diff_iwram(wanted, next);
                if ((speed > 0 && stop >= diff) || (speed < 0 && stop <= diff))
                    change = -change;
            }
            ai->turnSpeed = speed + change * 2;
            ai->heading = next;
        } else {
            s32 change = ai->turnSpeed > 0 ? -32 : ai->turnSpeed < 0 ? 32 : 0;

            s32 next = ai->heading + (ai->turnSpeed << 1) + (change << 1);

            ai->heading = next;
            ai->turnSpeed += change * 2;
        }

        {
            s32 speed, change, limit;

            if (bit_get(RACER_INFO(obj)->flags, 16))
                speed = ai->speedScale * obj->unk50 >> 12;
            else
                speed = ai->speed;
            if (bit_get(RACER_INFO(obj)->flags, 8) || (bit_get(RACER_INFO(obj)->flags, 7) == 1 && ai->hitStage > 0)) {
                limit = ai->slowSpeed;
                if (speed < 0)
                    change = 655;
                else if (speed >= 0 && speed <= limit)
                    change = throttleCurve(ai)[speed >> 11];
                else if (speed > limit && speed <= 0x10000)
                    change = brakeCurve(ai)[speed >> 11];
                else if (speed > 0x10000)
                    change = brakeCurve(ai)[32];
            } else if (bit_get(RACER_INFO(obj)->flags, 12) == 1) {
                limit = 0x13333;
                if (speed < 0)
                    change = 655;
                else if (speed >= 0 && speed <= 0x13333)
                    change = 655;
                else if (speed > 0x13333)
                    change = -655;
            } else if (bit_get(RACER_INFO(obj)->flags, 13) == 1) {
                limit = 0x8000;
                if (speed < 0)
                    change = 655;
                else if (speed >= 0 && speed <= ai->slowSpeed)
                    change = 655;
                else if (speed > ai->slowSpeed && speed <= 0x8000)
                    change = throttleCurve(ai)[speed >> 11];
                else if (speed > 0x8000 && speed <= 0x10000)
                    change = brakeCurve(ai)[speed >> 11];
                else if (speed > 0x10000)
                    change = brakeCurve(ai)[32];
            } else {
                limit = 0x10000;
                if (speed < 0)
                    change = 655;
                else if (speed >= 0 && speed <= 0x10000)
                    change = throttleCurve(ai)[speed >> 11];
                else if (speed > 0x10000)
                    change = brakeCurve(ai)[32];
            }
            thrust = ai->topSpeed * ((speed << 1) + (change << 1)) >> 16;
            speed += change * 2;
            if (change > 0 && speed > limit)
                speed = limit;
            else if (change < 0 && speed < limit)
                speed = limit;
            ai->speed = speed;
        }
        {
            s32 speed, change;

            if (bit_get(RACER_INFO(obj)->flags, 16))
                speed = obj->unk48;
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

            if (bit_get(RACER_INFO(obj)->flags, 16) && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN)))
                speed = obj->unk4C;
            else
                speed = ai->verticalSpeed;
            if ((bit_get(RACER_INFO(obj)->flags, 7) && ai->hitStage == 0) || bit_get(RACER_INFO(obj)->flags, 8) == 1) {
                change = -10;
                limit = -300;
            } else {
                change = speed < 0 ? 5 : speed > 0 ? -5 : 0;
                limit = 0;
            }
            up = (speed << 1) + (change << 1);
            speed += change * 2;
            if ((change > 0 && speed > limit) || (change <= 0 && speed < limit))
                speed = limit;
            ai->verticalSpeed = speed;
        }

        /* rubber band: in mode 4 the last racer counts, else the first player */
        {
            s32 change, limit, value;

            struct Object *other;

            if (gGameSetup.mode == 4) {
                s32 last = -1, place = 0, i;

                for (i = 0; i < gRacePlayerCount; i++) {
                    other = gRacerObjects[i];
                    if (PLACE(RACER_INFO(other)->index) > place) {
                        place = PLACE(RACER_INFO(other)->index);
                        last = i;
                    }
                }
                other = gRacerObjects[last];
                CATCH_UP(RACER_INFO(other))
            } else if (other = gRacerObjects[0], PLACE(RACER_INFO(other)->index) <= 3) {
                CATCH_UP(RACER_INFO(other))
            } else if (*(s16 *)gGameSetup.unk14 == 4 || *(s16 *)gGameSetup.unk14 == 5 || *(s16 *)gGameSetup.unk14 == 1
                || *(s16 *)gGameSetup.unk14 == 2 || *(s16 *)gGameSetup.unk14 == 3) {
                change = 0;
                limit = 0;
            } else {
                /* the first player is in the second half of the field: wait for him */
                limit = *(s32 *)((u8 *)RACER_INFO(other) + 0x80) > 0x4AF ? -0x8000 : 0;
                change = limit - ai->handicap > 0 ? 32 : limit - ai->handicap < 0 ? -32 : 0;
            }
            value = ai->handicap + change * 2;
            if (change > 0 && value > limit)
                value = limit;
            ai->handicap = value;
            if (change < 0 && ai->handicap < limit)
                ai->handicap = limit;
        }
        forward = (ai->handicap + 0x10000) * thrust >> 16;

        /* 1 the power of the boost rises, 2 full power, 3 it fades */
        if (ai->boostState) {
            switch (ai->boostState) {
            case 1:
                if (ai->boostPower + 0x3332 > 0xFFFF) {
                    s32 time;

                    ai->boostPower = 0x10000;
                    ai->boostState = 2;
                    time = ai->boostBase + (ai->boostExtra * (PLACE(RACER_INFO(obj)->index) * 0x2492) >> 16);
                    if (ai->boostStart)
                        ai->boostTime = time * 0xCCCC >> 16;
                    else
                        ai->boostTime = time;
                } else {
                    ai->boostPower += 0x3332;
                }
                TRAIL
                break;
            case 2:
                ai->boostTime -= 2;
                if (ai->boostTime <= 0) {
                    ai->boostState = 3;
                    RACER_INFO(obj)->flags &= ~0x1000000;
                }
                TRAIL
                break;
            case 3:
                if (ai->boostPower - 0x1000 <= 0) {
                    ai->boostState = 0;
                    ai->boostPower = 0;
                    RACER_INFO(obj)->flags &= ~RACER_BOOST;
                } else {
                    ai->boostPower -= 0x1000;
                }
                break;
            }
            forward += ai->boostPower * 0x780 >> 16;
        }

        if (bit_get(RACER_INFO(obj)->flags, 7)) {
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
                    ai->speed = ai->slowSpeed;
                    ai->sideSpeed >>= 1;
                    ai->hitStage = 1;
                    ai->verticalSpeed = 0;
                    SFX(70);
                }
            } else {
                s32 yaw, next, sin;

                ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
                ai->nose = 0;
                ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
                AXES(ai->nose);
                obj->speedX = SPEED_X;
                obj->speedY = 0;
                obj->speedZ = SPEED_Z;
                yaw = HIT_YAW(ai);
                next = yaw + 0x1000;
                HIT_YAW(ai) = next;
                sin = (s16)sin_fx((s16)next >> 1);
                obj->speedY = ((sin * sin >> 12) * 2000 >> 12) - obj->y;
                if (yaw < 0 && next >= 0) {
                    ai->hitStage++;
                    if (ai->hitStage == 2) {
                        SFX(70);
                    } else if (ai->hitStage == 3) {
                        SFX(34);
                        obj->speedY = 0;
                        ai->hitStage = 0;
                        ai->nose = 0;
                        RACER_INFO(obj)->flags &= ~RACER_HIT;
                        HIT_YAW(ai) = 0;
                        ai->engineState = 1;
                    }
                }
            }
        } else if (bit_get(RACER_INFO(obj)->flags, 8) == 1) {
            /* hit and spinning: hops over the ground twice */
            s32 pitch, next;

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
            pitch = SPIN_PITCH(ai);
            next = pitch + ai->spinPitchSpeed * 2;
            if (ai->spinBounces == 2 && ((pitch <= 0 && next >= 0) || (pitch >= 0 && next <= 0))) {
                next = 0;
                ai->spinBounces = 0;
                RACER_INFO(obj)->flags &= ~RACER_HIT_SPIN;
            }
            SPIN_PITCH(ai) = next;
        } else {
            /* the nose points at the aim, that is how the plane climbs and dives; the bank follows from the turning */
            ai->bank -= angle_diff_iwram(ai->bank, ai->turnSpeed << 6) >> 5;
            ai->nose -= angle_diff_iwram(ai->nose, ram_atan2(-dy, isqrt(dx * dx + dz * dz))) >> 4;
            ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
            AXES(ai->nose);
            obj->speedX = SPEED_X;
            obj->speedY = SPEED_Y;
            obj->speedZ = SPEED_Z;
            if (obj->y + obj->speedY < ai->minY) {
                if (obj->y > ai->minY)
                    SFX(70);
                obj->speedY = ai->minY - obj->y;
                ai->verticalSpeed = -(ai->verticalSpeed >> 1);
                ai->speed = ai->slowSpeed;
                ai->sideSpeed >>= 1;
            }
        }
        obj->unk50 = forward >> 1;

        if (bit_get(RACER_INFO(obj)->flags, 13) && !bit_get(RACER_INFO(obj)->flags, 8)) {
            if (!wobbling(ai)) {
                wobbling(ai) = 1;
                wobbles(ai)[0] = (s16)rng_b_u16() >> 3;
                wobbles(ai)[3] = (s16)rng_b_u16() >> 3;
                wobbles(ai)[6] = (s16)rng_b_u16() >> 3;
            }
            WOBBLE(&wobbles(ai)[0])
            WOBBLE(&wobbles(ai)[3])
            WOBBLE(&wobbles(ai)[6])
        } else {
            EASE(wobbles(ai)[1], 0, 3);
            EASE(wobbles(ai)[4], 0, 3);
            wobbles(ai)[7] -= wobbles(ai)[7] >> 3;
            wobbles(ai)[7] -= wobbles(ai)[7] >> 30;     /* surely 3 was meant */
        }
        if (bit_get(RACER_INFO(obj)->flags, 21)) {
            if (!ai->offsetsOn) {
                ai->offsetsOn = 1;
                offsets(ai)[0] = (s16)rng_b_u16() >> 2;
                offsets(ai)[2] = (s16)rng_b_u16() >> 2;
                offsets(ai)[4] = (s16)rng_b_u16() >> 2;
            }
            EASE(offsets(ai)[1], offsets(ai)[0], 3);
            EASE(offsets(ai)[3], offsets(ai)[2], 3);
            EASE(offsets(ai)[5], offsets(ai)[4], 3);
        } else {
            EASE(offsets(ai)[1], 0, 3);
            EASE(offsets(ai)[3], 0, 3);
            EASE(offsets(ai)[5], 0, 3);
        }
    } else {
        s32 forward = (ai->topSpeed * ai->speed >> 16) * 2;
        s32 sinH = (s16)sin_fx(ai->heading);
        s32 cosH = (s16)cos_fx(ai->heading);

        obj->speedX = forward * sinH >> 12;
        obj->speedY = 0;
        obj->speedZ = forward * cosH >> 12;
    }

    {
        s32 yaw = (s16)(ai->nose * 8 + HIT_YAW(ai) + wobbles(ai)[4] + offsets(ai)[3]);

        if (yaw > 0x3000)
            obj->yaw = 0x3000;
        else if (yaw < -0x3000)
            obj->yaw = -0x3000;
        else
            obj->yaw = yaw;
    }
    obj->pitch = ai->shownHeading + SPIN_PITCH(ai) + wobbles(ai)[7] + offsets(ai)[5];
    obj->roll = ai->bank + wobbles(ai)[1] + offsets(ai)[1];
    ((struct Pos16 *)&RACER_INFO(obj)->unk54)->x = ai->bank;
    ((struct Pos16 *)&RACER_INFO(obj)->unk54)->y = ai->nose;
    ((struct Pos16 *)&RACER_INFO(obj)->unk54)->z = ai->heading;
    obj->unk84 = obj->x;
    obj->unk88 = obj->y;
    obj->unk8C = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
    RACER_INFO(obj)->flags &= ~(RACER_ON_ROUTE | RACER_AIMED_AT);
    OBJ_TOUCHED(obj) = NULL;

    if ((u32)gGameSetup.phase > 6) {
        const struct AiPathNode *node;

        if (!ai->unk58) {
            if (ai->unk5C != -1) {
                node = &gAiPathNodes[ai->unk5C];
                if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                    ai->unk58 = 1;
                    ai->unk5C = -1;
                }
            }
        } else if (ai->unk60 != -1) {
            node = &gAiPathNodes[ai->unk60];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                ai->unk58 = 0;
                ai->unk60 = -1;
            }
        }
        if (!ai->unk68) {
            if (ai->unk6C != -1) {
                node = &gAiPathNodes[ai->unk6C];
                if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                    ai->unk68 = 1;
                    ai->unk6C = -1;
                }
            }
        } else if (ai->unk70 != -1) {
            node = &gAiPathNodes[ai->unk70];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                ai->unk68 = 0;
                ai->unk70 = -1;
            }
        }
        if (!ai->unk78) {
            if (ai->unk7C != -1) {
                node = &gAiPathNodes[ai->unk7C];
                if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                    ai->unk78 = 1;
                    ai->unk7C = -1;
                }
            }
        } else if (ai->unk80 != -1) {
            node = &gAiPathNodes[ai->unk80];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < 0 && NODE_SIDE(node, obj->x, obj->z) >= 0) {
                ai->unk78 = 0;
                ai->unk80 = -1;
            }
        }
        if (!ai->unk84 && ai->unk88 != -1) {
            node = &gAiPathNodes[ai->unk88];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < -60000 && NODE_SIDE(node, obj->x, obj->z) >= -60000) {
                ai->unk84 = 1;
                ai->unk88 = -1;
            }
        } else if (ai->unk84 && ai->unk8C != -1) {
            node = &gAiPathNodes[ai->unk8C];
            if (NODE_SIDE(node, obj->prevX, obj->prevZ) < -20000 && NODE_SIDE(node, obj->x, obj->z) >= -20000) {
                ai->unk84 = 0;
                ai->unk8C = -1;
            }
        }

        /* when to use the item */
        if ((u16)RACER_INFO(obj)->unk6A == 1 || (u16)RACER_INFO(obj)->unk6A == 9 || (u16)RACER_INFO(obj)->unk6A == 2) {
            if (RACER_INFO(obj)->flags & 0xC00) {
                RACER_INFO(obj)->flags |= 2;
            } else {
                s32 i;

                if (RACER_AT(RACER_INFO(obj)->index) && ai->unk84)
                    RACER_INFO(obj)->flags |= 2;
                /* somebody close behind that flies in the same direction */
                for (i = PLACE(RACER_INFO(obj)->index) + 1; i < gGameSetup.racerCount; i++) {
                    struct Object *other = gRacerObjects[RACER_AT(i)];
                    s32 dx = obj->x - other->x;
                    s32 dz = obj->z - other->z;

                    if ((dx >> 8) * (dx >> 8) + (dz >> 8) * (dz >> 8) <= 1999
                        && ABS_BELOW(obj->pitch - ram_atan2(dx, dz), 0x1000)
                        && ABS_BELOW(obj->pitch - other->pitch, 0x1000))
                        RACER_INFO(obj)->flags |= 2;
                }
                if (bit_get(RACER_INFO(obj)->flags, 1) != 1 && ai->unk58 && obj->y <= 6000 && (rng_b_u16() & 0xFFFF) < 1000)
                    RACER_INFO(obj)->flags |= 2;
            }
        } else if ((u16)RACER_INFO(obj)->unk6A == 8) {
            if (PLACE(RACER_INFO(obj)->index) || ai->unk84)
                RACER_INFO(obj)->flags |= 2;
        } else if ((u16)RACER_INFO(obj)->unk6A == 3 || (u16)RACER_INFO(obj)->unk6A == 10 || (u16)RACER_INFO(obj)->unk6A == 4) {
            if (ai->unk68)
                RACER_INFO(obj)->flags |= 2;
        } else if ((u16)RACER_INFO(obj)->unk6A == 5) {
            if (ai->unk78 && !bit_get(RACER_INFO(obj)->flags, 6) && (rng_b_u16() & 0xFFFF) < 1000)
                RACER_INFO(obj)->flags |= 2;
        } else if ((u16)RACER_INFO(obj)->unk6A == 6) {
            if (PLACE(RACER_INFO(obj)->index) || ai->unk84 || (RACER_INFO(obj)->flags & 0xC00))
                RACER_INFO(obj)->flags |= 2;
        } else if ((u16)RACER_INFO(obj)->unk6A == 7) {
            RACER_INFO(obj)->flags |= 2;
        }
    }
    weaponManager(obj);
    if (bit_get(RACER_INFO(obj)->flags, 12) == 1) {
        if ((s16)(RACER_INFO(obj)->invincibleTimer - 2) > 0) {
            RACER_INFO(obj)->invincibleTimer -= 2;
            racer_pal_pulse_update(obj);
        } else {
            RACER_INFO(obj)->invincibleTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_INVINCIBLE;
            ai->engineState = 1;
            racer_pal_pulse_end(obj);
        }
    }
    if (bit_get(RACER_INFO(obj)->flags, 13)) {
        if ((s16)(RACER_INFO(obj)->wobbleTimer - 2) > 0) {
            RACER_INFO(obj)->wobbleTimer -= 2;
        } else {
            RACER_INFO(obj)->wobbleTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_WOBBLE;
            wobbling(ai) = 0;
            ai->engineState = 1;
        }
    }
    if (bit_get(RACER_INFO(obj)->flags, 21) == 1) {
        if ((s16)(RACER_INFO(obj)->unk68 - 2) > 0) {
            RACER_INFO(obj)->unk68 -= 2;
        } else {
            RACER_INFO(obj)->unk68 = 0;
            RACER_INFO(obj)->flags &= ~RACER_FLASH;
            ai->offsetsOn = 0;
        }
    }
    if (bit_get(RACER_INFO(obj)->flags, 20) == 1)
        racer_flash_update(obj);
    if ((u32)gGameSetup.phase > 6)
        comp_engine_sound(obj, ai);
    RACER_INFO(obj)->isAudible = 0;
    if (RACER_INFO(obj)->isGhost)
        racer_pal_pulse_update(obj);
}
