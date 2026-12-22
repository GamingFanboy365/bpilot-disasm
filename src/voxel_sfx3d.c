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
        for (i = 0, v = race->sfxVoices; i < 4; v++, i++) {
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
    requests[n].id = gRaceState->sfxNextId;
    requests[n].x = x;
    requests[n].z = z;
    requests[n].angle = angle;
    requests[n].speed = speed;
    requests[n].sound = sound;
    requests[n].volume = volume;
    requests[n].pitch = pitch;
    gRaceState->sfxRequestCount++;
    return gRaceState->sfxNextId++;
}

/* Falls to 0 at the given distance from the middle of the screen */
s32 sfx_volume_from_view(s32 x, s32 y, s32 volume, s32 range)
{
    struct Camera *camera = &gCamera;
    s32 dist, dx, dy, result;

    x -= 0x7800;
    dx = (camera->viewX - x) >> 8;
    y -= 0x5000;
    dy = (camera->viewY - y) >> 8;
    dist = vec2_length_approx(dx, dy);
    if (dist > range)
        dist = range;
    result = range - dist;
    result *= volume;
    if (range == 0)
        result = 0;
    else
        result = div(range, result);
    return result;
}

static inline void sfx3d_note_farthest(struct Sfx3dVoice *v, s32 *index, s32 *farDist, s32 *farthest)
{
    if (v->dist > *farDist) {
        *farDist = v->dist;
        *farthest = *index;
    }
}

/* Each frame: stops the voices that are too far away, starts what was asked for (instead of the
   farthest voice if all four are taken), and sets pitch (doppler) and volume */
void sfx3d_update(void)
{
    s32 sin, cos;
    struct Sfx3dVoice *voices;
    s32 free;
    s32 x, z;
    s32 i, j, farthest, farDist;
    struct Sfx3dVoice *v;
    struct Sfx3dRequest *r;

    sin_cos_lerp(gCamera.yaw, &sin, &cos);
    x = gCamera.pos.x + (sin * 0x1E00 >> 8);
    z = gCamera.pos.z - (cos * 0x1E00 >> 8);
    farthest = -1;
    farDist = -1;
    free = 0;
    voices = gRaceState->sfxVoices;
    v = voices;
    for (i = 0; i < 4; v++, i++) {
        if (v->r.id != -1) {
            if (snd_is_playing(v->handle)) {
                s32 dx = abs(v->r.x - x);
                s32 dz = abs(v->r.z - z);
                if (dx < SFX_MAX_DIST && dz < SFX_MAX_DIST) {
                    v->dist = dx * dx + dz * dz;
                    if (v->dist < SFX_MAX_DIST * SFX_MAX_DIST) {
                        sfx3d_note_farthest(v, &i, &farDist, &farthest);
                        continue;
                    }
                }
                audio_halt_fx(v->handle);
            }
            v->r.id = -1;
            v->handle = -1;
        } else {
            free++;
        }
    }
    r = gRaceState->sfxRequests;
    for (i = 0; i < gRaceState->sfxRequestCount; r++, i++) {
        s32 dx = abs(r->x - x);
        s32 dz = abs(r->z - z);
        if (dx < SFX_MAX_DIST && dz < SFX_MAX_DIST) {
            s32 dist = dx * dx + dz * dz;

            if (dist < SFX_MAX_DIST * SFX_MAX_DIST) {
                if (free) {
                    s32 handle = snd_play(r->sound, 1, 0x10000);
                    if (handle != -1) {
                        v = voices;
                        for (j = 0; j < 4; v++, j++) {
                            if (v->r.id == -1) {
                                v->r = *r;
                                v->dist = dist;
                                v->handle = handle;
                                break;
                            }
                        }
                        if (v->dist > farDist) {
                            farDist = v->dist;
                            farthest = j;
                        }
                        free--;
                    }
                } else if (farDist > dist) {
                    audio_halt_fx(voices[farthest].handle);
                    voices[farthest].handle = snd_play(r->sound, 1, 0x10000);
                    voices[farthest].r = *r;
                    voices[farthest].dist = dist;
                    farthest = -1;
                    farDist = -1;
                    v = voices;
                    for (j = 0; j < 4; v++, j++) {
                        if (v->dist > farDist) {
                            farDist = v->dist;
                            farthest = j;
                        }
                    }
                }
            }
        }
    }
    v = gRaceState->sfxVoices;
    for (i = 3; i >= 0; v++, i--) {
        if (v->r.id != -1) {
            s32 angle, turn, speed, pitch, volume;

            angle = sfx3d_angle(v->r.x - x, v->r.z - z);
            turn = (angle - gCamera.moveAngle) & 0xFFFF;
            if (turn > 0x8000)
                turn = -turn & 0xFFFF;
            speed = cos_lerp(turn) * gCamera.moveDist;
            turn = (angle + 0x8000) & 0xFFFF;
            turn = (turn - v->r.angle) & 0xFFFF;
            if (turn > 0x8000)
                turn = -turn & 0xFFFF;
            pitch = speed + cos_lerp(turn) * v->r.speed;
            pitch = pitch * 12 >> 8;
            pitch += v->r.pitch;
            audio_fx_pitch_mod(v->handle, pitch);
            volume = 329;
            volume *= SFX_MAX_DIST - sqrt_abs(v->dist);
            volume = (u32)volume >> 16;
            volume += v->r.volume;
            audio_fx_volume_mod(v->handle, volume);
        }
    }
    gRaceState->sfxRequestCount = 0;
}
#endif
