/* The boss plane flown by a player: path, hits and engine sound */
#include "object.h"
#include "act_player_boss.h"
#include "boss.h"
#include "gba.h"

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
        if (*(const u8 *)&a->unk28) {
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
