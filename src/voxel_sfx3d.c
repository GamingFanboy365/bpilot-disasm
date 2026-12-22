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

#endif
