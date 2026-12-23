/* The boss plane flown by a player: path, hits and engine sound */
#include "object.h"
#include "act_player_boss.h"
#include "boss.h"
#include "gba.h"
#include "racer.h"
#include "weapon.h"

/* Object.data in a battle; struct RacerInfo has the rest */
struct BattlePlaneData {
    /* 00 */ u32 flags;
    /* 04 */ u8 unk4[0x64];
    /* 68 */ s16 shakeTimer;
    /* 6A */ u8 unk6A[0x1A];
    /* 84 */ s32 energy;
};

#define DATA(obj) ((struct BattlePlaneData *)(obj)->data)

void player_boss_get_pos(s32 *x, s32 *z)
{
    *x = gPlayerBossAi.x;
    *z = gPlayerBossAi.z;
}

/* One of the links of the node, by their weights */
s32 player_boss_choose_next_node(struct Object *obj, struct PlayerBoss *boss, s32 node)
{
    const struct AiPathNode *from = &gBossPathNodes[node];
    s32 first = from->firstLink;
    s32 count = from->linkCount;
    s32 next = gBossPathLinks[first].node;

    if (count > 1) {
        s32 i, scale, choice;
        s32 sum = 0;

        for (i = 0; i < count; i++)
            sum += gBossPathLinks[first + i].weight;
        scale = sdiv(0x10000, sum);
        choice = rng_b_u16();
        sum = 0;
        for (i = 0; i < count; i++) {
            sum += gBossPathLinks[first + i].weight * scale;
            if (choice < sum) {
                next = gBossPathLinks[first + i].node;
                i = count;
            }
        }
    }
    return next;
}

s32 player_boss_node_height(struct Object *obj, struct PlayerBoss *boss, const struct AiPathNode *node)
{
    return node->y << 8;
}

void player_boss_on_hit(struct Object *obj)
{
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 127, 0x10000, 2, 4, 0);
    if (!bit_get(DATA(obj)->flags, 12)) {
        racer_flash_palette(obj);
        if (!(DATA(obj)->flags & 0x04002180)) {
            DATA(obj)->flags |= RACER_SHAKE;
            DATA(obj)->shakeTimer = 20;
            gPlayerBossAi.hitTimer = 0;
            DATA(obj)->energy -= 3276;
#ifndef VERSION_PROTO
            if (DATA(obj)->energy <= 0) {
                DATA(obj)->flags |= 0x04000000;
                gPlayerBossAi.fallAccel = 0;
                gPlayerBossAi.fallSpeed = 0;
                gPlayerBossAi.fallTimer = 0;
                gPlayerBossAi.climb = 0;
                gPlayerBossAi.engineState = 5;
            }
#endif
        }
    }
}

s32 player_boss_engine_vol_cb(struct Object *obj)
{
    struct PlayerBoss *boss = &gPlayerBossAi;
    s32 volume = boss->speed * boss->maxVolume >> 16;

    if (volume > boss->maxVolume)
        volume = boss->maxVolume;
    boss->engineVolume -= (boss->engineVolume - volume) >> 3;
    return boss->engineVolume;
}

s32 player_boss_engine_pitch2_cb(struct Object *obj)
{
    struct PlayerBoss *boss = &gPlayerBossAi;
    s32 speed = boss->speed >> 4;
    s32 cube = (speed * speed >> 12) * speed >> 12;
    s32 thrust = cube * speed >> 8;
    s32 climb = boss->climb << 8;
    s32 turn = absolute(boss->bankPos);
    s32 extra = boss->shakePitch + boss->shakeYaw + boss->shakeRoll;
    s32 pitch;

    pitch = thrust - climb - turn * 2 + 0xA000;
    if (pitch > 0x40000)
        pitch = 0x40000;
    boss->enginePitch -= (boss->enginePitch - pitch) >> 3;
    return boss->enginePitch + extra;
}

s32 player_boss_engine_vol2_cb(struct Object *obj)
{
    struct PlayerBoss *boss = &gPlayerBossAi;
    s32 volume;

    if (boss->hitSpeed > 0)
        volume = boss->hitSpeed * 160 >> 8;
    else
        volume = 160;
    boss->engineVolume -= (boss->engineVolume - volume) >> 3;
    return boss->engineVolume;
}

s32 player_boss_engine_pitch_cb(struct Object *obj)
{
    struct PlayerBoss *boss = &gPlayerBossAi;
    s32 pitch;

    if (boss->hitSpeed > 0)
        pitch = boss->hitSpeed * 0x30000 >> 8;
    else
        pitch = 0x30000;
    boss->enginePitch -= (boss->enginePitch - pitch) >> 3;
    return boss->enginePitch;
}

#ifdef VERSION_PROTO
#define MARKER_SPRITE_1 0x7B
#define MARKER_SPRITE_2 0x7A
#else
#define MARKER_SPRITE_1 0x7C
#define MARKER_SPRITE_2 0x7B
#endif

static inline void marker_set_pos(struct Object *o, s32 x, s32 y, s32 z)
{
    o->x = x;
    o->y = y;
    o->z = z;
}
static inline void marker_set_pos2(struct Object *o, s32 x, s32 z)
{
    o->x = x;
    o->y = 0;
    o->z = z;
}

static inline struct Object *marker_new(const s32 sprite)
{
    struct Object *marker = obj_new(0x34);

    *(s32 *)marker->data = sprite;
    obj_initialise(marker, 3);
    return marker;
}

/* Start of the fight: the first four nodes of the path, the values of the character and the gate markers */
void init_player_boss(struct Object *obj)
{
    struct PlayerBoss *boss = &gPlayerBossAi;
    const struct AiPathNode *a, *b, *c, *d;
    const struct CharInfo *info;
    struct RacerInfo *data;
    struct Object *marker;
    s32 node, i, done;
    s32 index = RACER_INFO(obj)->index;
    u16 zero;

    obj->flags = 1;
    info = racer_init_character(obj);
    node = gBossPathHeader;
    a = &gBossPathNodes[node];
    node = player_boss_choose_next_node(obj, boss, node);
    b = &gBossPathNodes[node];
    node = player_boss_choose_next_node(obj, boss, node);
    c = &gBossPathNodes[node];
    node = player_boss_choose_next_node(obj, boss, node);
    d = &gBossPathNodes[node];
    boss->pathX[0] = a->x << 8;
    boss->pathX[1] = b->x << 8;
    boss->pathX[2] = c->x << 8;
    boss->pathX[3] = d->x << 8;
    boss->pathY[0] = player_boss_node_height(obj, boss, a);
    boss->pathY[1] = player_boss_node_height(obj, boss, b);
    boss->pathY[2] = player_boss_node_height(obj, boss, c);
    boss->pathY[3] = player_boss_node_height(obj, boss, d);
    boss->pathZ[0] = a->z << 8;
    boss->pathZ[1] = b->z << 8;
    boss->pathZ[2] = c->z << 8;
    boss->pathZ[3] = d->z << 8;
    boss->pathFirst = 0;
    boss->node = node;
    boss->passNode = -1;
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    boss->x = obj->x;
    boss->y = obj->y;
    boss->z = obj->z;
    boss->pathPosX = obj->x;
    boss->pathPosY = obj->y;
    boss->pathPosZ = obj->z;
    data = RACER_INFO(obj);
    data->state = -1;
    data->engineSfx = -1;
    boss->engineSample = info->engineSample;
    boss->rollSample = info->rollSample;
    boss->engineState = 0;
    boss->maxVolume = info->maxVolume;
    boss->maxRollVolume = info->maxVolume2;
    obj->pitch = data->heading;
    ((struct BossPlane *)data)->heading2 = data->heading;
    ((struct BossPlane *)data)->x = obj->x;
    ((struct BossPlane *)data)->y = obj->y;
    ((struct BossPlane *)data)->z = obj->z;
    RACER_ITEMS(obj)->pellets = 6;
    BOSS_HEALTH(obj) = 0x10000;
    boss->heading = data->heading;
    boss->sideFactor = info->turnFactor;
    boss->turnAccel = info->turnAccel;
    boss->levelAccel = info->levelAccel;
    boss->climbValues[0] = info->climbSpeed;
    boss->climbValues[1] = info->climbAccel;
    boss->climbValues[2] = info->riseAccel;
    boss->maxY = info->maxY;
    boss->minY = info->minY;
    boss->climbSpeed = info->climbSpeed;
    boss->diveSpeed = info->diveSpeed;
    boss->climbAccel = info->climbAccel;
    boss->diveAccel = info->diveAccel;
    boss->riseAccel = info->riseAccel;
    boss->sinkAccel = info->sinkAccel;
    zero = 0;
    CpuSet(&zero, &gPlayerPads[index], CPU_FILL | sizeof(struct Pad) / 2);

    /* the markers at both ends of the next eleven gates */
    i = 0;
    node = gBossPathHeader;
    done = 0;
    do {
        node = player_boss_choose_next_node(obj, boss, node);
        a = &gBossPathNodes[node];
        if (*(const u8 *)&a->marker) {
            if (i == 0)
                boss->markerNode = node;
            else if (i == 10)
                boss->markerNext = node;
            else if (i == 20)
                boss->markerNew = node;
            marker = marker_new(MARKER_SPRITE_1);
            marker->x = a->gateX << 8;
            marker->y = 0;
            marker->z = a->gateZ << 8;
            boss->markers[i] = marker;
            marker = marker_new(MARKER_SPRITE_2);
            marker->x = (a->gateX + a->gateDX) << 8;
            marker->y = 0;
            marker->z = (a->gateZ + a->gateDZ) << 8;
            boss->markers[i + 1] = marker;
            i += 2;
            if (i > 21)
                done = 1;
        }
    } while (!done);
    boss->markerIndex = 0;
}

/* as boss_glide in src/act_comp_boss.c */
static inline void glide(struct PlayerBoss *boss, s32 heading, s32 step)
{
    s32 cos, sin;

    step = step * 1480 >> 16;
    cos = (s16)cos_fx((s16)heading);
    sin = (s16)sin_fx((s16)heading);
    boss->x += sin * step >> 12;
    boss->z += cos * step >> 12;
}

/* The usual step of the game, position + speed * 2 + acceleration * 2, with an acceleration of 0 */
void player_boss_advance(struct Object *obj, struct PlayerBoss *boss)
{
    s32 accel = 0;
    s32 step = boss->speed * 2 + accel * 2;

    boss->speed += accel * 2;
    glide(boss, boss->heading, step);
}

/* The plane of a player who flies as the boss */
struct BossStep {
    s32 low;
    s32 high;
    s32 value;
};
extern const struct BossStep gBossPlayerSteps[13];
extern vu32 gRaceFlags;
extern u32 gRaceTicks;
extern const s32 gCharVoices[9][12];
extern u16 gPlayerKeysHeld[4];
extern u16 gPlayerKeysPressed[4];
s32 player_boss_choose_next_node(struct Object *obj, struct PlayerBoss *boss, s32 node);
void player_boss_advance(struct Object *obj, struct PlayerBoss *boss);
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

static inline void boss_next_node(struct Object *obj, struct PlayerBoss *boss)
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

/* A point of the path moves along ahead of the plane, which turns to it */
static inline void boss_follow_path(struct Object *obj, struct PlayerBoss *boss)
{
    s32 x0, x1, x3, x2, t, x, z, dx, dz, accel, angle;
    struct PlayerBoss *ai = &gPlayerBossAi;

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
    angle = ram_atan2(x - ai->x, z - ai->z);
    ai->heading -= angle_diff_iwram(ai->heading, angle) >> 3;
}

/* State 2: it overtakes */
static inline void boss_pass(struct Object *obj, struct PlayerBoss *boss)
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
static inline void boss_start_roll(struct Object *obj, struct PlayerBoss *boss, struct Pad *pad)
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
static inline void boss_move_steer(struct PlayerBoss *boss, struct Pad *pad)
{
    s32 target, change;

    target = 0;
    if (pad->steer && !boss->atSide) {
        if (bit_get(pad->held, KEY_R))
            target = pad->steer * -0x18000 >> 8;
        else
            target = pad->steer * -0xFFFF >> 8;
    }
    change = target - boss->steer;
    if (change > 0)
        change = (bit_get(pad->held, KEY_R) ? boss->turnAccel * 300 : boss->turnAccel * 200);
    else if (change < 0)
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
static inline void boss_move_turn(struct PlayerBoss *boss, struct Pad *pad)
{
    s32 i, target, diff, accel, next, brake, pos;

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
        diff = target - next;
        if ((boss->turnSpeed > 0 && brake >= diff) || (boss->turnSpeed < 0 && brake <= diff))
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
static inline void boss_move_sideways(struct Object *obj, struct PlayerBoss *boss)
{
    s32 i, side, step, angle, sin, cos;

    BOSS_STEP(step)
    step <<= 1;
    side = boss->side + (boss->sideFactor * step >> 10);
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
static inline void boss_move_bank(struct PlayerBoss *boss, struct Pad *pad)
{
    s32 i, target, diff, accel, next, brake, level, force, pos, speed;

    if (boss->atSide)
        target = 0;
    else {
        BOSS_STEP(target)
        target = target * 0x2800 >> 10;
    }
    if (boss->bankTarget != target) {
        if (pad->steer && bit_get(pad->held, KEY_R)) {
            boss->bankFactor = 0x40;
            boss->swings = 3;
            force = 0x100;
        } else if (pad->steer && !bit_get(pad->held, KEY_R)) {
            boss->bankFactor = 0x40;
            boss->swings = 1;
            force = 0x80;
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
    next = boss->bankPos + (speed << 1) + (accel << 1);
    if ((speed > 0 && diff > 0) || (speed < 0 && diff < 0)) {
        brake = sdiv(-(speed * speed), -accel << 1);
        diff = target - next;
        if ((speed > 0 && brake >= diff) || (speed < 0 && brake <= diff))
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
        boss->bankSpeed += accel * 2;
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

/* Hit by a boss shot: falls below the ground, comes back up to the lowest height */
static inline s32 boss_spin(struct Object *obj, struct PlayerBoss *boss)
{
    s32 speed = boss->hitSpeed;
    s32 accel = boss->hitAccel;
    s32 move = (accel + speed) * 2;
    s32 angle = speed * -50;
    s32 y, dx, dy, dz;
    struct Particle *part;

    if (angle > 0x3000)
        angle = 0x3000;
    boss->hitNose -= angle_diff_iwram(boss->hitNose, angle) >> 2;
    boss->hitNose -= angle_diff_iwram(boss->hitNose, angle) >> 2;
    if (boss->hitPhase == 0) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
            dx = obj->speedX >> 2;
            dy = obj->speedY >> 2;
            dz = obj->speedZ >> 2;
            PUFF(part, 0, 0, 0)
            PUFF(part, dx, dy, dz)
        }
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
            boss->hitPhase = 0;     /* again */
            boss->hit = 0;
            boss->engineState = 1;
            boss->hitSpeed = 0;
            boss->hitAccel = 0;
            boss->atTop = 0;
            boss->atBottom = 1;
            RACER_INFO(obj)->flags &= ~RACER_HIT;
        } else {
            dy = low - y;
            boss->hitAccel = sdiv(-(speed * speed), dy << 1);
        }
    }
    boss->hitSpeed += boss->hitAccel * 2;
    if (boss->hitSpeed < -250)
        boss->hitSpeed = -250;
    return move;
}

/* Up and down, between minY and maxY + 1000 */
static inline s32 boss_climb(struct Object *obj, struct PlayerBoss *boss, struct Pad *pad)
{
    s32 kind, accel;
    s32 top = boss->maxY + 1000;
    s32 high = boss->maxY + 500;
    s32 bottom = boss->minY;
    s32 low = boss->minY + 500;
    s32 target, speed, diff, next, move, left;

    accel = 0;
    kind = 0;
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
        target = 0;
        speed = 0;
        boss->climb = 0;
        boss->pathPosY = bottom;
        accel = 0;
        kind = 1;
    }
    if (kind == 0 && speed < 0 && boss->pathPosY <= low) {
        left = bottom - boss->pathPosY;
        accel = sdiv(-(speed * speed), left << 1);
        if (diff > 0) {
            target = boss->diveSpeed;
            accel += boss->diveAccel;
        } else {
            target = 0;
        }
        kind = 4;
    }
    if (kind == 0 && speed >= 0 && boss->pathPosY < low && diff <= 0) {
        accel = boss->sinkAccel;
        target = boss->diveSpeed;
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
        left = top - boss->pathPosY;
        accel = sdiv(-(speed * speed), left << 1);
        if (diff < 0) {
            target = -boss->diveSpeed;
            accel -= boss->diveAccel;
        } else {
            target = 0;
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
    next = speed;
    next += accel * 2;
    if ((speed <= target && target <= next) || (speed >= target && target >= next))
        speed = target;
    else
        speed = next;
    boss->climb = speed;
    obj->verticalSpeed = speed;
    return move * 0xC000 >> 16;
}

/* Up and down: falls after a hit, else follows the keys */
static inline void boss_move_up_down(struct Object *obj, struct PlayerBoss *boss, struct Pad *pad)
{
    s32 move;

    if (boss->hit)
        move = boss_spin(obj, boss);
    else
        move = boss_climb(obj, boss, pad);
    boss->pathPosY += move;
}

/* The nose goes up and down with the keys */
static inline void boss_move_nose(struct PlayerBoss *boss, struct Pad *pad)
{
    s32 target = 0;
    s32 diff, accel, pos, next, brake;

    if (pad->pitch) {
        if (pad->pitch < 0 && boss->atBottom)
            target = 0;
        else if (pad->pitch > 0 && boss->atTop)
            target = 0;
        else
            target = pad->pitch * -0x1800 >> 8;
    }
    diff = target - boss->nosePos;
    if (diff > 0)
        accel = 0x80;
    else if (diff < 0)
        accel = -0x80;
    else
        accel = 0;
    pos = boss->nosePos;
    next = boss->nosePos + (boss->noseSpeed << 1) + (accel << 1);
    if ((boss->noseSpeed > 0 && diff > 0) || (boss->noseSpeed < 0 && diff < 0)) {
        brake = sdiv(-(boss->noseSpeed * boss->noseSpeed), -accel << 1);
        diff = target - next;
        if ((boss->noseSpeed > 0 && brake >= diff) || (boss->noseSpeed < 0 && brake <= diff))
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
static inline void boss_roll(struct Object *obj, struct PlayerBoss *boss)
{
    s32 step, next, roll, left;

    if (boss->rolling) {
        step = (boss->rollSpeed << 1) + (boss->rollAccel << 1);
        boss->rollSpeed += boss->rollAccel * 2;
        roll = boss->roll;
        next = roll + step;
        if ((step > 0 && 0x10000 >= roll && next >= 0x10000) || (step < 0 && roll >= -0x10000 && next <= -0x10000)) {
            boss->bankFactor = 0x80;
            boss->swings = 3;
            if (boss->rollSpeed > 0)
                boss->swing = boss->rollSpeed * boss->rollSpeed >> 5;
            else
                boss->swing = -(boss->rollSpeed * boss->rollSpeed) >> 5;
            next = 0;
            boss->rollSpeed = 0;
            boss->rolling = 0;
            boss->rollAccel = 0;
            RACER_INFO(obj)->flags &= ~RACER_ROLL;
            boss->engineState = 1;
        } else if (boss->rollAccel > 0 && roll <= 0x8000 && next >= 0x8000) {
            left = 0x10000 - next;
            boss->rollAccel = sdiv(-(boss->rollSpeed * boss->rollSpeed), left << 1);
        } else if (boss->rollAccel < 0 && roll >= -0x8000 && next <= -0x8000) {
            left = -0x10000 - next;
            boss->rollAccel = sdiv(-(boss->rollSpeed * boss->rollSpeed), left << 1);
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

static inline void boss_shake(struct Object *obj, struct PlayerBoss *boss)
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
static inline void boss_fall(struct Object *obj, struct PlayerBoss *boss)
{
    s32 y, angle, speed;
    s32 *nose;
    struct Object *smoke;

    if (RACER_INFO(obj)->flags & RACER_BEATEN) {
        if (boss->fallTimer < 80) {
            if (boss->fallTimer == 0)
                gamesfx_play_at(obj->x, obj->y, obj->z, gCharVoices[gGameSetup.character[RACER_INFO(obj)->index]][9], 127, 0x10000, 1, 10, 0);
            boss->fallTimer++;
            if (boss->fallTimer == 80) {
                boss->fallSpeed = 0;
                boss->fallAccel = -1;
            }
        } else {
            speed = boss->fallSpeed;
            y = boss->pathPosY + (boss->fallAccel + speed) * 2;
            if (y <= -3000) {
                boss->fallSpeed = 0;
                boss->fallAccel = 0;
                boss->fallTimer = 0;
                RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~RACER_BEATEN) | RACER_CRASHED;
            }
            boss->fallSpeed += boss->fallAccel * 2;
            boss->pathPosY = y;
            nose = &boss->fallNose;
            angle = boss->fallSpeed * -100;
            if (angle > 0x3000)
                *nose = 0x3000;
            else if (angle < -0x3000)
                *nose = -0x3000;
            else
                *nose = angle;
            boss->nose -= angle_diff_iwram(boss->nose, boss->fallNose) >> 3;
        }
        if ((gRaceTicks & 3) == 0) {
            smoke = obj_new(0x3E);
            ((s32 *)smoke->data)[2] = RACER_INFO(obj)->index;
            obj_initialise(smoke, 0);
        }
    }
}
#endif

static inline void boss_engine_sound(struct Object *obj, struct PlayerBoss *boss)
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

static inline void boss_fly(struct PlayerBoss *boss)
{
    s32 step = (boss->speed * 0x5C8 >> 16) * 2;
    s32 angle = (s16)boss->heading;

    boss->x += (s16)sin_fx(angle) * step >> 12;
    boss->z += (s16)cos_fx(angle) * step >> 12;
}

/* States: 0 before the start, 1 behind the other plane, 2 overtakes, 3 ahead, 4 drops back */
void act_player_boss(struct Object *obj)
{
    s32 size, bobX, bobY, i, done;
    const struct AiPathNode *node;
    struct Object *marker;
    s32 player = RACER_INFO(obj)->index;
    struct PlayerBoss *boss = &gPlayerBossAi;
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
            /* it drops back, lower and then up again, until the other plane has passed */
            s32 step, angle, sin, cos, height;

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
            step = boss->dashSpeed + boss->dashSpeed + boss->dashAccel * 2;
            boss->dashSpeed += boss->dashAccel * 2;
            angle = (s16)boss->heading;
            cos = (s16)cos_fx(angle);
            sin = (s16)sin_fx(angle);
            boss->x += sin * step >> 12;
            boss->z += cos * step >> 12;
            if (boss->dashAccel < 0) {
                sin = (s16)sin_fx((s16)(boss->dashTimer << 9));
                height = sin * 300 >> 12;
                boss->dashY += height;
                boss->dashNose = sin * -0x2000 >> 12;
            } else {
                sin = (s16)sin_fx((s16)(boss->dashTimer << 9));
                height = sin * 300 >> 12;
                boss->dashY -= height;
                boss->dashNose = sin * 0x2000 >> 12;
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
        boss_move_up_down(obj, boss, pad);
        boss_move_nose(boss, pad);
        boss_roll(obj, boss);
        boss_shake(obj, boss);
#ifndef VERSION_PROTO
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
    /* The view turns around: 0 behind the plane, 0x8000 in front of it */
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
    size = boss->speed << 9 >> 16;
    bobX = size * (s16)sin_fx((s16)RACER_INFO(obj)->bobPhase) >> 12;
    ((s16 *)&obj->bob)[0] = bobX;
    size = boss->speed << 9 >> 16;
    bobY = size * (s16)sin_fx((s16)RACER_INFO(obj)->bobPhaseY) >> 12;
    ((s16 *)&obj->bob)[1] = bobY;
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
    /* Past the marked node the two planes change places; all the markers of the gates are switched */
    if (boss->passNode != -1 && (node = &gBossPathNodes[boss->passNode], CROSSED(obj, node))) {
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
            marker = boss->markers[i];
            if (((s32 *)marker->data)[3] == 0)
                ((s32 *)marker->data)[3] = 1;
            else
                ((s32 *)marker->data)[3] = 0;
        }
    }
    /* Two markers stand at the ends of the next gates; the pair just passed goes to the third gate ahead */
    node = &gBossPathNodes[boss->markerNext];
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
