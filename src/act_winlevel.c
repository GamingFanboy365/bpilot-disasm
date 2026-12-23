/* Smoke of a damaged boss, and the flight paths of the boss */
#include "object.h"
#include "gba.h"
#include "act_player_boss.h"

struct BossSmokeData {
    /* 00 */ s32 unk0;
    /* 04 */ s32 timer;
    /* 08 */ s32 racer;
};

extern s32 rand(s32 limit);

void init_winlevel(struct Object *obj)
{
}

void act_winlevel(struct Object *obj)
{
}

void init_boss_smoke(struct Object *obj)
{
    struct Object *racer;
    s32 angle, sine, cosine, dx, dz;

    obj->flags = 1;
    obj_setup_sprite(obj, 0xB1, SETUP_OWN_ANIM | SETUP_ANIM | SETUP_PALETTE);
    gSprites[obj->sprite].scale = 30;
    racer = gRacerObjects[((struct BossSmokeData *)obj->data)->racer];
    angle = racer->pitch;
    cosine = (s16)cos_fx(angle);
    sine = (s16)sin_fx(angle);
    dx = sine * 600 >> 12;
    dz = cosine * 600 >> 12;
    obj->x = racer->x - dx;
    obj->y = racer->y;
    obj->z = racer->z - dz;
    obj->speedX = racer->speedX + ((s32)rng_a_u16() >> 9);
    obj->speedY = racer->speedY + ((s32)rng_a_u16() >> 9);
    obj->speedZ = racer->speedZ + ((s32)rng_a_u16() >> 9);
    ((struct BossSmokeData *)obj->data)->timer = 120;
}

void act_boss_smoke(struct Object *obj)
{
    obj->speedX = obj->speedX * 0xDDDD >> 16;
    obj->speedY = obj->speedY * 0xDDDD >> 16;
    obj->speedZ = obj->speedZ * 0xDDDD >> 16;
    obj->x += obj->speedX + rand(128) - 64;
    obj->y += obj->speedY + rand(128) - 64;
    obj->z += obj->speedZ + rand(128) - 64;
    if (--((struct BossSmokeData *)obj->data)->timer <= 0)
        obj_free(obj);
}

void ai_boss_init_2(void)
{
    const struct AiPath *path;
    u16 zero;

    if (gGameSetup.variant == 1)
        path = gLevelHeaders[gGameSetup.level].aiPaths[1];
    else
        path = gLevelHeaders[gGameSetup.level].aiPaths[0];
    gBossPathHeader = path->startNode;
    gBossPathCount = path->nodeCount;
    gBossPathNodes = path->nodes;
    gBossPathLinks = (const struct AiPathLink *)&gBossPathNodes[gBossPathCount];
    zero = 0;
    CpuSet(&zero, &gPlayerBossAi, CPU_FILL | sizeof(gPlayerBossAi) / 2);
}
