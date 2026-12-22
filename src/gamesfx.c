/* Sound effects of a race: requests by priority, four voices, speech; also the jingles */
#include "object.h"
#include "main.h"
#include "gba.h"
#include "animation.h"
#include "gamesfx.h"

/* fills with 0 */
#define clear_halfwords(dst) { \
    u16 zero = 0; \
    CpuSet(&zero, dst, CPU_FILL | sizeof(dst) / 2); \
}

struct VoiceRequest {
    /* 00 */ u32 clip;
    /* 04 */ s32 volume;
    /* 08 */ s32 pitch;
    /* 0C */ struct Object *racer;
};

extern const s32 gCharVoices[9][12];
extern s32 gMusicJingleOn;
extern s32 gMusicJingleTimer;
extern s32 gMusicResumeSong;    /* -1 none */
extern struct SfxRequest *gSfxPendingList;      /* lowest priority number first */
extern u32 gSfxRequestsUsed;
extern s32 gSfxNextHandle;
extern struct VoiceRequest gVoiceQueue[8];
extern s32 gVoiceQueueHead;
extern s32 gVoiceQueueCount;
extern s32 gVoiceLastCharacter;
extern s32 gVoiceRepeatTimer;
extern s32 gGamesfxVoice;       /* -1 none */
extern s32 gGamesfxHold;

void sound_disable(void)
{
    gSoundVolume.enabled = 0;
    audio_hw_stop();
}

void sound_enable(void)
{
    gSoundVolume.enabled = 1;
}

void sound_vblank(void)
{
    if (gSoundVolume.enabled)
        audio_vsync_veneer();
}

void sound_init(void)
{
    gSoundVolume.balance = 0;
    gSoundVolume.master = 16;
    gSoundVolume.enabled = 1;
    gSoundVolume.sfx = 0x7F;
    gSoundVolume.music = 70;
    audio_resume();
}

void music_queue_reset(void)
{
    gMusicJingleOn = 0;
    gMusicJingleTimer = 0;
    gMusicResumeSong = -1;
}

/* While a jingle plays, the song waits for its end unless force is set */
void music_request(s32 song, s32 force)
{
    if (!force) {
        if (gMusicJingleOn)
            gMusicResumeSong = song;
        else
            music_play_if_changed(song);
    } else {
        gMusicJingleTimer = 0;
        gMusicJingleOn = 0;
        music_play_if_changed(song);
    }
}

void music_jingle_update(void)
{
    if (gMusicJingleOn && !(gFrameCount & (1 << FRAME_PAUSED | 1 << 1)) && gMusicJingleTimer) {
        gMusicJingleTimer -= 2;
        if (gMusicJingleTimer <= 0) {
            if (music_current() == 0x14) {
                music_play_if_changed(0x17);
                gMusicJingleTimer = 74;
            } else {
                gMusicJingleTimer = 0;
                gMusicJingleOn = 0;
                music_play_if_changed(gMusicResumeSong);
            }
        }
    }
}

void music_play_jingle(s32 song, s32 timer)
{
    s32 current;
#ifndef VERSION_PROTO
    s32 volume = music_volume_get();

    if (volume == 0)
        volume = sfx_volume_get();
#endif
    current = music_current();
    if (gMusicJingleOn) {
        if (song != current) {
            music_play_if_changed(song);
#ifndef VERSION_PROTO
            music_set_volume(volume * 100 >> 8);
#endif
        }
    } else if (song != current) {
        gMusicResumeSong = current;
        music_play_if_changed(song);
#ifndef VERSION_PROTO
        music_set_volume(volume * 100 >> 8);
#endif
    }
    gMusicJingleTimer = timer;
    gMusicJingleOn = 1;
}

void music_jingle_set_timer(s32 timer)
{
    gMusicJingleTimer = timer;
    gMusicJingleOn = 1;
}

void music_set_resume_song(s32 song)
{
    gMusicResumeSong = song;
}

struct SfxRequest *sfx_request_alloc(void)
{
    struct SfxRequest *request;
    s32 i;
    s32 index = -1;
    u32 bit = 1;

    for (i = 0; i < 16; i++) {
        if (!(bit & gSfxRequestsUsed)) {
            index = i;
            i = 16;
        } else {
            bit <<= 1;
        }
    }
    if (index != -1) {
        request = &gSfxRequests[index];
        request->bit = bit;
        gSfxRequestsUsed |= bit;
    } else {
        request = NULL;
    }
    return request;
}

void sfx_request_insert(struct SfxRequest *request)
{
    if (gSfxPendingList == NULL) {
        request->prev = NULL;
        request->next = NULL;
        gSfxPendingList = request;
    } else {
        s32 done = 0;
        struct SfxRequest *other = gSfxPendingList;

        while (!done) {
            if (request->priority < other->priority) {
                request->prev = other->prev;
                request->prev->next = request;
                other->prev = request;
                request->next = other;
                if (request->prev == NULL)
                    gSfxPendingList = request;
                done = 1;
            } else if (other->next == NULL) {
                other->next = request;
                request->prev = other;
                request->next = NULL;
                done = 1;
            } else {
                other = other->next;
            }
        }
    }
}

void sfx_request_free(struct SfxRequest *request)
{
    gSfxRequestsUsed &= ~request->bit;
    if (request->prev == NULL) {
        gSfxPendingList = request->next;
        if (gSfxPendingList)
            gSfxPendingList->prev = NULL;
    } else if (request->next == NULL) {
        request->prev->next = NULL;
    } else {
        request->prev->next = request->next;
        request->next->prev = request->prev;
    }
}

void gamesfx_init(void)
{
    clear_halfwords(gSfxRequests);
    clear_halfwords(gSfxVoices);
    clear_halfwords(gVoiceQueue);
    gSfxPendingList = NULL;
    gSfxRequestsUsed = 0;
    gSfxNextHandle = 0;
    gVoiceQueueHead = 0;
    gVoiceQueueCount = 0;
    gGamesfxVoice = -1;
    gGamesfxHold = 0;
    gVoiceLastCharacter = -1;
    gVoiceRepeatTimer = 0;
}

void gamesfx_stop_all(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        struct SfxVoice *voice = &gSfxVoices[i];

        if (voice->playing && snd_is_playing(voice->id)) {
            audio_halt_fx(voice->id);
            voice->playing = 0;
        }
    }
    gSfxPendingList = NULL;
    gSfxRequestsUsed = 0;
}

s32 sfx_mutes_music(s32 sfx)
{
    s32 mutes = 0;

    if (sfx == 0xEF || sfx == 0xE5)
        mutes = 1;
    return mutes;
}

/* Returns the handle of the sound, -1 when there are too many */
s32 gamesfx_play(s32 sfx, s32 volume, s32 pitch, s32 priority, s32 timeout, s32 flags)
{
    struct SfxRequest *request = sfx_request_alloc();

    if (request == NULL)
        return -1;
    request->handle = gSfxNextHandle;
    request->sfx = sfx;
    request->volume = volume * sfx_volume_get() >> 8;
    request->pitch = pitch;
    request->priority = priority;
    request->ticks = gRaceTicks;
    request->timeout = timeout;
    request->flags = flags;
    request->source = NULL;
    request->volumeCallback = NULL;
    request->pitchCallback = NULL;
    request->endCallback = NULL;
    request->arg = NULL;
#ifndef VERSION_PROTO
    request->mutesMusic = sfx_mutes_music(sfx);
#endif
    sfx_request_insert(request);
    return gSfxNextHandle++;
}

#ifndef VERSION_PROTO
/* 0 from 181 units on */
s32 sfx_distance_volume(struct Object *listener, s32 x, s32 y, s32 z, s32 volume)
{
    s32 distance;

    x = (listener->x - x) >> 8;
    y = (listener->y - y) >> 8;
    z = (listener->z - z) >> 8;
    distance = x * x + y * y + z * z;
    if (distance <= 0x8000) {
        s32 result = volume * (0x8000 - distance) >> 15;

        if (result > volume)
            return volume;
        if (result >= 0)
            return result;
    }
    return 0;
}
#endif

s32 gamesfx_play_at(s32 x, s32 y, s32 z, s32 sfx, s32 volume, s32 pitch, s32 priority, s32 timeout, s32 flags)
{
    struct Object *listener;
    struct SfxRequest *request;
    s32 audible;
#ifdef VERSION_PROTO
    s32 dx, dy, dz, distance;
#endif

    if (((struct CameraData *)gCamera->data)->mode == 4)
        listener = gCamera;
    else
        listener = gRacerObjects[gLocalPlayerIndex];
#ifdef VERSION_PROTO
    dx = (listener->x - x) >> 8;
    dy = (listener->y - y) >> 8;
    dz = (listener->z - z) >> 8;
    distance = dx * dx + dy * dy + dz * dz;
    if (distance > 0x8000)
        return -1;
    request = sfx_request_alloc();
    if (request == NULL)
        return -1;
    audible = volume * (0x8000 - distance) >> 15;
    if (audible > volume)
        audible = volume;
    else if (audible < 0)
        audible = 0;
#else
    audible = sfx_distance_volume(listener, x, y, z, volume);
    if (audible == 0)
        return -1;
    request = sfx_request_alloc();
    if (request == NULL)
        return -1;
#endif
    request->handle = gSfxNextHandle;
    request->sfx = sfx;
    request->volume = audible * sfx_volume_get() >> 8;
    request->pitch = pitch;
    request->priority = priority;
    request->ticks = gRaceTicks;
    request->timeout = timeout;
    request->flags = flags;
    request->source = listener;
    request->volumeCallback = NULL;
    request->pitchCallback = NULL;
    request->endCallback = NULL;
    request->arg = NULL;
#ifndef VERSION_PROTO
    request->mutesMusic = sfx_mutes_music(sfx);
#endif
    sfx_request_insert(request);
    return gSfxNextHandle++;
}

s32 gamesfx_play_cb(s32 (*volumeCallback)(void *arg), s32 (*pitchCallback)(void *arg), void *arg,
                    s32 sfx, s32 volume, s32 pitch, s32 priority, s32 timeout, s32 flags)
{
    struct SfxRequest *request = sfx_request_alloc();

    if (request == NULL)
        return -1;
    request->handle = gSfxNextHandle;
    request->sfx = sfx;
    request->volume = volume * sfx_volume_get() >> 8;
    request->pitch = pitch;
    request->priority = priority;
    request->ticks = gRaceTicks;
    request->timeout = timeout;
    request->flags = flags;
    request->source = NULL;
    request->volumeCallback = volumeCallback;
    request->pitchCallback = pitchCallback;
    request->endCallback = NULL;
    request->arg = arg;
#ifndef VERSION_PROTO
    request->mutesMusic = sfx_mutes_music(sfx);
#endif
    sfx_request_insert(request);
    return gSfxNextHandle++;
}

#ifdef VERSION_PROTO
/* here the volume does not depend on the distance yet */
#define gamesfx_play_at_endcb gamesfx_play_endcb

s32 gamesfx_play_endcb(void (*endCallback)(void *arg), void *arg, s32 sfx, s32 volume,
                       s32 pitch, s32 priority, s32 timeout, s32 flags)
{
    struct SfxRequest *request = sfx_request_alloc();

    if (request == NULL)
        return -1;
    request->handle = gSfxNextHandle;
    request->sfx = sfx;
    request->volume = volume * sfx_volume_get() >> 8;
    request->pitch = pitch;
    request->priority = priority;
    request->ticks = gRaceTicks;
    request->timeout = timeout;
    request->flags = flags;
    request->source = NULL;
    request->volumeCallback = NULL;
    request->pitchCallback = NULL;
    request->endCallback = endCallback;
    request->arg = arg;
    sfx_request_insert(request);
    return gSfxNextHandle++;
}
#else
s32 gamesfx_play_at_endcb(void (*endCallback)(void *arg), struct Object *source, s32 sfx, s32 volume,
                          s32 pitch, s32 priority, s32 timeout, s32 flags)
{
    struct SfxRequest *request = sfx_request_alloc();
    s32 audible;

    if (request == NULL)
        return -1;
    audible = sfx_distance_volume(gCamera, source->x, source->y, source->z, volume);
    request->handle = gSfxNextHandle;
    request->sfx = sfx;
    request->volume = audible * sfx_volume_get() >> 8;
    request->pitch = pitch;
    request->priority = priority;
    request->ticks = gRaceTicks;
    request->timeout = timeout;
    request->flags = flags;
    request->source = NULL;
    request->volumeCallback = NULL;
    request->pitchCallback = NULL;
    request->endCallback = endCallback;
    request->arg = source;
#ifndef VERSION_PROTO
    request->mutesMusic = sfx_mutes_music(sfx);
#endif
    sfx_request_insert(request);
    return gSfxNextHandle++;
}
#endif

s32 gamesfx_play_cb_endcb(s32 (*volumeCallback)(void *arg), s32 (*pitchCallback)(void *arg),
                          void (*endCallback)(void *arg), void *arg, s32 sfx, s32 volume, s32 pitch, s32 priority, s32 timeout, s32 flags)
{
    struct SfxRequest *request = sfx_request_alloc();

    if (request == NULL)
        return -1;
    request->handle = gSfxNextHandle;
    request->sfx = sfx;
    request->volume = volume * sfx_volume_get() >> 8;
    request->pitch = pitch;
    request->priority = priority;
    request->ticks = gRaceTicks;
    request->timeout = timeout;
    request->flags = flags;
    request->source = NULL;
    request->volumeCallback = volumeCallback;
    request->pitchCallback = pitchCallback;
    request->endCallback = endCallback;
    request->arg = arg;
#ifndef VERSION_PROTO
    request->mutesMusic = sfx_mutes_music(sfx);
#endif
    sfx_request_insert(request);
    return gSfxNextHandle++;
}

void gamesfx_mute_all(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        struct SfxVoice *voice = &gSfxVoices[i];

        if (voice->playing && snd_is_playing(voice->id))
            audio_fx_volume_mod(voice->id, 0);
    }
}

void gamesfx_unmute_all(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        struct SfxVoice *voice = &gSfxVoices[i];

        if (voice->playing && snd_is_playing(voice->id))
            audio_fx_volume_mod(voice->id, voice->volume);
    }
}

void gamesfx_stop_voice(void)
{
    if (gGamesfxVoice != -1) {
        if (snd_is_playing(gGamesfxVoice))
            audio_halt_fx(gGamesfxVoice);
        gGamesfxVoice = -1;
    }
}

/* Speech: the next clip of the queue, called when the clip before has ended */
void gamesfxPendingNew(void *arg)
{
    if (gVoiceQueueCount == 0 || gGamesfxHold != 0) {
        gamesfx_stop_voice();
    } else {
        struct VoiceRequest *request = &gVoiceQueue[gVoiceQueueHead];
        s32 sfx;

        if (request->clip <= 1) {
            s32 character = gGameSetup.character[((struct RacerData *)request->racer->data)->racer];

            if (character == gVoiceLastCharacter) {
                sfx = -1;
            } else {
                sfx = gCharVoices[character][request->clip];
                gVoiceLastCharacter = character;
                gVoiceRepeatTimer = 300;
            }
        } else {
            sfx = gCharVoices[gGameSetup.character[((struct RacerData *)request->racer->data)->racer]][request->clip];
        }
        if (sfx != -1)
            gGamesfxVoice = gamesfx_play_at_endcb(gamesfxPendingNew, request->racer, sfx, request->volume,
                                                  request->pitch, 3, 30, 0);
        gVoiceQueueCount--;
        gVoiceQueueHead = (gVoiceQueueHead + 1) % 8;
    }
}

/* A racer says something; once nobody else speaks, unless dropped is set */
void gamesfx_play_voice(struct Object *racer, u32 clip, s32 dropped)
{
    s32 character, sfx;

    if (gGamesfxVoice == -1 && gGamesfxHold == 0) {
        if (clip <= 1) {
            character = gGameSetup.character[((struct RacerData *)racer->data)->racer];
            if (character == gVoiceLastCharacter)
                return;
            sfx = gCharVoices[character][clip];
            gVoiceLastCharacter = character;
            gVoiceRepeatTimer = 300;
        } else {
            sfx = gCharVoices[gGameSetup.character[((struct RacerData *)racer->data)->racer]][clip];
        }
        if (sfx != -1)
            gGamesfxVoice = gamesfx_play_at_endcb(gamesfxPendingNew, racer, sfx, 0x7F, 0x10000, 3, 30, 0);
    } else if (!dropped && gVoiceQueueCount < 8) {
        struct VoiceRequest *request = &gVoiceQueue[(gVoiceQueueHead + gVoiceQueueCount) % 8];

        gVoiceLastCharacter = gGameSetup.character[((struct RacerData *)racer->data)->racer];
        request->clip = clip;
        request->volume = 0x7F;
        request->pitch = 0x10000;
        request->racer = racer;
        gVoiceQueueCount++;
    }
}

void gamesfx_hold(s32 ticks)
{
    gGamesfxHold = ticks;
}

void voice_hit_victim(struct Object *attacker, struct Object *victim)
{
}

void voice_hit_attacker(struct Object *attacker, struct Object *victim)
{
}
