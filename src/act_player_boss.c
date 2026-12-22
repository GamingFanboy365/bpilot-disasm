/* The boss plane flown by a player: path, hits and engine sound */
#include "object.h"
#include "act_player_boss.h"

/* Object.data in a battle; struct RacerInfo has the rest */
struct BattlePlaneData {
    /* 00 */ u32 flags;
    /* 04 */ u8 unk4[0x64];
    /* 68 */ s16 flashTimer;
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
            DATA(obj)->flags |= RACER_FLASH;
            DATA(obj)->flashTimer = 20;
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
