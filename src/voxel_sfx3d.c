/* Sounds with a place in the world: at most four of them at a time, the nearest ones */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_util.h"
#include "voxel_camera.h"
#include "voxel_race.h"

#define SFX_MAX_DIST 0x4600

extern s32 (*gAtan2Func)(s32 x, s32 y);

extern u16 sfx3d_angle(s32 dx, s32 dz);
extern s32 cos_lerp(s32 angle);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 snd_is_playing(s32 handle);
extern void audio_halt_fx(s32 handle);
extern void audio_fx_pitch_mod(s32 handle, s32 pitch);
extern void audio_fx_volume_mod(s32 handle, s32 volume);

void sfx3d_init(void)
{
    s32 i;

    gRaceState->sfxRequestCount = 0;
    for (i = 0; i < 10; i++)
        gRaceState->sfxRequests[i].id = -1;
    for (i = 0; i < 4; i++) {
        gRaceState->sfxVoices[i].r.id = -1;
        gRaceState->sfxVoices[i].handle = -1;
    }
    gRaceState->sfxOn = 1;
}

/* id -1: a new sound; otherwise the voice with that id gets the new values, if it still plays */
s32 sfx3d_request(s32 id, s32 x, s32 z, s32 angle, s32 speed, s32 sound, s32 volume, s32 pitch)
{
    s32 i;
    struct RaceState *race = gRaceState;
    struct Sfx3dRequest *requests = race->sfxRequests;
    struct Sfx3dRequest *r;
    s32 n = race->sfxRequestCount;
    struct Sfx3dVoice *v;

    if (id != -1) {
        v = race->sfxVoices;
        for (i = 0; i < 4; i++, v++) {
            if (v->r.id == id) {
                r = &v->r;
                r->x = x;
                r->z = z;
                r->angle = angle;
                r->speed = speed;
                r->sound = sound;
                r->volume = volume;
                r->pitch = pitch;
                return id;
            }
        }
    }
    r = &race->sfxRequests[n];
    r->id = gRaceState->sfxNextId;
    r->x = x;
    r->z = z;
    r->angle = angle;
    r->speed = speed;
    r->sound = sound;
    r->volume = volume;
    r->pitch = pitch;
    gRaceState->sfxRequestCount++;
    return gRaceState->sfxNextId++;
}

void sfx3d_stop(s32 id)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gRaceState->sfxVoices[i].r.id == id)
            audio_halt_fx(gRaceState->sfxVoices[i].handle);
    }
}

u16 sfx3d_angle(s32 dx, s32 dz)
{
    if (abs(dx) > 0x4000 || abs(dz) > 0x4000) {
        dx >>= 4;
        dz >>= 4;
    }
    return gAtan2Func(-dz, dx);
}

/* Falls to 0 at the given distance from the middle of the screen */
s32 sfx_volume_from_view(s32 x, s32 y, s32 volume, s32 range)
{
    s32 dist, dx, dy;

    x -= 0x7800;
    dx = (gCamera.viewX - x) >> 8;
    y -= 0x5000;
    dy = (gCamera.viewY - y) >> 8;
    dist = vec2_length_approx(dx, dy);
    if (dist > range)
        dist = range;
    dist = volume * (range - dist);
    if (!range)
        dist = 0;
    else
        dist = div(range, dist);
    return dist;
}
#endif
