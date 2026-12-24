/* Default times and the save data of a new game */
#include "frontend.h"

struct GameTime {
    s32 minutes;
    s32 seconds;
};

extern const struct GameTime gRareRaceTimes[16][2];
extern const struct GameTime gRareLapTimes[16][2];
extern const struct GameTime gDefaultRaceTimes[16][2];
extern const struct GameTime gDefaultLapTimes[16][2];
extern const s32 gBottlesRecordNameLetters[3];
extern const s32 gGruntyRecordNameLetters[3];

extern s32 is_unlocked(s32 id);
extern void unlock_flags_clear(void);
extern void unlock_flag_set(s32 id);
extern void unlock_flag_clear(s32 id);

s32 time_to_frames(const void *time)
{
    const struct GameTime *t = time;

    return t->minutes * 3600 + t->seconds * 60;
}

/* All race and lap records of a class are better than the default (or Rare) times */
s32 all_times_beaten(s32 class)
{
    s32 rare = is_unlocked(0x58);
    s32 beaten = 1;
    s32 i, race, lap;

    for (i = 0; i < 16; i++) {
        if (rare) {
            race = time_to_frames(&gRareRaceTimes[i][class]);
            lap = time_to_frames(&gRareLapTimes[i][class]);
        } else {
            race = time_to_frames(&gDefaultRaceTimes[i][class]);
            lap = time_to_frames(&gDefaultLapTimes[i][class]);
        }
        if (gSave.raceRecords[i * 2 + class] >= race || gSave.lapRecords[i * 2 + class] >= lap) {
            beaten = 0;
            break;
        }
    }
    return beaten;
}

void save_defaults(void)
{
    s32 i, j;
    u8 swap;

    unlock_flags_clear();
    gSave.musicVolume = 0x80;
    gSave.sfxVolume = 0xC0;
    for (i = 0; i < 16; i++) {
        gSave.jiggies[i * 2] = 0;
        gSave.jiggies[i * 2 + 1] = 0;
        gSave.raceRecords[i * 2] = time_to_frames(&gDefaultRaceTimes[i][0]);
        gSave.raceRecords[i * 2 + 1] = time_to_frames(&gDefaultRaceTimes[i][1]);
        gSave.lapRecords[i * 2] = time_to_frames(&gDefaultLapTimes[i][0]);
        gSave.lapRecords[i * 2 + 1] = time_to_frames(&gDefaultLapTimes[i][1]);
        for (j = 0; j < 3; j++) {
            gSave.lapRecordNames[i * 6 + j] = gBottlesRecordNameLetters[j];
            gSave.lapRecordNames[i * 6 + 3 + j] = gGruntyRecordNameLetters[j];
            gSave.raceRecordNames[i * 6 + j] = gBottlesRecordNameLetters[j];
            gSave.raceRecordNames[i * 6 + 3 + j] = gGruntyRecordNameLetters[j];
        }
    }
    gSave.cheatoPages = 0;
    for (i = 0; i < 10; i++)
        gSave.trophies[i] = TROPHY_BRONZE;    /* not shown until it is won */
    for (i = 0; i < 10; i++)
        gSave.trophyPlaces[i] = i;
    for (i = 0; i < 10; i++) {
        j = rand(10);
        swap = gSave.trophyPlaces[i];
        gSave.trophyPlaces[i] = gSave.trophyPlaces[j];
        gSave.trophyPlaces[j] = swap;
    }
    for (i = 0; i < ROSETTES; i++)
        gSave.rosettePlaces[i] = i;
    for (i = 0; i < 9; i++) {
        j = rand(9);
        swap = gSave.rosettePlaces[i];
        gSave.rosettePlaces[i] = gSave.rosettePlaces[j];
        gSave.rosettePlaces[j] = swap;
    }
    gSave.highestCourse = 0;
    for (i = 0; i <= LAST_UNLOCK_FLAG; i++)
        unlock_flag_clear(i);
    unlock_flag_set(0x64);
    unlock_flag_set(0x65);
    unlock_flag_set(0x66);
    unlock_flag_set(0x67);
    unlock_flag_set(0x6D);
    unlock_flag_set(0x71);
    unlock_flag_set(0x75);
}
