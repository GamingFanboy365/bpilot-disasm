/* The boss */
#include "boss.h"

s32 boss_engine_vol2_cb(struct Object *obj)
{
    s32 volume;

    if (gBossAi.hitSpeed > 0)
        volume = gBossAi.hitSpeed * 0xA0 >> 8;
    else
        volume = 0xA0;
    gBossAi.engineVolume -= (gBossAi.engineVolume - volume) >> 3;
    return (0x10000 - BOSS_DISTANCE(obj)) * gBossAi.engineVolume >> 16;
}

s32 boss_engine_pitch_cb(struct Object *obj)
{
    struct BossAi *ai = &gBossAi;
    struct Object *listener;
    s32 pitch;

    if (ai->hitSpeed > 0)
        pitch = ai->hitSpeed * 0x30000 >> 8;
    else
        pitch = 0x30000;
    ai->enginePitch -= (ai->enginePitch - pitch) >> 3;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        listener = gCamera;
    else
        listener = gRacerObjects[gLocalPlayerIndex];
    return sfx_doppler(listener, obj, ai->enginePitch);
}

/* Hit by a zinger; 1 when it spins */
s32 boss_take_hit(struct Object *obj, s32 attacker, s32 damage)
{
    s32 i;
    struct BossAi *ai = &gBossAi;
    s32 factor;
    s32 result = 0;

    if (!(RACER_INFO(obj)->flags & 0x4001180)) {
        i = 0;
        switch (gGameSetup.course - 0x20) {
        case 0:
            i = 0;
            break;
        case 3:
            i = 3;
            break;
        case 2:
            i = 2;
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
        case 1:
            i = 1;
            break;
        case 7:
            i = 7;
            break;
        }
        factor = gBossDamageFactor[i];
        BOSS_HEALTH(obj) -= damage * factor >> 12;
        if (BOSS_HEALTH(obj) <= 0) {
            RACER_INFO(obj)->flags |= 0x4000000;
            ai->spinSpeed = 0;
            ai->hitSpeed = 0;
            ai->spin = 0;
            ai->climb = 0;
            ai->state = 7;
        } else {
            RACER_INFO(obj)->flags |= 0x80;
            ai->spinSpeed = -15;
            ai->hitSpeed = ai->climb;
            ai->spin = 0;
            ai->state = 7;
            ai->unk88 = 0x40;
            ai->climb = 0;
            ai->unk8C = 0;
            result = 1;
        }
    }
    return result;
}

/* It starts at the end of the path's list of nodes */
void init_comp_boss(struct Object *obj)
{
    struct BossAi *ai = &gBossAi;
    const struct AiPathNode *a, *b, *c, *d;
    const struct CharInfo *info;
    struct RacerInfo *data;
    s32 node, i;

    obj->flags = 1;
    info = racer_init_character(obj);
    node = gCompBossPathHeader;
    a = &gCompBossPathNodes[node];
    node = boss_choose_next_node(obj, ai, node);
    b = &gCompBossPathNodes[node];
    node = boss_choose_next_node(obj, ai, node);
    c = &gCompBossPathNodes[node];
    node = boss_choose_next_node(obj, ai, node);
    d = &gCompBossPathNodes[node];
    ai->pathX[0] = a->x << 8;
    ai->pathX[1] = b->x << 8;
    ai->pathX[2] = c->x << 8;
    ai->pathX[3] = d->x << 8;
    ai->pathY[0] = boss_node_height(obj, ai, a);
    ai->pathY[1] = boss_node_height(obj, ai, b);
    ai->pathY[2] = boss_node_height(obj, ai, c);
    ai->pathY[3] = boss_node_height(obj, ai, d);
    ai->pathZ[0] = a->z << 8;
    ai->pathZ[1] = b->z << 8;
    ai->pathZ[2] = c->z << 8;
    ai->pathZ[3] = d->z << 8;
    ai->pathFirst = 0;
    ai->unkE4 = -1;
    ai->node = node;
    obj->unk84 = obj->x;
    obj->unk88 = obj->y;
    obj->unk8C = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    ai->x = obj->x;
    ai->y = obj->y;
    ai->z = obj->z;
    ai->pathPosX = obj->x;
    ai->pathPosY = obj->y;
    ai->pathPosZ = obj->z;
    data = RACER_INFO(obj);
    data->state = -1;
    BOSS_HEALTH(obj) = 0x10000;
    data->engineSfx = -1;
    ai->unk12C = info->unkC;
    ai->unk128 = info->unk10;
    ai->state = 0;
    ai->maxVolume = info->maxVolume;
    ai->maxVolume2 = info->maxVolume2;
    data->unk6A = ITEM_BOSS_SHOT;
    obj->pitch = data->heading;
    ((struct BossPlane *)data)->heading2 = data->heading;
    ((struct BossPlane *)data)->x = obj->x;
    ((struct BossPlane *)data)->y = obj->y;
    ((struct BossPlane *)data)->z = obj->z;
    RACER_ITEMS(obj)->pellets = 0;
    ai->heading = data->heading;
    ai->unk15C[0] = 0;
    ai->unk15C[1] = 0;
    for (i = 0; i < 10; i++)
        ai->unk164[i] = -1;
    ai->unk190[0] = 0;
    ai->unk190[1] = 0;
    for (i = 0; i < 10; i++)
        ai->unk198[i] = -1;
    ai->unk1C0[0] = info->unk24;
    ai->unk1C0[1] = info->unk28;
    ai->unk1C0[2] = info->unk2C;
    ai->unk1CC[0] = info->unk44;
    ai->unk1CC[1] = info->unk48;
    ai->unk1CC[2] = info->unk4C;
    ai->maxY = info->maxY;
    ai->minY = info->minY;
    ai->unk13C[0] = info->unk44;
    ai->unk13C[1] = info->unk50;
    ai->unk13C[2] = info->unk48;
    ai->unk13C[3] = info->unk54;
    ai->unk13C[4] = info->unk4C;
    ai->unk13C[5] = info->unk58;
}

void react_comp_boss(struct Object *obj, struct Object *other)
{
    switch (other->class) {
    case 0x15:
        boss_take_hit(obj, YELLOW_ZINGER(other)->owner, 0x2666);
        break;
    case 0x16:
        boss_take_hit(obj, RED_ZINGER(other)->owner, 0x2666);
        break;
    case 0x2B:
        boss_on_hit(obj, other);
        break;
    }
}
