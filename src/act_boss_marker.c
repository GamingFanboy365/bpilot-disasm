/* The two markers of the health bars, and the helpers of the boss's flight */
#include "gba.h"
#include "game.h"
#include "boss.h"

extern void racer_flash_palette(struct Object *obj);

/* Object.data */
struct BossMarker {
    /* 00 */ s32 sprite;
    /* 04 */ s32 ready;
    /* 08 */ s32 unk8;
    /* 0C */ s32 visible;
    /* 10 */ s32 wasVisible;
};
#define MARKER(obj) ((struct BossMarker *)(obj)->data)

void init_boss_marker(struct Object *obj)
{
    obj->flags = 1;
    MARKER(obj)->visible = 1;
    MARKER(obj)->wasVisible = 1;
}

void act_boss_marker(struct Object *obj)
{
    if (!MARKER(obj)->ready) {
        obj_setup_sprite(obj, MARKER(obj)->sprite, SETUP_PALETTE | SETUP_ANIM);
        gSprites[obj->sprite].scale = 0x40;
        MARKER(obj)->ready = 1;
    }
    if (MARKER(obj)->visible != MARKER(obj)->wasVisible) {
        if (!MARKER(obj)->visible)
            obj_remove_draw(obj);
        else
            obj_add_draw(obj);
        MARKER(obj)->wasVisible = MARKER(obj)->visible;
    }
}

void react_boss_marker(struct Object *obj, struct Object *other)
{
}

/* The path of the course for the boss */
void ai_boss_init_1(void)
{
    const u16 *path;
    u16 zero;

    if (gGameSetup.variant == 1)
        path = gLevelHeaders[gGameSetup.level].aiPaths[1];
    else
        path = gLevelHeaders[gGameSetup.level].aiPaths[0];
    gCompBossPathHeader = path[0];
    gCompBossPathCount = path[1];
    path += 2;
    gCompBossPathNodes = (const struct AiPathNode *)path;
    gCompBossPathLinks = (const struct AiPathLink *)(gCompBossPathNodes + gCompBossPathCount);
    zero = 0;
    CpuSet(&zero, &gBossAi, sizeof(gBossAi) / 2 | CPU_FILL);
}

void boss_get_pos(s32 *x, s32 *z)
{
    *x = gBossAi.x;
    *z = gBossAi.z;
}

/* Keeps the champion about 0x3800 from the player: ahead it speeds up when the player is near, behind when far */
void boss_monitor_set_speed(struct Object *obj, s32 distance)
{
    struct BossAi *ai = &gBossAi;

    if (RACER_INFO(obj)->state == 3)
        ai->weave = (0x3800 - distance) >> 3;
    else if (RACER_INFO(obj)->state == 1)
        ai->weave = (distance - 0x3800) >> 3;
    else
        ai->weave = 0;
}

/* Follow a random link of the node, by weight */
s32 boss_choose_next_node(struct Object *obj, struct BossAi *ai, s32 node)
{
    const struct AiPathNode *from = &gCompBossPathNodes[node];
    s32 first = from->firstLink;
    s32 count = from->linkCount;
    s32 next = gCompBossPathLinks[first].node;

    if (count > 1) {
        s32 total = 0;
        s32 i, scale, value;

        for (i = 0; i < count; i++)
            total += gCompBossPathLinks[first + i].weight;
        scale = sdiv(0x10000, total);
        value = rng_b_u16();
        total = 0;
        for (i = 0; i < count; i++) {
            total += gCompBossPathLinks[first + i].weight * scale;
            if (value < total) {
                next = gCompBossPathLinks[first + i].node;
                i = count;
            }
        }
    }
    return next;
}

s32 boss_node_height(struct Object *obj, struct BossAi *ai, const struct AiPathNode *node)
{
    return node->y << 8;
}

/* Forward along its heading; weave keeps the distance to the player */
void boss_weave(struct Object *obj, struct BossAi *ai)
{
    s32 d = (ai->speed * 0x5C8 >> 16) * 2 + ai->weave;
    s32 angle = (s16)ai->heading;
    s32 cos = (s16)cos_fx(angle);
    s32 sin = (s16)sin_fx(angle);

    ai->x += sin * d >> 12;
    ai->z += cos * d >> 12;
}

/* A pellet */
void boss_on_hit(struct Object *obj, struct Object *other)
{
    s32 i, damage;

#ifdef VERSION_PROTO
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 127, 0x10000, 2, 4, 0);
#else
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 63, 0x10000, 2, 4, 0);
#endif
    if (RACER_INFO(obj)->flags & RACER_INVINCIBLE)
        return;
    racer_flash_palette(obj);
    if (RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_WOBBLE | RACER_BEATEN))
        return;
    RACER_INFO(obj)->flags |= RACER_SHAKE;
    RACER_INFO(obj)->hitShakeTimer = 20;
    gBossAi.hitTimer = 0;
    i = 0;
    switch (gGameSetup.course - 0x20) {
    case 0:
        i = 0;
        break;
    case 1:
        i = 1;
        break;
    case 2:
        i = 2;
        break;
    case 3:
        i = 3;
        break;
    case 4:
        i = 4;
        break;
    case 5:
        i = 5;
        break;
    case 6:
        i = 6;
        break;
    case 7:
        i = 7;
        break;
    }
    damage = gBossDamageFactor[i] * 0xCCC >> 12;
    BOSS_HEALTH(obj) -= damage;
    if (BOSS_HEALTH(obj) <= 0) {
        RACER_INFO(obj)->flags |= RACER_BEATEN;
        gBossAi.spinSpeed = 0;
        gBossAi.hitSpeed = 0;
        gBossAi.spin = 0;
        gBossAi.climb = 0;
        gBossAi.engineState = 7;
    }
}

s32 boss_engine_vol_cb(struct Object *obj)
{
    s32 volume = gBossAi.speed * gBossAi.maxVolume >> 16;

    if (gBossAi.maxVolume < volume)
        volume = gBossAi.maxVolume;
    gBossAi.engineVolume -= (gBossAi.engineVolume - volume) >> 3;
    return (0x10000 - BOSS_DISTANCE(obj)) * gBossAi.engineVolume >> 16;
}

s32 boss_engine_pitch2_cb(struct Object *obj)
{
    struct BossAi *ai = &gBossAi;
    s32 speed = ai->speed >> 4;
    s32 power = ((speed * speed >> 12) * speed >> 12) * speed >> 8;
    s32 drag = ai->climb << 8;
    s32 turn = absolute(ai->bank);
    s32 bend = ai->shakePitch + ai->shakeYaw + ai->shakeRoll;
    s32 pitch = power - drag - turn + 0xA000;
    struct Object *listener;

    ai->enginePitch -= (ai->enginePitch - pitch) >> 3;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        listener = gCamera;
    else
        listener = gRacerObjects[gLocalPlayerIndex];
    return sfx_doppler(listener, obj, ai->enginePitch + bend);
}
