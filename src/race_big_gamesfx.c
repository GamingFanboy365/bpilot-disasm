/* Sound effects of a race: stopping one by its handle, and the work of each frame */
#include "object.h"
#include "main.h"
#include "gamesfx.h"

#define VOICE_STOP 16
#define VOICE_RELEASE 17

extern struct SfxRequest *gSfxPendingList;      /* lowest priority number first */
extern s32 gVoiceLastCharacter;
extern s32 gVoiceRepeatTimer;
extern s32 gGamesfxHold;

void sfx_request_free(struct SfxRequest *request);
void gamesfxPendingNew(void *arg);

void gamesfx_stop(s32 *handle)
{
    s32 i, done;
    struct SfxRequest *request;

    if (*handle == -1)
        return;
    for (i = 0; i < 4; i++) {
        if (gSfxVoices[i].playing && gSfxVoices[i].handle == *handle) {
            gSfxVoices[i].flags |= 1 << VOICE_STOP;
            *handle = -1;
            return;
        }
    }
    if (gSfxPendingList != NULL) {
        request = gSfxPendingList;
        done = 0;
        while (!done) {
            if (request->handle == *handle) {
                sfx_request_free(request);
                *handle = -1;
                return;
            } else if (request->next == NULL) {
                done = 1;
            } else {
                request = request->next;
            }
        }
    }
    *handle = -1;
}

void gamesfx_release(s32 *handle)
{
    s32 i, done;
    struct SfxRequest *request;

    if (*handle == -1)
        return;
    for (i = 0; i < 4; i++) {
        if (gSfxVoices[i].playing && gSfxVoices[i].handle == *handle) {
            gSfxVoices[i].flags |= 1 << VOICE_RELEASE;
            *handle = -1;
            return;
        }
    }
    if (gSfxPendingList != NULL) {
        request = gSfxPendingList;
        done = 0;
        while (!done) {
            if (request->handle == *handle) {
                sfx_request_free(request);
                *handle = -1;
                return;
            } else if (request->next == NULL) {
                done = 1;
            } else {
                request = request->next;
            }
        }
    }
    *handle = -1;
}

/* Every second frame. The end callback of a request that is too old gets the argument of the
   last voice, not its own. */
void gamesfx_update(void)
{
    s32 i, volume, pitch, id, paused, done;
    struct SfxVoice *voice;
    struct SfxRequest *request;

    paused = gFrameCount & (1 << FRAME_PAUSED | 1 << 1);
    for (i = 0; i < 4; i++) {
        voice = &gSfxVoices[i];
        if (voice->playing) {
            if (snd_is_playing(voice->id)) {
                if (bit_get(voice->flags, VOICE_STOP)) {
                    audio_halt_fx(voice->id);
                    voice->playing = 0;
                } else if (bit_get(voice->flags, VOICE_RELEASE)) {
                    audio_release_fx(voice->id);
                } else {
                    if (voice->volumeCallback && !paused) {
                        volume = voice->volumeCallback(voice->arg);
                        if (volume == -1) {
                            audio_halt_fx(voice->id);
                            voice->playing = 0;
                        } else {
                            audio_fx_volume_mod(voice->id, volume);
                            voice->volume = volume;
                        }
                    }
                    if (voice->pitchCallback && !paused) {
                        pitch = voice->pitchCallback(voice->arg);
                        audio_fx_pitch_mod(voice->id, pitch);
                        voice->pitch = pitch;
                    }
                }
            } else {
#ifndef VERSION_PROTO
                if (voice->mutesMusic)
                    music_unmute();
#endif
                if (voice->endCallback && !paused)
                    voice->endCallback(voice->arg);
                voice->playing = 0;
            }
        }
        if (!voice->playing && gSfxPendingList != NULL) {
            request = gSfxPendingList;
            if (!paused || request->priority == 0) {
                if (request->volumeCallback)
                    volume = request->volumeCallback(request->arg);
                else
                    volume = request->volume;
                if (request->pitchCallback)
                    pitch = request->pitchCallback(request->arg);
                else
                    pitch = request->pitch;
#ifndef VERSION_PROTO
                if (volume)
#endif
                {
                    id = snd_play(request->sfx, volume, pitch);
#ifndef VERSION_PROTO
                    if (request->mutesMusic)
                        music_mute();
#endif
                    if (id == -1)
                        continue;
                    voice->id = id;
                    voice->handle = request->handle;
                    voice->sfx = request->sfx;
                    voice->volume = request->volume;
                    voice->pitch = request->pitch;
                    voice->playing = 1;
                    voice->flags = request->flags;
                    voice->source = request->source;
                    voice->volumeCallback = request->volumeCallback;
                    voice->pitchCallback = request->pitchCallback;
                    voice->endCallback = request->endCallback;
                    voice->arg = request->arg;
#ifndef VERSION_PROTO
                    voice->mutesMusic = request->mutesMusic;
#endif
                }
                sfx_request_free(request);
            }
        }
    }
    if (gSfxPendingList != NULL && !paused) {
        done = 0;
        request = gSfxPendingList;
        while (!done) {
            if (request->timeout >= 0) {
                request->timeout -= 2;
                if (request->timeout <= 0) {
                    if (request->endCallback)
                        request->endCallback(voice->arg);
                    sfx_request_free(request);
                }
            }
            if (request->next == NULL)
                done = 1;
            else
                request = request->next;
        }
    }
    if (gGamesfxHold && !paused) {
        gGamesfxHold -= 2;
        if (gGamesfxHold <= 0) {
            gGamesfxHold = 0;
            gamesfxPendingNew(NULL);
        }
    }
    if (gVoiceRepeatTimer && !paused) {
        gVoiceRepeatTimer -= 2;
        if (gVoiceRepeatTimer <= 0) {
            gVoiceLastCharacter = -1;
            gVoiceRepeatTimer = 0;
        }
    }
}
