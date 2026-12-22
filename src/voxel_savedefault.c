/* Default times and the save data of a new game */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

struct GameTime {
    s32 minutes;
    s32 seconds;
};

extern const struct GameTime gTargetRaceTimes[16][2];
extern const struct GameTime gTargetLapTimes[16][2];
extern const s32 gDefaultInitialsBottles[3];
extern const s32 gDefaultInitialsGrunty[3];

extern void save_flags_clear(void);

void save_defaults(void)
{
    s32 i, j, n;
    u8 swap;

    save_flags_clear();
    gSaveData.musicVolume = 0xB3;
    gSaveData.sfxVolume = 0xC8;
    gSaveData.randSeed = 1;
    gSaveData.randSeedLink = 1;
    for (i = 0; i < 16; i++) {
        gSaveData.jiggies[i][0] = 0;
        gSaveData.jiggies[i][1] = 0;
        gSaveData.raceRecords[i][0] = time_to_frames(&gTargetRaceTimes[i][0]);
        gSaveData.raceRecords[i][1] = time_to_frames(&gTargetRaceTimes[i][1]);
        gSaveData.lapRecords[i][0] = time_to_frames(&gTargetLapTimes[i][0]);
        gSaveData.lapRecords[i][1] = time_to_frames(&gTargetLapTimes[i][1]);
        for (j = 0; j < 3; j++) {
            gSaveData.lapRecordNames[i][0][j] = gDefaultInitialsBottles[j];
            gSaveData.lapRecordNames[i][1][j] = gDefaultInitialsGrunty[j];
            gSaveData.raceRecordNames[i][0][j] = gDefaultInitialsBottles[j];
            gSaveData.raceRecordNames[i][1][j] = gDefaultInitialsGrunty[j];
        }
    }
    gSaveData.cheatoPages = 0;
    for (i = 0; i < 10; i++)
        gSaveData.trophies[i] = 25;
    for (i = 0; i < 10; i++)
        gSaveData.trophyPlaces[i] = i;
    for (i = 0; i < 10; i++) {
        n = rand(10);
        swap = gSaveData.trophyPlaces[i];
        gSaveData.trophyPlaces[i] = gSaveData.trophyPlaces[n];
        gSaveData.trophyPlaces[n] = swap;
    }
    for (i = 0; i < 9; i++)
        gSaveData.rosettePlaces[i] = i;
    for (i = 0; i < 9; i++) {
        n = rand(9);
        swap = gSaveData.rosettePlaces[i];
        gSaveData.rosettePlaces[i] = gSaveData.rosettePlaces[n];
        gSaveData.rosettePlaces[n] = swap;
    }
    for (i = 0; i < 9; i++)
        save_flag_clear(0x64 + i);
    save_flag_set(0x64);
    save_flag_set(0x65);
    save_flag_set(0x66);
    save_flag_set(0x67);
    save_flag_set(0x6D);
    save_flag_clear(0x6E);
    save_flag_clear(0x6F);
    save_flag_clear(0x70);
    save_flag_set(0x71);
    save_flag_clear(0x72);
    save_flag_clear(0x73);
    save_flag_clear(0x74);
    save_flag_set(0x75);
    save_flag_clear(0x76);
    save_flag_clear(0x77);
    save_flag_clear(0x78);
    for (i = 0x84; i < 0x8E; i++)
        save_flag_clear(i);
    for (i = 0x8E; i < 0x97; i++)
        save_flag_clear(i);
}
#endif
