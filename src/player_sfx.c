/* Engine sounds of the players' planes: volume and pitch callbacks */
#include "racer.h"

s32 player_sfx_local_vol_cb2(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    s32 volume = (racer->speed * racer->maxVolume) >> 16;

    if (racer->maxVolume < volume)
        volume = racer->maxVolume;
    racer->engineVolume -= (racer->engineVolume - volume) >> 3;
    return racer->engineVolume;
}

s32 player_engine_vol(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    s32 speed = racer->speed >> 4;
    s32 power = (((((speed * speed) >> 12) * speed) >> 12) * speed) >> 8;
    s32 drag = racer->verticalSpeed << 8;
    s32 turn = absolute(racer->bank);
    s32 accel = racer->shakePitch + (racer->shakeYaw >> 1) + (racer->shakeRoll >> 2);
    s32 pitch = power - drag - turn + accel + 0xA000;

    if (pitch > 0x40000)
        pitch = 0x40000;
    racer->enginePitch -= (racer->enginePitch - pitch) >> 3;
    return racer->enginePitch;
}

void player_engine_sample_end(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];

    if (racer->engineState == 9)
        racer->engineState = 8;
}

s32 player_sfx_local_vol_cb1(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    s32 volume;

    if (racer->stuntSpeed > 0)
        volume = (racer->stuntSpeed * 0xA0) >> 8;
    else
        volume = 0xA0;
    racer->engineVolume -= (racer->engineVolume - volume) >> 3;
    return racer->engineVolume;
}

s32 player_sfx_local_pitch_cb(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    s32 pitch;

    if (racer->stuntSpeed > 0)
        pitch = (racer->stuntSpeed * 0x30000) >> 8;
    else
        pitch = 0x30000;
    racer->enginePitch -= (racer->enginePitch - pitch) >> 3;
    return racer->enginePitch;
}

s32 player_sfx_remote_vol_cb1(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct Racer *racer = &gRacerData[info->index];
    s32 volume = (racer->speed * racer->maxVolume) >> 16;

    if (racer->maxVolume < volume)
        volume = racer->maxVolume;
    racer->engineVolume -= (racer->engineVolume - volume) >> 3;
    return ((0x800 - info->distance) * racer->engineVolume) >> 11;
}

s32 player_engine_pitch_remote(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    s32 speed = racer->speed >> 4;
    s32 power = (((((speed * speed) >> 12) * speed) >> 12) * speed) >> 8;
    s32 drag = racer->verticalSpeed << 8;
    s32 turn = absolute(racer->bank);
    s32 accel = racer->shakePitch + (racer->shakeYaw >> 1) + (racer->shakeRoll >> 2);
    s32 pitch = power - drag - turn + accel + 0xA000;

    racer->enginePitch -= (racer->enginePitch - pitch) >> 3;
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, racer->enginePitch);
}

s32 player_sfx_remote_vol_cb2(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct Racer *racer = &gRacerData[info->index];
    s32 volume = (racer->speed * racer->maxVolume2) >> 16;

    if (racer->maxVolume2 < volume)
        volume = racer->maxVolume2;
    return (volume * (0x800 - info->distance)) >> 11;
}

s32 player_sfx_remote_pitch_cb1(struct Object *obj)
{
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, 0x10000);
}

s32 player_sfx_remote_pitch_cb2(struct Object *obj)
{
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, 0x20000);
}
