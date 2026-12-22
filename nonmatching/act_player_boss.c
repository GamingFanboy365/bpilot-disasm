/* act_player_boss (usa 0x080180E8, 8360 bytes): complete draft, NOT matching.
   Tested with test/player_boss.py: no difference from the ROM on random states.
   Frame, stack slots from 0x34 on, boss_climb and boss_spin have the shape of the ROM.
   Still open: six values that the compiler shares (gcse) get other slots (ROM: &obj->data 0x14,
   pad->steer 0x18, sprite angles 0x1c, -accel of bank, nose and turn 0x20, 0x24, 0x28). It makes
   them in the order of its hash table, whose size comes from the number of instructions at that
   point (717 buckets now, the order of the ROM needs 683-693 or 737-745). Scratch registers and,
   through merged tails, the order of the cold blocks follow from this. */
/* The plane of a player who flies as the boss */
#include "object.h"
#include "racer.h"
#include "weapon.h"
#include "boss.h"
#ifndef PB_H
#define PB_H
struct Pb {
    /* 000 */ s32 bank;
    /* 004 */ s32 nose;
    /* 008 */ s32 heading;
    /* 00C */ s32 turn;
    /* 010 */ s32 speed;
    /* 014 */ s32 climb;
    /* 018 */ s32 unk18;
    /* 01C */ s32 pathSpeed;
    /* 020 */ s32 pathTime;     /* 0..0xFFF between two nodes */
    /* 024 */ s32 node;
    /* 028 */ s32 pathX[4];     /* the last four nodes, a ring */
    /* 038 */ s32 pathY[4];
    /* 048 */ s32 pathZ[4];
    /* 058 */ s32 pathFirst;
    /* 05C */ s32 x;
    /* 060 */ s32 y;
    /* 064 */ s32 z;
    /* 068 */ s32 pathPosX;
    /* 06C */ s32 pathPosY;
    /* 070 */ s32 pathPosZ;
    /* 074 */ s32 side;
    /* 078 */ s32 unk78;
    /* 07C */ s32 bankSpeed;
    /* 080 */ s32 bankPos;
    /* 084 */ s32 swings;
    /* 088 */ s32 bankTarget;
    /* 08C */ s32 swing;
    /* 090 */ s32 bankFactor;
    /* 094 */ s32 turnSpeed;
    /* 098 */ s32 turnPos;
    /* 09C */ s32 unk9C;
    /* 0A0 */ s32 turnTarget;
    /* 0A4 */ s32 noseSpeed;
    /* 0A8 */ s32 nosePos;
    /* 0AC */ s32 unkAC[2];
    /* 0B4 */ s32 steer;
    /* 0B8 */ s32 atSide;
    /* 0BC */ s32 unkBC;
    /* 0C0 */ s32 maxY;
    /* 0C4 */ s32 minY;
    /* 0C8 */ s32 rolling;
    /* 0CC */ s32 rollAccel;
    /* 0D0 */ s32 rollSpeed;
    /* 0D4 */ s32 rollSide;
    /* 0D8 */ s32 roll;
    /* 0DC */ s32 hit;
    /* 0E0 */ s32 hitPhase;
    /* 0E4 */ s32 hitNose;
    /* 0E8 */ s32 hitAccel;
    /* 0EC */ s32 hitSpeed;
    /* 0F0 */ s32 passNode;
    /* 0F4 */ s32 viewSpeed;
    /* 0F8 */ s32 view;
    /* 0FC */ s32 dashNose;
    /* 100 */ s32 dashSpeed;
    /* 104 */ s32 dashAccel;
    /* 108 */ s32 dashTimer;
    /* 10C */ s32 dashY;
    /* 110 */ s32 passTimer;
    /* 114 */ s32 passStep;
    /* 118 */ s32 rollSample;
    /* 11C */ s32 engineSample;
    /* 120 */ s32 enginePitch;
    /* 124 */ s32 engineVolume;
    /* 128 */ s32 engineState;
#ifndef VERSION_PROTO
    /* 12C */ s32 fallNose;
    /* 130 */ s32 fallTimer;
    /* 134 */ s32 fallAccel;
    /* 138 */ s32 fallSpeed;
#endif
    /* 13C */ s32 viewTurn;
    /* 140 */ s32 shakeRollTarget;
    /* 144 */ s32 shakeRoll;
    /* 148 */ s32 shakeYawTarget;
    /* 14C */ s32 shakeYaw;
    /* 150 */ s32 shakePitchTarget;
    /* 154 */ s32 shakePitch;
    /* 158 */ s32 hitTimer;
    /* 15C */ s32 climbSpeed;
    /* 160 */ s32 diveSpeed;
    /* 164 */ s32 climbAccel;
    /* 168 */ s32 diveAccel;
    /* 16C */ s32 riseAccel;
    /* 170 */ s32 sinkAccel;
    /* 174 */ s32 atBottom;
    /* 178 */ s32 atTop;
    /* 17C */ s32 sideFactor;
    /* 180 */ s32 turnAccel;
    /* 184 */ s32 levelAccel;
    /* 188 */ s32 climbValues[3];
    /* 194 */ s32 maxVolume;
    /* 198 */ s32 maxRollVolume;
    /* 19C */ s32 markerSide;
    /* 1A0 */ s32 markerNode;
    /* 1A4 */ s32 markerNext;
    /* 1A8 */ s32 markerNew;
    /* 1AC */ s32 markerIndex;
    /* 1B0 */ struct Object *markers[22];
};
#endif

struct BossStep {
    s32 low;
    s32 high;
    s32 value;
};
extern struct Pb gPlayerBossAi;
extern const struct AiPathNode *gBossPathNodes;
extern const struct BossStep gBossPlayerSteps[13];
extern vu32 gRaceFlags;
extern u32 gRaceTicks;
extern const s32 gCharVoices[9][12];
extern u16 gPlayerKeysHeld[4];
extern u16 gPlayerKeysPressed[4];
s32 player_boss_choose_next_node(struct Object *obj, struct Pb *boss, s32 node);
void player_boss_advance(struct Object *obj, struct Pb *boss);
void racer_setup_sprite(struct Object *obj);
void racer_flash_update(struct Object *obj);
s32 weaponbossManager(struct Object *obj);
s32 player_boss_engine_vol_cb(struct Object *obj);
s32 player_boss_engine_pitch2_cb(struct Object *obj);
s32 player_boss_engine_vol2_cb(struct Object *obj);
s32 player_boss_engine_pitch_cb(struct Object *obj);

#define NODE_SIDE(node, x, z) (((x) * (node)->normalX >> 8) + ((z) * (node)->normalZ >> 8) + (node)->distance)

#define CROSSED(obj, node) (NODE_SIDE(node, (obj)->prevX, (obj)->prevZ) < 0 && NODE_SIDE(node, (obj)->x, (obj)->z) >= 0)

#define KEY_A 0
#define KEY_B 1
#define KEY_RIGHT 4
#define KEY_LEFT 5
#define KEY_UP 6
#define KEY_DOWN 7
#define KEY_R 8
#define KEY_L 9

static inline void boss_next_node(struct Object *obj, struct Pb *boss)
{
    s32 node = player_boss_choose_next_node(obj, boss, boss->node);
    const struct AiPathNode *next = &gBossPathNodes[node];

    boss->node = node;
    boss->pathX[boss->pathFirst] = next->x << 8;
    boss->pathY[boss->pathFirst] = next->y << 8;
    boss->pathZ[boss->pathFirst] = next->z << 8;
    boss->pathFirst = (boss->pathFirst + 1) % 4;
    boss->pathTime = 0;
    if (boss->passNode == -1 && ((const u8 *)next)[0x29])
        boss->passNode = node;
}

static inline void boss_turn_to(s32 x, s32 z)
{
    struct Pb *boss = &gPlayerBossAi;
    s32 angle;

    angle = ram_atan2(x - boss->x, z - boss->z);
    boss->heading -= angle_diff_iwram(boss->heading, angle) >> 3;
}

/* A point of the path moves along ahead of the plane, which turns to it */
static inline void boss_follow_path(struct Object *obj, struct Pb *boss)
{
    s32 x0, x1, x2, x3, t, x, z, dx, dz, accel;

    t = boss->pathTime;
    x0 = boss->pathX[boss->pathFirst];
    x1 = boss->pathX[(boss->pathFirst + 1) % 4];
    x2 = boss->pathX[(boss->pathFirst + 2) % 4];
    x3 = boss->pathX[(boss->pathFirst + 3) % 4];
    x = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    x0 = boss->pathZ[boss->pathFirst];
    x1 = boss->pathZ[(boss->pathFirst + 1) % 4];
    x2 = boss->pathZ[(boss->pathFirst + 2) % 4];
    x3 = boss->pathZ[(boss->pathFirst + 3) % 4];
    z = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    dx = (x - obj->x) >> 8;
    dz = (z - obj->z) >> 8;
    accel = (dx * dx >> 8) + (dz * dz >> 8) > 50 ? -0x20 : 0x20;
    if (boss->pathSpeed + boss->pathSpeed + accel * 2 > 0)
        boss->pathTime += boss->pathSpeed + boss->pathSpeed + accel * 2;
    if (boss->pathTime > 0xFFF)
        boss_next_node(obj, boss);
    boss->pathSpeed += accel * 2;
    if (boss->pathSpeed < 0)
        boss->pathSpeed = 0;
    boss_turn_to(x, z);
}

/* State 4: it drops back, lower and then up again, until the other plane has passed */

/* State 2: it overtakes */
static inline void boss_pass(struct Object *obj, struct Pb *boss)
{
    if (boss->passStep > 0) {
        boss->passTimer += 2;
        if (boss->passTimer >= 0x40) {
            boss->passStep = -1;
            boss->passTimer = 0x40;
        }
    } else if (boss->passStep < 0) {
        boss->passTimer -= 2;
        if (boss->passTimer <= 0) {
            RACER_INFO(obj)->state = 3;
            boss->passStep = 0;
            boss->passTimer = 0;
        }
    }
}

/* Ahead of the other plane the view is to the back, so left and right change places */
static inline void boss_read_steer(struct Object *obj, struct Pad *pad)
{
    if (RACER_INFO(obj)->state == 1) {
        if (bit_get(pad->held, KEY_LEFT))
            pad->steer = -0x100;
        else if (bit_get(pad->held, KEY_RIGHT))
            pad->steer = 0x100;
        else
            pad->steer = 0;
    } else if (RACER_INFO(obj)->state == 3) {
        if (bit_get(pad->held, KEY_LEFT))
            pad->steer = 0x100;
        else if (bit_get(pad->held, KEY_RIGHT))
            pad->steer = -0x100;
        else
            pad->steer = 0;
    } else {
        pad->steer = 0;
    }
}

static inline void boss_read_pitch(struct Object *obj, struct Pad *pad)
{
    if (RACER_INFO(obj)->state == 1 || RACER_INFO(obj)->state == 3) {
        if (bit_get(pad->held, KEY_UP))
            pad->pitch = -0x100;
        else if (bit_get(pad->held, KEY_DOWN))
            pad->pitch = 0x100;
        else
            pad->pitch = 0;
    } else {
        pad->pitch = 0;
    }
}

/* L and a direction: a barrel roll */
static inline void boss_start_roll(struct Object *obj, struct Pb *boss, struct Pad *pad)
{
    if (!boss->rolling && bit_get(pad->held, KEY_L) && pad->steer) {
        boss->rollSpeed = 0;
        boss->rolling = 1;
        boss->rollAccel = pad->steer * -0x80 >> 8;
        RACER_INFO(obj)->flags |= RACER_ROLL;
        boss->engineState = 3;
    }
}

/* value of the table for the steering */
#define BOSS_STEP(out)                                                                               \
    out = 0;                                                                                         \
    for (i = 0; i < 13; i++) {                                                                       \
        if (gBossPlayerSteps[i].low <= boss->steer && boss->steer <= gBossPlayerSteps[i].high)       \
            out = gBossPlayerSteps[i].value;                                                         \
    }

/* The steering follows the keys, faster with R */
static inline void boss_move_steer(struct Pb *boss, struct Pad *pad)
{
    s32 target, diff, change;

    target = 0;
    if (pad->steer && !boss->atSide) {
        if (bit_get(pad->held, KEY_R))
            target = pad->steer * -0x18000 >> 8;
        else
            target = pad->steer * -0xFFFF >> 8;
    }
    diff = target - boss->steer;
    if (diff > 0)
        change = (bit_get(pad->held, KEY_R) ? boss->turnAccel * 300 : boss->turnAccel * 200);
    else if (diff < 0)
        change = (bit_get(pad->held, KEY_R) ? boss->turnAccel * -300 : boss->turnAccel * -200);
    else
        change = 0;
    change *= 2;
    if (change) {
        boss->steer += change;
        if (change > 0 && boss->steer > target)
            boss->steer = target;
        else if (change < 0 && boss->steer < target)
            boss->steer = target;
    }
}

/* Towards the target: twice as fast while it still goes the other way */
#define ACCEL(accel, diff, speed, factor)        \
    if (diff < 0 && speed > 0)                   \
        accel = factor * -0x800 >> 8;            \
    else if (diff > 0 && speed < 0)              \
        accel = factor * 0x800 >> 8;             \
    else if (diff > 0)                           \
        accel = factor * 0x400 >> 8;             \
    else if (diff < 0)                           \
        accel = factor * -0x400 >> 8;            \
    else                                         \
        accel = 0;

/* The turn of the plane: speeds up towards its target and brakes before it */
static inline void boss_move_turn(struct Pb *boss, struct Pad *pad)
{
    s32 i, target, diff, accel, next, brake, left, pos;

    if (boss->atSide)
        target = 0;
    else {
        BOSS_STEP(target)
        target = target * 0x3000 >> 10;
    }
    boss->turnTarget = target;
    diff = target - boss->turnPos;
    if (pad->steer == 0) {
        ACCEL(accel, diff, boss->turnSpeed, boss->levelAccel)
    } else {
        ACCEL(accel, diff, boss->turnSpeed, boss->turnAccel)
    }
    pos = boss->turnPos;
    next = pos + (boss->turnSpeed << 1) + (accel << 1);
    if ((boss->turnSpeed > 0 && diff > 0) || (boss->turnSpeed < 0 && diff < 0)) {
        brake = sdiv(-(boss->turnSpeed * boss->turnSpeed), -accel << 1);
        left = target - next;
        if ((boss->turnSpeed > 0 && brake >= left) || (boss->turnSpeed < 0 && brake <= left))
            accel = -accel;
    }
    boss->turnSpeed += accel * 2;
    if (target == 0) {
        if ((pos <= 0 && next >= 0) || (pos >= 0 && next <= 0))
            next = 0;
    }
    boss->turnPos = next;
    boss->turn = next;
}

/* To the side of the path, up to 4000 */
static inline void boss_move_sideways(struct Object *obj, struct Pb *boss)
{
    s32 i, side, step, angle, sin, cos;

    BOSS_STEP(step)
    side = boss->side + ((step << 1) * boss->sideFactor >> 10);
    side += boss->rollSide * 2;
    if (side > 4000) {
        side = 4000;
        boss->side = side;
        boss->atSide = 1;
    } else if (side < -4000) {
        side = -4000;
        boss->side = side;
        boss->atSide = -1;
    } else {
        boss->side = side;
        boss->atSide = 0;
    }
    angle = (s16)boss->heading;
    cos = (s16)cos_fx(angle);
    sin = (s16)sin_fx(angle);
    boss->pathPosX = boss->x + (side * cos >> 12);
    boss->pathPosZ = boss->z - (side * sin >> 12);
}

/* The bank swings around its target a few times */
static inline void boss_move_bank(struct Pb *boss, struct Pad *pad)
{
    s32 i, target, diff, accel, next, brake, left, level, force, pos, speed;

    if (boss->atSide)
        target = 0;
    else {
        BOSS_STEP(target)
        target = target * 0x2800 >> 10;
    }
    if (boss->bankTarget != target) {
        if (pad->steer) {
            if (bit_get(pad->held, KEY_R)) {
                boss->bankFactor = 0x40;
                boss->swings = 3;
                force = 0x100;
            } else {
                boss->bankFactor = 0x40;
                boss->swings = 1;
                force = 0x80;
            }
        } else {
            boss->bankFactor = 0x40;
            boss->swings = 3;
            force = 0x40;
        }
        if (boss->bankTarget < target)
            boss->swing = force * 0x1000 >> 8;
        else if (boss->bankTarget > target)
            boss->swing = force * -0x1000 >> 8;
        else
            boss->swing = 0;
    }
    boss->bankTarget = target;
    level = 0;
    if (target == 0)
        level = 1;
    target += boss->swing;
    diff = target - boss->bankPos;
    if (pad->steer == 0) {
        ACCEL(accel, diff, boss->bankSpeed, boss->levelAccel)
    } else {
        ACCEL(accel, diff, boss->bankSpeed, boss->turnAccel)
    }
    speed = boss->bankSpeed;
    if (boss->swings == 0)
        accel = accel * boss->bankFactor >> 8;
    pos = boss->bankPos;
    next = pos + (speed << 1) + (accel << 1);
    if ((speed > 0 && diff > 0) || (speed < 0 && diff < 0)) {
        brake = sdiv(-(speed * speed), -accel << 1);
        left = target - next;
        if ((speed > 0 && brake >= left) || (speed < 0 && brake <= left))
            accel = -accel;
    }
    if (pos != next && ((pos <= target && target <= next) || (pos >= target && target >= next))) {
        if (boss->swings != 0) {
            if (bit_get(pad->held, KEY_R))
                force = 0xA0;
            else if (pad->steer)
                force = 0x80;
            else
                force = 0x40;
            boss->swing = boss->swing * -force >> 8;
            boss->swings--;
            if (boss->swings == 0 && level)
                boss->swing = 0;
        } else {
            boss->swing = -boss->swing;
        }
    }
    if (target == 0 && boss->swings == 0) {
        boss->bankSpeed = 0;
        boss->bankPos = 0;
    } else {
        boss->bankSpeed = speed + accel * 2;
        boss->bankPos = next;
    }
    boss->bank = boss->bankPos;
}

#define PUFF(part, dx, dy, dz)                                                          \
    part = particle_new_reserved();                                                     \
    if (part) {                                                                         \
        part->x = obj->x + dx;                                                          \
        part->y = obj->y + dy;                                                          \
        part->z = obj->z + dz;                                                          \
        part->vx = (s32)rng_a_u16() >> 9;                                               \
        part->vy = (s32)rng_a_u16() >> 9;                                               \
        part->vz = (s32)rng_a_u16() >> 9;                                               \
        part->life = 40;                                                                \
        part->flags = 0x513;                                                            \
    }

static inline void boss_puff(struct Object *obj)
{
    struct Particle *part;
    s32 dx = obj->speedX >> 2;
    s32 dy = obj->speedY >> 2;
    s32 dz = obj->speedZ >> 2;

    PUFF(part, 0, 0, 0);
    PUFF(part, dx, dy, dz);
}

/* Hit by a boss shot: falls below the ground, comes back up to the lowest height */
static inline s32 boss_spin(struct Object *obj, struct Pb *boss)
{
    s32 speed = boss->hitSpeed;
    s32 accel = boss->hitAccel;
    s32 move = (accel + speed) * 2;
    s32 angle = speed * -50;
    s32 y;

    if (angle > 0x3000)
        angle = 0x3000;
    boss->hitNose -= angle_diff_iwram(boss->hitNose, angle) >> 2;
    boss->hitNose -= angle_diff_iwram(boss->hitNose, angle) >> 2;
    if (boss->hitPhase == 0) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            boss_puff(obj);
        y = obj->y + move;
        if (y <= -2000) {
            boss->hitPhase = 1;
            boss->hitAccel = 10;
            boss->engineState = 7;
        }
    } else if (boss->hitPhase == 1) {
        y = obj->y + move;
        if (speed > 0 && y > -2000)
            boss->hitPhase = 2;
    } else if (boss->hitPhase == 2) {
        s32 low = boss->minY + 500;

        y = obj->y + move;
        if (y >= low || accel == 0) {
            boss->hitPhase = 0;
            boss->hitNose = 0;
            move = obj->y - low;     /* sic, not low - y */
            boss->engineState = 1;
            boss->hit = 0;
            boss->atTop = 0;
            boss->hitAccel = 0;
            boss->hitSpeed = 0;
            boss->atBottom = 1;
            RACER_INFO(obj)->flags &= ~RACER_HIT;
        } else {
            boss->hitAccel = sdiv(-(speed * speed), (low - y) * 2);
        }
    }
    boss->hitSpeed += boss->hitAccel * 2;
    if (boss->hitSpeed < -250)
        boss->hitSpeed = -250;
    return move;
}

/* Up and down, between minY and maxY + 1000 */
static inline s32 boss_climb(struct Object *obj, struct Pb *boss, struct Pad *pad)
{
    s32 kind = 0;
    s32 accel = 0;
    s32 top = boss->maxY + 1000;
    s32 high = boss->maxY + 500;
    s32 bottom = boss->minY;
    s32 low = boss->minY + 500;
    s32 target, speed, diff, next, move, left;

    if (RACER_INFO(obj)->flags & RACER_ON_ROUTE && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_BEATEN)))
        boss->climb = obj->verticalSpeed;
    if (pad->pitch > 0) {
        if (!boss->atTop)
            target = boss->diveSpeed;
        else
            target = 0;
        boss->atBottom = 0;
    } else if (pad->pitch < 0) {
        if (!boss->atBottom)
            target = -boss->diveSpeed;
        else
            target = 0;
        boss->atTop = 0;
    } else {
        target = 0;
    }
    speed = boss->climb;
    diff = target - speed;
    if (speed < 0 && boss->pathPosY <= bottom) {
        speed = 0;
        target = 0;
        boss->climb = 0;
        boss->pathPosY = bottom;
        accel = 0;
        kind = 1;
    }
    if (kind == 0 && speed < 0 && boss->pathPosY <= low) {
        accel = sdiv(-(speed * speed), (bottom - boss->pathPosY) * 2);
        if (diff <= 0) {
            target = 0;
        } else {
            target = boss->diveSpeed;
            accel += boss->diveAccel;
        }
        kind = 4;
    }
    if (kind == 0 && speed >= 0 && boss->pathPosY < low && diff <= 0) {
        target = boss->diveSpeed;
        accel = boss->sinkAccel;
        if (speed > 0) {
            left = low - boss->pathPosY;
            if (sdiv(-(speed * speed), -accel << 1) > left)
                accel = -accel;
        }
        kind = 5;
    }
    if (kind == 0 && speed > 0 && boss->pathPosY >= top) {
        speed = 0;
        boss->climb = 0;
        accel = 0;
        boss->pathPosY = top;
        target = 0;
        kind = 6;
    }
    if (kind == 0 && speed > 0 && boss->pathPosY >= high) {
        accel = sdiv(-(speed * speed), (top - boss->pathPosY) * 2);
        if (diff >= 0) {
            target = 0;
        } else {
            target = -boss->diveSpeed;
            accel -= boss->diveAccel;
        }
        kind = 7;
    }
    if (kind == 0 && speed <= 0 && boss->pathPosY > high && diff >= 0) {
        accel = -boss->sinkAccel;
        target = -boss->diveSpeed;
        if (speed < 0) {
            left = high - boss->pathPosY;
            if (sdiv(-(speed * speed), -accel << 1) < left)
                accel = -accel;
        }
        kind = 8;
    } else if (kind == 0) {
        if (diff > 0) {
            if (pad->pitch)
                accel = boss->diveAccel;
            else
                accel = boss->diveAccel;
        } else if (diff < 0) {
            if (pad->pitch)
                accel = -boss->diveAccel;
            else
                accel = -boss->sinkAccel;
        }
    }
    move = (speed << 1) + (accel << 1);
    if (kind == 5 && boss->pathPosY + move > low)
        boss->atBottom = 1;
    else if (kind == 8 && boss->pathPosY + move > high)
        boss->atTop = 1;
    next = speed + accel * 2;
    if ((speed <= target && target <= next) || (speed >= target && target >= next))
        speed = target;
    else
        speed = next;
    boss->climb = speed;
    obj->verticalSpeed = speed;
    return move * 0xC000 >> 16;
}

/* The nose goes up and down with the keys */
static inline void boss_move_nose(struct Pb *boss, struct Pad *pad)
{
    s32 target = 0;
    s32 diff, accel, pos, next, brake, left;

    if (pad->pitch && !(pad->pitch < 0 && boss->atBottom) && !(pad->pitch > 0 && boss->atTop))
        target = pad->pitch * -0x1800 >> 8;
    diff = target - boss->nosePos;
    if (diff > 0)
        accel = 0x80;
    else if (diff < 0)
        accel = -0x80;
    else
        accel = 0;
    pos = boss->nosePos;
    next = pos + (boss->noseSpeed << 1) + (accel << 1);
    if ((boss->noseSpeed > 0 && diff > 0) || (boss->noseSpeed < 0 && diff < 0)) {
        brake = sdiv(-(boss->noseSpeed * boss->noseSpeed), -accel << 1);
        left = target - next;
        if ((boss->noseSpeed > 0 && brake >= left) || (boss->noseSpeed < 0 && brake <= left))
            accel = -accel;
    }
    boss->noseSpeed += accel * 2;
    if (target == 0) {
        if ((pos <= 0 && next >= 0) || (pos >= 0 && next <= 0))
            next = 0;
    }
    boss->nosePos = next;
    boss->nose = next;
}

/* One turn around its axis, which also carries the plane to the side */
static inline void boss_roll(struct Object *obj, struct Pb *boss)
{
    s32 step, roll, next;

    if (boss->rolling) {
        step = (boss->rollSpeed << 1) + (boss->rollAccel << 1);
        boss->rollSpeed += boss->rollAccel * 2;
        roll = boss->roll;
        next = roll + step;
        if ((step > 0 && roll <= 0x10000 && next >= 0x10000) || (step < 0 && roll >= -0x10000 && next <= -0x10000)) {
            boss->bankFactor = 0x80;
            boss->swings = 3;
            if (boss->rollSpeed > 0)
                boss->swing = boss->rollSpeed * boss->rollSpeed >> 5;
            else
                boss->swing = -(boss->rollSpeed * boss->rollSpeed) >> 5;
            boss->rolling = 0;
            boss->rollSpeed = 0;
            boss->rollAccel = 0;
            next = 0;
            RACER_INFO(obj)->flags &= ~RACER_ROLL;
            boss->engineState = 1;
        } else if (boss->rollAccel > 0 && roll <= 0x8000 && next >= 0x8000) {
            step = 0x10000 - next;
            boss->rollAccel = sdiv(-(boss->rollSpeed * boss->rollSpeed), step * 2);
        } else if (boss->rollAccel < 0 && roll >= -0x8000 && next <= -0x8000) {
            step = -0x10000 - next;
            boss->rollAccel = sdiv(-(boss->rollSpeed * boss->rollSpeed), step * 2);
        }
        boss->roll = next;
        boss->rollSide = boss->rollSpeed * 0x800 >> 16;
    } else if (boss->rollSide) {
        if (boss->rollSide > 0) {
            boss->rollSide -= 16;
            if (boss->rollSide < 0)
                boss->rollSide = 0;
        } else if (boss->rollSide < 0) {
            boss->rollSide += 16;
            if (boss->rollSide > 0)
                boss->rollSide = 0;
        }
    }
}

static inline void boss_shake(struct Object *obj, struct Pb *boss)
{
    if (RACER_INFO(obj)->flags & RACER_SHAKE) {
        if (boss->hitTimer == 0) {
            boss->hitTimer = 1;
            boss->shakeRollTarget = (s16)rng_b_u16() >> 2;
            boss->shakeYawTarget = (s16)rng_b_u16() >> 2;
            boss->shakePitchTarget = (s16)rng_b_u16() >> 2;
        }
        boss->shakeRoll -= (boss->shakeRoll - boss->shakeRollTarget) >> 3;
        boss->shakeYaw -= (boss->shakeYaw - boss->shakeYawTarget) >> 3;
        boss->shakePitch -= (boss->shakePitch - boss->shakePitchTarget) >> 3;
        boss->shakeRoll -= (boss->shakeRoll - boss->shakeRollTarget) >> 3;
        boss->shakeYaw -= (boss->shakeYaw - boss->shakeYawTarget) >> 3;
        boss->shakePitch -= (boss->shakePitch - boss->shakePitchTarget) >> 3;
    } else {
        boss->shakeRoll -= boss->shakeRoll >> 3;
        boss->shakeYaw -= boss->shakeYaw >> 3;
        boss->shakePitch -= boss->shakePitch >> 3;
        boss->shakeRoll -= boss->shakeRoll >> 3;
        boss->shakeYaw -= boss->shakeYaw >> 3;
        boss->shakePitch -= boss->shakePitch >> 3;
    }
}

#ifndef VERSION_PROTO       /* in the prototype a beaten plane does not fall */
static inline void boss_set_nose(s32 *nose, s32 angle)
{
    *nose = angle;
    if (angle > 0x3000)
        *nose = 0x3000;
    else if (angle < -0x3000)
        *nose = -0x3000;
}

/* No energy left: smokes for 80 steps, then falls into the ground */
static inline void boss_fall(struct Object *obj, struct Pb *boss)
{
    s32 y, angle;
    struct Object *smoke;

    if (boss->fallTimer < 80) {
        if (boss->fallTimer == 0)
            gamesfx_play_at(obj->x, obj->y, obj->z, gCharVoices[gGameSetup.character[RACER_INFO(obj)->index]][9], 127, 0x10000, 1, 10, 0);
        boss->fallTimer++;
        if (boss->fallTimer == 80) {
            boss->fallSpeed = 0;
            boss->fallAccel = -1;
        }
    } else {
        y = boss->pathPosY + (boss->fallAccel + boss->fallSpeed) * 2;
        if (y <= -3000) {
            boss->fallAccel = 0;
            boss->fallTimer = 0;
            boss->fallSpeed = 0;
            RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~RACER_BEATEN) | RACER_CRASHED;
        }
        boss->fallSpeed += boss->fallAccel * 2;
        boss->pathPosY = y;
        boss_set_nose(&boss->fallNose, boss->fallSpeed * -100);
        boss->nose -= angle_diff_iwram(boss->nose, boss->fallNose) >> 3;
    }
    if ((gRaceTicks & 3) == 0) {
        smoke = obj_new(0x3E);
        ((s32 *)smoke->data)[2] = RACER_INFO(obj)->index;
        obj_initialise(smoke, 0);
    }
}
#endif

/* The view turns around: 0 behind the plane, 0x8000 in front of it */

static inline void boss_engine_sound(struct Object *obj, struct Pb *boss)
{
    s32 volume;

    if (boss->engineState == 1) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        boss->enginePitch = 0x4000;
        boss->engineVolume = 0x40;
        player_boss_engine_pitch2_cb(obj);
        player_boss_engine_vol_cb(obj);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_boss_engine_vol_cb, player_boss_engine_pitch2_cb, obj, boss->engineSample,
                                                     boss->engineVolume, boss->enginePitch, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            boss->engineState = 2;
    } else if (boss->engineState == 3) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        volume = boss->speed * boss->maxRollVolume >> 16;
        if (volume > boss->maxRollVolume)
            volume = boss->maxRollVolume;
        RACER_INFO(obj)->engineSfx = gamesfx_play(boss->rollSample, volume, 0x20000, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            boss->engineState = 4;
    } else if (boss->engineState == 5) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(NULL, NULL, obj, 4, 127, 0x10000, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            boss->engineState = 6;
    } else if (boss->engineState == 7) {
        gamesfx_release(&RACER_INFO(obj)->engineSfx);
        boss->enginePitch = 0x4000;
        boss->engineVolume = 0x40;
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_boss_engine_vol2_cb, player_boss_engine_pitch_cb, obj, boss->engineSample,
                                                     boss->engineVolume, boss->enginePitch, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            boss->engineState = 8;
    }
}

/* Past the marked node the two planes change places; all the markers of the gates are switched */
static inline void boss_change_places(struct Object *obj, struct Pb *boss)
{
    const struct AiPathNode *node;
    s32 i;

    if (boss->passNode == -1)
        return;
    node = &gBossPathNodes[boss->passNode];
    if (CROSSED(obj, node)) {
        boss->passNode = -1;
        boss->markerSide ^= 1;
        if (RACER_INFO(obj)->state == 3) {
            RACER_INFO(obj)->state = 4;
            boss->dashSpeed = 0x5C8;
            boss->dashAccel = -7;
            boss->dashTimer = 0;
            boss->dashY = 0;
            boss->viewSpeed = -0x400;
            gamesfx_play(0xB3, 127, 0x10000, 2, -1, 0);
        } else if (RACER_INFO(obj)->state == 1) {
            RACER_INFO(obj)->state = 2;
            boss->passTimer = 0;
            boss->passStep = 1;
            boss->viewSpeed = 0x400;
            gamesfx_play(0xB3, 127, 0x10000, 2, -1, 0);
        }
        for (i = 0; i < 22; i++) {
            s32 *marker = boss->markers[i]->data;

            if (marker[3] == 0)
                marker[3] = 1;
            else
                marker[3] = 0;
        }
    }
}

static inline s32 boss_next_gate(struct Object *obj, struct Pb *boss, s32 node)
{
    s32 done = 0;

    while (!done) {
        node = player_boss_choose_next_node(obj, boss, node);
        if (((const u8 *)&gBossPathNodes[node])[0x28])
            done = 1;
    }
    return node;
}

/* Two markers stand at the ends of the next gates; the pair just passed goes to the third gate ahead */

static inline void boss_fly(struct Pb *boss)
{
    s32 step = (boss->speed * 0x5C8 >> 16) * 2;
    s32 angle = (s16)boss->heading;

    boss->x += (s16)sin_fx(angle) * step >> 12;
    boss->z += (s16)cos_fx(angle) * step >> 12;
}

/* States: 0 before the start, 1 behind the other plane, 2 overtakes, 3 ahead, 4 drops back */
void act_player_boss(struct Object *obj)
{
    s32 move, dx;
    s32 player = RACER_INFO(obj)->index;
    struct Pb *boss = &gPlayerBossAi;
    struct Pad *pad = &gPlayerPads[player];

    pad->held = gPlayerKeysHeld[player];
    pad->pressed = gPlayerKeysPressed[player];
    switch (RACER_INFO(obj)->state) {
    case -1:
        racer_setup_sprite(obj);
        boss->engineState = 1;
        RACER_INFO(obj)->state = 0;
        break;
    case 0:
        boss->speed = 0x10000;
        boss_fly(boss);
        boss->pathPosX = boss->x;
        boss->pathPosY = boss->y;
        boss->pathPosZ = boss->z;
        obj->yaw = 0;
        obj->pitch = boss->heading;
        obj->roll = 0;
        ((s16 *)&RACER_INFO(obj)->bankAndNose)[0] = 0;
        ((s16 *)&RACER_INFO(obj)->bankAndNose)[1] = 0;
        RACER_INFO(obj)->flightHeading = boss->heading;
        if (bit_get(gRaceFlags, 1))
            RACER_INFO(obj)->state = 1;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        pad->steer = 0;
        pad->pitch = 0;
        boss_follow_path(obj, boss);
        if (RACER_INFO(obj)->state == 4) {
            {
    s32 accel, step, angle, sin, cos;

    if (boss->dashAccel < 0) {
        boss->dashTimer += 2;
        if (boss->dashTimer >= 0x40) {
            boss->dashAccel = -boss->dashAccel;
            boss->dashTimer = 0x40;
        }
    } else if (boss->dashAccel > 0) {
        boss->dashTimer -= 2;
        if (boss->dashTimer <= 0) {
            RACER_INFO(obj)->state = 1;
            boss->dashSpeed = 0x5C8;
            boss->dashAccel = 0;
            boss->dashTimer = 0;
        }
    }
    accel = boss->dashAccel;
    step = boss->dashSpeed + boss->dashSpeed + accel * 2;
    boss->dashSpeed += accel * 2;
    angle = (s16)boss->heading;
    cos = (s16)cos_fx(angle);
    sin = (s16)sin_fx(angle);
    boss->x += sin * step >> 12;
    boss->z += cos * step >> 12;
    if (accel >= 0) {
        sin = (s16)sin_fx((s16)(boss->dashTimer << 9));
        boss->dashY -= sin * 300 >> 12;
        boss->dashNose = sin * 0x2000 >> 12;
    } else {
        sin = (s16)sin_fx((s16)(boss->dashTimer << 9));
        boss->dashY += sin * 300 >> 12;
        boss->dashNose = sin * -0x2000 >> 12;
    }
}
        } else if (RACER_INFO(obj)->state == 2) {
            boss_pass(obj, boss);
            player_boss_advance(obj, boss);
        } else {
            player_boss_advance(obj, boss);
            boss_read_steer(obj, pad);
            boss_read_pitch(obj, pad);
            boss_start_roll(obj, boss, pad);
        }
        boss_move_steer(boss, pad);
        boss_move_turn(boss, pad);
        boss_move_sideways(obj, boss);
        boss_move_bank(boss, pad);
        if (boss->hit)
            move = boss_spin(obj, boss);
        else
            move = boss_climb(obj, boss, pad);
        gPlayerBossAi.pathPosY += move;
        boss_move_nose(boss, pad);
        boss_roll(obj, boss);
        boss_shake(obj, boss);
#ifndef VERSION_PROTO
        if (RACER_INFO(obj)->flags & RACER_BEATEN)
            boss_fall(obj, boss);
#endif
        break;
    }
    if (!(RACER_INFO(obj)->flags & RACER_ON_ROUTE)) {
        obj->startX = obj->x;
        obj->startY = obj->y;
        obj->startZ = obj->z;
    }
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    obj->x = boss->pathPosX;
    obj->y = boss->pathPosY + boss->dashY;
    obj->z = boss->pathPosZ;
    obj->speedX = obj->x - obj->prevX;
    obj->speedY = obj->y - obj->prevY;
    obj->speedZ = obj->z - obj->prevZ;
    obj_update_sweep_box(obj);
    obj->forwardSpeed = boss->speed * 0x5C8 >> 16;
    obj->yaw = boss->nose + boss->dashNose + boss->hitNose + boss->shakeYaw;
    obj->pitch = boss->heading + boss->turn + boss->shakePitch;
    obj->roll = boss->bank + boss->roll + boss->shakeRoll;
    ((s16 *)&RACER_INFO(obj)->bankAndNose)[0] = 0;
    ((s16 *)&RACER_INFO(obj)->bankAndNose)[1] = 0;
    RACER_INFO(obj)->flightHeading = boss->heading;
    RACER_INFO(obj)->followX = boss->x;
    RACER_INFO(obj)->followY = boss->y;
    RACER_INFO(obj)->followZ = boss->z;
    if (boss->viewSpeed) {
        boss->view += boss->viewSpeed;
        if (boss->viewSpeed < 0 && boss->view <= 0) {
            boss->viewSpeed = 0;
            boss->view = 0;
        } else if (boss->viewSpeed > 0 && boss->view >= 0x8000) {
            boss->viewSpeed = 0;
            boss->view = 0x8000;
        }
    }
    boss->viewTurn -= angle_diff_iwram(boss->viewTurn, boss->turn >> 2) >> 3;
    RACER_INFO(obj)->cameraHeading = boss->viewTurn + (boss->heading + boss->view);
    RACER_INFO(obj)->bobPhase += boss->speed << 12 >> 16;
    RACER_INFO(obj)->bobPhaseY += boss->speed << 11 >> 16;
    dx = (s16)sin_fx((s16)RACER_INFO(obj)->bobPhase) * (boss->speed << 9 >> 16) >> 12;
    ((s16 *)&obj->bob)[0] = dx;
    dx = (s16)sin_fx((s16)RACER_INFO(obj)->bobPhaseY) * (boss->speed << 9 >> 16) >> 12;
    ((s16 *)&obj->bob)[1] = dx;
    if (RACER_INFO(obj)->flags & RACER_INVINCIBLE) {
        if ((s16)(RACER_INFO(obj)->invincibleTimer - 2) <= 0) {
            RACER_INFO(obj)->invincibleTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_INVINCIBLE;
            racer_pal_pulse_end(obj);
        } else {
            RACER_INFO(obj)->invincibleTimer -= 2;
            racer_pal_pulse_update(obj);
        }
    }
    if (RACER_INFO(obj)->flags & RACER_SHAKE) {
        if ((s16)(RACER_INFO(obj)->hitShakeTimer - 2) <= 0) {
            RACER_INFO(obj)->hitShakeTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_SHAKE;
            boss->hitTimer = 0;
        } else {
            RACER_INFO(obj)->hitShakeTimer -= 2;
        }
    }
    if (RACER_INFO(obj)->flags & RACER_FLASH)
        racer_flash_update(obj);
    boss_engine_sound(obj, boss);
    boss_change_places(obj, boss);
    {
    const struct AiPathNode *node = &gBossPathNodes[boss->markerNext];
    struct Object *marker;
    s32 done;

    if (CROSSED(obj, node)) {
        node = &gBossPathNodes[boss->markerNew];
        marker = boss->markers[boss->markerIndex];
        marker->x = node->gateX << 8;
        marker->y = 0;
        marker->z = node->gateZ << 8;
        ((s32 *)marker->data)[2] = boss->markerSide;
        if (((const u8 *)node)[0x2A] == boss->markerSide)
            ((s32 *)marker->data)[3] = 1;
        else
            ((s32 *)marker->data)[3] = 0;
        marker = boss->markers[boss->markerIndex + 1];
        marker->x = (node->gateX + node->gateDX) << 8;
        marker->y = 0;
        marker->z = (node->gateZ + node->gateDZ) << 8;
        ((s32 *)marker->data)[2] = boss->markerSide;
        if (((const u8 *)node)[0x2A] == boss->markerSide)
            ((s32 *)marker->data)[3] = 1;
        else
            ((s32 *)marker->data)[3] = 0;
        done = 0;
        while (!done) {
            boss->markerNode = player_boss_choose_next_node(obj, boss, boss->markerNode);
            node = &gBossPathNodes[boss->markerNode];
            if (((const u8 *)node)[0x28])
                done = 1;
        }
        done = 0;
        while (!done) {
            boss->markerNext = player_boss_choose_next_node(obj, boss, boss->markerNext);
            node = &gBossPathNodes[boss->markerNext];
            if (((const u8 *)node)[0x28])
                done = 1;
        }
        done = 0;
        while (!done) {
            boss->markerNew = player_boss_choose_next_node(obj, boss, boss->markerNew);
            node = &gBossPathNodes[boss->markerNew];
            if (((const u8 *)node)[0x28])
                done = 1;
        }
        boss->markerIndex = (boss->markerIndex + 2) % 22;
    }
}
    switch (RACER_INFO(obj)->state) {
    case 1:
    case 3:
        if ((u16)RACER_INFO(obj)->item == 0 && bit_get(pad->held, KEY_B))
            RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        else if ((u16)RACER_INFO(obj)->item != 0 && bit_get(pad->pressed, KEY_B))
            RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        weaponbossManager(obj);
    case 2:
    case 4:
        if (RACER_INFO(obj)->pellets <= 5) {
            if (RACER_INFO(obj)->pelletTimer == 0) {
                RACER_INFO(obj)->pelletTimer = 30;
            } else {
                RACER_INFO(obj)->pelletTimer -= 2;
                if (RACER_INFO(obj)->pelletTimer <= 0) {
                    RACER_INFO(obj)->pelletTimer = 0;
                    RACER_INFO(obj)->pellets++;
                }
            }
        }
        break;
    }
}
