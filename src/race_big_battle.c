/* The battle: scores, who is out, and its phases from the flyby to the result */
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"
#include "gamesfx.h"


struct BattleMonitorData {
    s32 timer;
    s32 clock;
};

#define BATTLE(obj) ((struct BattleMonitorData *)(obj)->data)
#define RACER_DATA(obj) ((struct RacerData *)(obj)->data)

void sort_scores_order(s32 *scores, s32 *order);
void racer_battle_out(struct Object *racer);
void camera_race_start(s32 mode);
void fade_update(void);

void act_battle_monitor(struct Object *obj)
{
    s32 scores[8];
    s32 order[8];
    s32 times[8];
    s32 places[8];
    s32 i, j, left;
#ifndef VERSION_PROTO
    s32 out;
#endif
    struct Object *racer;

    if ((u32)gGameSetup.phase > 6)
        BATTLE(obj)->clock += 2;
    if ((u32)gGameSetup.phase <= 7) {
        for (i = 0; i < gGameSetup.racerCount; i++) {
            racer = gRacerObjects[i];
            scores[i] = RACER_DATA(racer)->energy;
        }
        sort_scores_order(scores, order);
        for (i = 0; i < gGameSetup.racerCount; i++)
            gGameSetup.ranking.order[i] = order[i];
        for (i = 0; i < gGameSetup.racerCount; i++)
            gGameSetup.currentPlace[order[i]] = i;
        left = 0;
#ifndef VERSION_PROTO
        out = 0;
#endif
        for (i = 0; i < gRacePlayerCount; i++) {
            racer = gRacerObjects[i];
            if (!bit_get(RACER_DATA(racer)->flags, 18 /* RACER_OUT */)) {
                if (RACER_DATA(racer)->energy <= 0) {
                    RACER_DATA(racer)->finished = 1;
                    racer_battle_out(racer);
#ifndef VERSION_PROTO
                    if (RACER_DATA(racer)->racer == gLocalPlayerIndex)
                        out = 1;
#endif
                } else {
                    gGameSetup.racer[RACER_DATA(racer)->racer].battleTime = BATTLE(obj)->clock;
                    left++;
                }
            }
        }
        if (left == 1)
            gGameSetup.phase = 8;
#ifndef VERSION_PROTO
        if (out && gGameSetup.phase != 8)
            obj_initialise(obj_new(66), 0);
#endif
    }
    fade_update();
    switch (gGameSetup.phase) {
    case 0:
        fade_to_normal();
        obj_initialise(obj_new(7), 0);
        camera_race_start(1);
        gGameSetup.phase = 1;
        music_play_if_changed(7);
        break;
    case 1:
        if (race_flag_get(RACE_FADE_DONE) && (gRaceKeysPressed & 9)) {
            audio_halt_tune();
            fade_to_black();
            gGameSetup.phase = 2;
        }
        break;
    case 2:
        if (race_flag_get(RACE_FADE_DONE)) {
            fade_to_normal();
            gFrameCount = (gFrameCount & ~4) | 1;
            gGameSetup.phase = 4;
            camera_race_start(2);
            music_play_if_changed(8);
        }
        break;
    case 4:
        if (race_flag_get(RACE_FADE_DONE))
            race_flag_clear(6);
        if (BATTLE(obj)->timer <= 0) {
            gGameSetup.phase = 5;
            BATTLE(obj)->timer = 80;
#ifndef VERSION_PROTO
            gamesfx_play(300, 127, 0x10000, 1, -1, 0);
#endif
            obj_initialise(obj_new(30), 0);
        } else {
            BATTLE(obj)->timer -= 2;
        }
        break;
    case 5:
        if (BATTLE(obj)->timer <= 0) {
            gGameSetup.phase = 6;
            BATTLE(obj)->timer = 40;
            race_flag_set(RACE_BLANK);
            gFrameCount |= 1 << 6;
            gamesfx_play(0x103, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(31), 0);
        } else {
            BATTLE(obj)->timer -= 2;
        }
        break;
    case 6:
        if (BATTLE(obj)->timer <= 0) {
            music_request(gLevelHeaders[gGameSetup.level].raceMusic, 0);
            gGameSetup.phase = 7;
        } else {
            BATTLE(obj)->timer -= 2;
        }
        break;
    case 8:
        for (j = 0; j < gGameSetup.racerCount; j++)
            times[j] = gGameSetup.racer[j].battleTime;
        sort_scores_order(times, places);
        for (j = 0; j < gGameSetup.racerCount; j++)
            gGameSetup.place[places[j]] = j;
        obj_initialise(obj_new(57), 0);
        if (gGameSetup.place[gLocalPlayerIndex] <= 3) {
            if (gGameSetup.place[gLocalPlayerIndex] == 0)
                music_play_if_changed(9);
            else
                music_play_if_changed(10);
        } else {
            music_play_if_changed(11);
        }
        gGameSetup.phase = 9;
        BATTLE(obj)->timer = 60;
        break;
    case 9:
        if (BATTLE(obj)->timer <= 0) {
            if (music_current() < 0)
                music_play_if_changed(3);
            if (!race_flag_get(6))
                race_flag_set(6);
            if (gRaceKeysPressed & 0x30F) {
                fade_to_black();
                gGameSetup.phase = 10;
            }
        } else {
            BATTLE(obj)->timer -= 2;
        }
        break;
    case 10:
        if (race_flag_get(RACE_FADE_DONE))
            race_flag_set(RACE_FINISHED);
        break;
    }
}
