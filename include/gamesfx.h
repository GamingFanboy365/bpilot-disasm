#ifndef GAMESFX_H
#define GAMESFX_H

/* Sound effects and music of a race */
#include "types.h"
#include "object.h"

struct SoundVolume {
    /* 00 */ s32 master;        /* 0..16 */
    /* 04 */ s32 balance;       /* below 0: less sound effects, above 0: less music */
    /* 08 */ s32 enabled;
    /* 0C */ s32 sfx;
    /* 10 */ s32 music;
};

/* A sound effect that waits for a voice */
struct SfxRequest {
    /* 00 */ struct SfxRequest *prev;
    /* 04 */ struct SfxRequest *next;
    /* 08 */ u32 bit;           /* in gSfxRequestsUsed */
    /* 0C */ s32 handle;
    /* 10 */ s32 sfx;
    /* 14 */ s32 volume;
    /* 18 */ s32 pitch;
    /* 1C */ s32 priority;
    /* 20 */ s32 ticks;
    /* 24 */ s32 timeout;
    /* 28 */ s32 flags;
    /* 2C */ void *source;
    /* 30 */ s32 (*volumeCallback)(void *arg);
    /* 34 */ s32 (*pitchCallback)(void *arg);
    /* 38 */ void (*endCallback)(void *arg);
    /* 3C */ void *arg;
#ifndef VERSION_PROTO
    /* 40 */ s32 mutesMusic;
#endif
};

struct SfxVoice {
    /* 00 */ s32 id;
    /* 04 */ s32 handle;
    /* 08 */ s32 sfx;
    /* 0C */ s32 volume;
    /* 10 */ s32 pitch;
    /* 14 */ s32 playing;
    /* 18 */ u32 flags;         /* bit 16: stop, bit 17: release */
    /* 1C */ void *source;
    /* 20 */ s32 (*volumeCallback)(void *arg);
    /* 24 */ s32 (*pitchCallback)(void *arg);
    /* 28 */ void (*endCallback)(void *arg);
    /* 2C */ void *arg;
#ifndef VERSION_PROTO
    /* 30 */ s32 mutesMusic;
#endif
};

extern volatile struct SoundVolume gSoundVolume;
extern struct SfxVoice gSfxVoices[4];
extern struct SfxRequest gSfxRequests[16];

s32 snd_play(s32 sound, s32 volume, s32 pitch);
s32 snd_is_playing(s32 id);
void audio_halt_fx(s32 id);
void audio_release_fx(s32 id);
void audio_fx_volume_mod(s32 id, s32 volume);
void audio_fx_pitch_mod(s32 id, s32 pitch);
void audio_pause(void);
void audio_resume(void);
void audio_halt_tune(void);
void audio_hw_stop(void);
void audio_vsync_veneer(void);
void audio_set_fx_vol(s32 volume);
void music_mute(void);
void music_unmute(void);
s32 music_current(void);
void music_play(s32 song);
s32 music_volume_get(void);
void music_set_volume(s32 volume);
s32 sfx_volume_get(void);

void sound_volume_apply(void);
void music_play_if_changed(s32 song);
void music_play_jingle(s32 song, s32 timer);
void music_set_resume_song(s32 song);
void music_request(s32 song, s32 force);

s32 gamesfx_play(s32 sfx, s32 volume, s32 pitch, s32 priority, s32 timeout, s32 flags);
s32 gamesfx_play_at(s32 x, s32 y, s32 z, s32 sfx, s32 volume, s32 pitch, s32 priority, s32 timeout, s32 flags);
s32 gamesfx_play_at_endcb(void (*endCallback)(void *arg), struct Object *source, s32 sfx, s32 volume,
                          s32 pitch, s32 priority, s32 timeout, s32 flags);
void gamesfx_stop_voice(void);
void gamesfx_mute_all(void);
void gamesfx_unmute_all(void);

#endif
