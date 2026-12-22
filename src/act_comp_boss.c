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
