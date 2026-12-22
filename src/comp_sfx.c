/* Engine sounds of the computer racers: volume and pitch callbacks */
#include "racer.h"

s32 comp_sfx_vol_cb1(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct AiRacer *ai = &gAiRacers[info->index];
    s32 volume = (ai->speed * ai->maxVolume) >> 16;

    if (ai->maxVolume < volume)
        volume = ai->maxVolume;
    volume = ai->engineVolume - ((ai->engineVolume - volume) >> 3);
    ai->engineVolume = volume;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        return ((0x10000 - info->distance) * volume) >> 16;
    return ((0x800 - info->distance) * volume) >> 11;
}

s32 comp_sfx_pitch_cb1(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    s32 speed = ai->speed >> 4;
    s32 power = (((((speed * speed) >> 12) * speed) >> 12) * speed) >> 8;
    s32 drag = ai->unkA4 << 8;
    s32 turn = absolute(ai->unk2);
    s32 accel = ai->unkFC + (ai->unkF4 >> 1) + (ai->unkEC >> 2);
    s32 pitch = power - drag - turn + accel + 0xA000;
    struct Object *listener;

    ai->enginePitch -= (ai->enginePitch - pitch) >> 3;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        listener = gCamera;
    else
        listener = gRacerObjects[gLocalPlayerIndex];
    return sfx_doppler(listener, obj, ai->enginePitch);
}

void comp_engine_sample_end(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];

    if (ai->engineState == 5)
        ai->engineState = 4;
}

s32 comp_sfx_vol_cb2(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    s32 volume;

    if (ai->unkA4 > 0)
        volume = (ai->unkA4 * 0xA0) >> 8;
    else
        volume = 0xA0;
    volume = ai->engineVolume - ((ai->engineVolume - volume) >> 3);
    ai->engineVolume = volume;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        return ((0x10000 - RACER_INFO(obj)->distance) * volume) >> 16;
    return ((0x800 - RACER_INFO(obj)->distance) * volume) >> 11;
}

s32 comp_sfx_pitch_cb2(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    struct Object *listener;
    s32 pitch;

    if (ai->unkA4 > 0)
        pitch = (ai->unkA4 * 0x30000) >> 8;
    else
        pitch = 0x30000;
    ai->enginePitch -= (ai->enginePitch - pitch) >> 3;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        listener = gCamera;
    else
        listener = gRacerObjects[gLocalPlayerIndex];
    return sfx_doppler(listener, obj, ai->enginePitch);
}
