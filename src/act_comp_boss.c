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
