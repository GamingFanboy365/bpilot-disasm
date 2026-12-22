/* The race monitor: where the planes are along the track, their order, and the phases of a race */
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"
#include "gamesfx.h"
#include "act_race_monitor.h"

#define MONITOR(obj) ((struct MonitorData *)(obj)->data)

extern s32 gRaceMonitorTimers[2];
extern s32 gFadeBrightness;
extern s32 ram_divide(s32 num, s32 denom) MATH_CODE;

void fade_update(void);
void camera_race_start(s32 mode);
void gamesfx_hold(s32 time);
void gamesfx_play_voice(struct Object *obj, s32 clip, s32 unk);
void racer_finish(struct Object *obj);
void comp_finish(struct Object *obj);
void racer_ai_drive(struct Object *obj);

static inline s32 signed_div(s32 num, s32 denom)
{
    s32 result = ram_divide(num < 0 ? -num : num, denom < 0 ? -denom : denom);

    return (num ^ denom) < 0 ? -result : result;
}

/* How far a point is past the line of a node */
static inline s32 node_distance(const struct TrackNode *node, s32 px, s32 pz)
{
    s32 nx = node->normalX, nz = node->normalZ, d = node->distance;

    return (px * nx >> 8) + (pz * nz >> 8) + d;
}

/* Swaps an entry with the one before */
#define SWAP(array, i) { \
    s32 other = array[i]; \
    array[i] = array[(i) - 1]; \
    array[(i) - 1] = other; \
}

/* The announcer names the place, first to fifth */
static inline void play_place_speech(s32 place)
{
    s32 speech;

    switch (place) {
    case 0:
        speech = 0x10A;
        break;
    case 1:
        speech = 0x10B;
        break;
    case 2:
        speech = 0x10C;
        break;
    case 3:
        speech = 0x10D;
        break;
    case 4:
        speech = 0x10E;
        break;
    default:
        return;
    }
    gamesfx_play(speech, 127, 0x10000, 1, -1, 0);
}

void act_race_monitor(struct Object *obj)
{
    s32 order[8], scores[8], distances[8];
    struct MonitorData *data = obj->data;
    struct Object *racer;
    struct RacerData *info;
    s32 i, j, k, player, ready, plane;

    if ((u32)gGameSetup.phase > 6)
        data->clock += 2;
    for (i = 0; i < gGameSetup.racerCount; i++) {
        struct RacerData *info;
        const struct TrackNode *line;
        s32 node, next, nx, nz, d, before, now;

        racer = gRacerObjects[i];
        info = racer->data;
        node = info->trackNode;
        line = &gTrackNodes[node];
        next = line->next;
        line = &gTrackNodes[next];
        nx = line->normalX;
        nz = line->normalZ;
        d = line->distance;
        before = (racer->prevX * nx >> 8) + (racer->prevZ * nz >> 8) + d;
        now = (racer->x * nx >> 8) + (racer->z * nz >> 8) + d;
        info->nodeDistance = now;
        info->newLap = 0;
        if (now >= before) {
            if (before < 0 && now >= 0) {
                if (next == 0) {
                    if (info->lapBack) {
                        info->lap = info->lapBack;
                        info->lapBack = 0;
                    } else {
                        if (!info->finished)
                            gGameSetup.racer[info->racer].lapMarks[info->lap - 1] = MONITOR(obj)->clock;
                        info->newLap = 1;
                        info->lap++;
                        gGameSetup.lap[info->racer] = info->lap;
                    }
                }
                info->trackNode = next;
                info->progress++;
                line = &gTrackNodes[line->next];
                d = line->distance;
                nx = line->normalX;
                nz = line->normalZ;
                now = (racer->x * nx >> 8) + (racer->z * nz >> 8) + d;
                info->nodeDistance = now;
            }
            info->wrongWay = 0;
        } else {
            line = &gTrackNodes[node];
            nx = line->normalX;
            nz = line->normalZ;
            d = line->distance;
            before = (racer->prevX * nx >> 8) + (racer->prevZ * nz >> 8) + d;
            now = (racer->x * nx >> 8) + (racer->z * nz >> 8) + d;
            if (now < 0 && before >= 0) {
                if (node == 0) {
                    info->lapBack = info->lap;
                    info->lap--;
                    if (info->lap < 0)
                        info->lap = 0;
                }
                info->trackNode = line->prev;
                info->progress--;
                line = &gTrackNodes[line->prev];
                nx = line->normalX;
                nz = line->normalZ;
                d = line->distance;
                now = (racer->x * nx >> 8) + (racer->z * nz >> 8) + d;
                info->nodeDistance = now;
            }
            info->wrongWay = 1;
        }
    }
    for (i = 0; i < gGameSetup.racerCount; i++) {
        racer = gRacerObjects[i];
        info = racer->data;
        scores[i] = info->lap << 8 | info->trackNode;
        order[i] = info->racer;
        distances[i] = info->nodeDistance;
        for (j = i; j > 0 && scores[j] >= scores[j - 1]; j--) {
            SWAP(scores, j);
            SWAP(order, j);
            SWAP(distances, j);
            for (k = j; k > 0 && scores[k] == scores[k - 1] && distances[k] > distances[k - 1]; k--) {
                SWAP(scores, k);
                SWAP(order, k);
                SWAP(distances, k);
            }
        }
    }
    if (gRaceMonitorTimers[0] > 0)
        gRaceMonitorTimers[0]--;
    if (gRaceMonitorTimers[1] > 0)
        gRaceMonitorTimers[1]--;
    if (gGameSetup.phase == 7) {
        for (i = 0; i < gGameSetup.racerCount; i++) {
            racer = gRacerObjects[order[i]];
            info = racer->data;
            if (info->racer == gLocalPlayerIndex && !info->finished) {
                struct Object *other;
                s32 place = gGameSetup.currentPlace[info->racer];

                if (i < place) {
                    other = gRacerObjects[order[place]];
                    if (gRaceMonitorTimers[0] == 0) {
                        gRaceMonitorTimers[0] = 90;
                        gamesfx_play_voice(racer, 0, 1);
                    }
                    if (gRaceMonitorTimers[1] == 0) {
                        gRaceMonitorTimers[1] = 30;
                        gamesfx_play_voice(other, 1, 1);
                    }
                } else if (i > place) {
                    other = gRacerObjects[order[place]];
                    if (gRaceMonitorTimers[0] == 0) {
                        gRaceMonitorTimers[0] = 90;
                        gamesfx_play_voice(racer, 1, 1);
                    }
                    if (gRaceMonitorTimers[1] == 0) {
                        gRaceMonitorTimers[1] = 30;
                        gamesfx_play_voice(other, 0, 1);
                    }
                }
            }
        }
    }
    for (i = 0; i < gGameSetup.racerCount; i++)
        gGameSetup.ranking.order[i] = order[i];
    for (i = 0; i < gGameSetup.racerCount; i++) {
        racer = gRacerObjects[order[i]];
        info = racer->data;
        gGameSetup.currentPlace[info->racer] = i;
        if (info->newLap && !info->finished && info->lap == 4) {
            gGameSetup.place[info->racer] = gGameSetup.ranking.finished;
            gGameSetup.ranking.finished++;
            info->finished = 1;
            if (info->racer == gLocalPlayerIndex) {
                camera_race_start(4);
                gGameSetup.phase = 8;
                MONITOR(obj)->timer = 60;
            }
            if (info->racer < gRacePlayerCount)
                gamesfx_hold(60);
            if (gGameSetup.mode == 2) {
                if (i == 0)
                    gamesfx_play_voice(racer, 2, 0);
                else
                    gamesfx_play_voice(racer, 4, 0);
            } else {
                if (i == 0)
                    gamesfx_play_voice(racer, 2, 0);
                else if (i >= 1 && i <= 3)
                    gamesfx_play_voice(racer, 3, 0);
                else
                    gamesfx_play_voice(racer, 4, 0);
            }
            if (racer->class == CLASS_PLAYER)
                racer_finish(racer);
            else if (racer->class == CLASS_COMPUTER)
                comp_finish(racer);
        }
        if (gGameSetup.mode == 0 && ((struct RacerData *)racer->data)->racer == gLocalPlayerIndex) {
            if (!info->finished && gGameSetup.currentPlace[info->racer] == 7)
                info->lastTicks += 2;
            else
                info->lastTicks = 0;
        }
    }
    fade_update();
    switch (gGameSetup.phase) {
    case 0:
        fade_to_normal();
        if (race_flag_get(RACE_FADING)) {
            obj_initialise(obj_new(59), 0);
        } else {
            obj_initialise(obj_new(7), 0);
            if (gGameSetup.raceCount)
                obj_initialise(obj_new(63), 0);
        }
        camera_race_start(1);
        gGameSetup.phase = 1;
#ifndef VERSION_PROTO
        if (race_flag_get(RACE_FADING))
            music_request(26, 0);
        else
#endif
            music_request(7, 0);
        data->timer = 120;
        break;
    case 1:
        if (data->timer > 0) {
            data->timer -= 2;
        } else {
            if (race_flag_get(RACE_FADE_DONE) && (gRaceKeysPressed & 9)) {
                if (race_flag_get(RACE_FADING)) {
                    fade_to_black();
                    gGameSetup.phase = 10;
                } else {
                    audio_halt_tune();
                    fade_to_black();
                    gGameSetup.phase = 2;
                }
            }
        }
        break;
    case 2:
        if (race_flag_get(RACE_FADE_DONE)) {
#ifndef VERSION_PROTO
            gRaceRegs.groundMinX = 0;
            gRaceRegs.groundMinZ = 0;
            gRaceRegs.groundMaxX = 0;
            gRaceRegs.groundMaxZ = 0;
#endif
            fade_to_normal();
            gFrameCount = (gFrameCount & ~4) | 1;
            gGameSetup.phase = 4;
            camera_race_start(2);
            music_request(8, 0);
            data->timer = 160;
        }
        break;
    case 4:
        if (race_flag_get(RACE_FADE_DONE) && race_flag_get(6))
            race_flag_clear(6);
        if (data->timer > 0) {
            data->timer -= 2;
        } else {
            gGameSetup.phase = 5;
            data->timer = 80;
            gamesfx_play(300, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(30), 0);
        }
        break;
    case 5:
        if (data->timer > 0) {
            data->timer -= 2;
        } else {
            gGameSetup.phase = 6;
            data->timer = 40;
            race_flag_set(RACE_BLANK);
            race_flag_clear(6);
            gFrameCount |= 1 << 6;
            gamesfx_play(0x103, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(31), 0);
        }
        break;
    case 6:
        if (data->timer > 0) {
            data->timer -= 2;
        } else {
            music_request(gLevelHeaders[gGameSetup.level].raceMusic, 0);
            gGameSetup.clock = 0;
            gGameSetup.phase = 7;
#ifdef VERSION_PROTO
            if (gGameSetup.variant == 2)
                racer_ai_drive(gRacerObjects[gLocalPlayerIndex]);
#endif
        }
        break;
    case 7:
#ifndef VERSION_PROTO
        if (gGameSetup.clock == 15)
            gamesfx_play(0x104, 127, 0x10000, 1, -1, 0);
#endif
        gGameSetup.clock++;
        break;
    case 8:
        if (data->timer > 0) {
            data->timer -= 2;
            if (data->timer <= 0) {
                data->timer = 45;
                if (gGameSetup.mode == 2) {
                    if (gGameSetup.place[gLocalPlayerIndex] != 0)
                        music_request(11, 1);
                    else if (gGameSetup.coins > 0)
                        music_request(9, 1);
                    else
                        music_request(11, 1);
                } else if (gGameSetup.place[gLocalPlayerIndex] <= 3) {
                    if (gGameSetup.place[gLocalPlayerIndex] == 0)
                        music_request(9, 1);
                    else
                        music_request(10, 1);
                } else {
                    music_request(11, 1);
                }
                gGameSetup.phase = 9;
            }
        }
        break;
    case 9:
        if (data->timer > 0) {
            data->timer -= 2;
            if (gRaceParams.mode != 2 && data->timer <= 0)
                play_place_speech(gGameSetup.place[gLocalPlayerIndex]);
        }
        if (music_current() < 0)
            music_request(3, 0);
        ready = 0;
        for (player = 0; player < gRacePlayerCount; player++) {
#ifdef VERSION_PROTO
            if (((struct RacerData *)gRacerObjects[player]->data)->finished)
                ready++;
            if (gPlayerRacePhase[player] != 9) {
                ready = 0;
                break;
            }
#else
            if (gPlayerRacePhase[player] == 9)
                ready++;
#endif
        }
        if (ready == gRacePlayerCount && (gRaceKeysPressed & 0x30F)) {
            race_flag_set(6);
#ifndef VERSION_PROTO
            gFadeBrightness = 16;
#endif
            fade_to_black();
            for (plane = 0; plane < gGameSetup.racerCount; plane++) {
                struct RacerData *info = gRacerObjects[plane]->data;

                if (!info->finished) {       /* still flying: guess the time */
                    const struct TrackNode *line, *next;
                    s32 laps, node, count, distance, time, m;

                    laps = 3 - info->lap;
                    node = info->trackNode;
                    count = gTrackNodeCount - node - 1;
                    count += laps * gTrackNodeCount;
                    distance = info->nodeDistance;
                    line = &gTrackNodes[gTrackNodes[node].next];
                    next = &gTrackNodes[line->next];
                    for (m = 0; m < count; m++) {
                        distance += node_distance(next, line->x << 8, line->z << 8);
                        line = next;
                        next = &gTrackNodes[next->next];
                    }
                    time = MONITOR(obj)->clock + signed_div(-distance, 960);
                    info->finished = 1;
                    gGameSetup.place[info->racer] = gGameSetup.currentPlace[info->racer];
                    gGameSetup.racer[info->racer].lapMarks[info->lap - 1] = time;
                }
            }
            gGameSetup.phase = 10;
        }
        break;
    case 10:
        if (race_flag_get(RACE_FADE_DONE))
            race_flag_set(RACE_FINISHED);
        break;
    }
}
