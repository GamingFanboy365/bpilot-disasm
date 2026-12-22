/* Front end: states with a shared screen or none of their own */
#include "fe_big.h"

struct RaceParams {
    s32 unk0[2];
    s32 character;
};

extern struct RaceParams gRaceParams;
extern const s32 gWinSequenceNextStates[4];
extern const u16 gDefaultRaceTimes[][4];
extern const u16 gDefaultLapTimes[][4];
extern const u16 gRareRaceTimes[][4];
extern const u16 gRareLapTimes[][4];

extern s32 ghost_keep(void);
extern void ghost_restart(void);

/* The times of the race against the records. A default time beaten gives pages: 10, or 15 for the harder ones */
s32 state_53_timetrial_check_records(void)
{
    s32 i, better;

    fe_open_page(3);
    fe_bg_request(3, 0);
    gFe->bestLap = 0;
    gGameMode.raceTime = 0;
    for (i = 0; i < gGameMode.lapCount; i++) {
        gGameMode.raceTime += gGameMode.lapTimes[i];
        if (gGameMode.lapTimes[i] < gGameMode.lapTimes[gFe->bestLap])
            gFe->bestLap = i;
    }
    gFe->pagesWon = 0;
    if (gGameMode.raceTime < gSave.raceRecords[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.timeTrialClass]) {
        s32 class = fe_get_mode_class();
        s32 course = gGameMode.cup * 4 + gGameMode.track;
        s32 beaten = is_unlocked(0x58)
            ? gSave.raceRecords[course * 2 + class] == time_to_frames(gRareRaceTimes[course * 2 + class])
            : gSave.raceRecords[course * 2 + class] == time_to_frames(gDefaultRaceTimes[course * 2 + class]);

        if (beaten) {
            if (is_unlocked(0x58))
                gFe->pagesWon += 15;
            else
                gFe->pagesWon += 10;
        }
        gFe->newRaceRecord = 1;
        gSave.raceRecords[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.timeTrialClass] = gGameMode.raceTime;
    } else {
        gFe->newRaceRecord = 0;
    }
    if (gGameMode.lapTimes[gFe->bestLap] < gSave.lapRecords[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.timeTrialClass]) {
        s32 class = fe_get_mode_class();
        s32 course = gGameMode.cup * 4 + gGameMode.track;
        s32 beaten = is_unlocked(0x58)
            ? gSave.lapRecords[course * 2 + class] == time_to_frames(gRareLapTimes[course * 2 + class])
            : gSave.lapRecords[course * 2 + class] == time_to_frames(gDefaultLapTimes[course * 2 + class]);

        if (beaten) {
            if (is_unlocked(0x58))
                gFe->pagesWon += 15;
            else
                gFe->pagesWon += 10;
        }
        gFe->newLapRecord = 1;
        gSave.lapRecords[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.timeTrialClass] = gGameMode.lapTimes[gFe->bestLap];
    } else {
        gFe->newLapRecord = 0;
    }
    gFe->step = STEP_LEAVE;
    if (gFe->newRaceRecord || gFe->newLapRecord) {
        if (tt_wins_count(gGameMode.cup) == 4 && !is_unlocked(UNLOCK_ID(0xAA))) {
            gSave.noticeFlags |= 0x10;
            unlock_flag_set(UNLOCK_ID(0xAA));
        }
        gFe->keepWindow = 1;
        fe_goto_state(54);
    } else {
        fe_goto_state(55);
    }
    if (gGameMode.raceTime < gGameMode.bestRaceTime) {
        gGameMode.bestRaceTime = gGameMode.raceTime;
        better = 1;
    } else {
        better = 0;
    }
    if ((is_unlocked(UNLOCK_ID(0xA1)) && gFe->newRaceRecord) || (!is_unlocked(UNLOCK_ID(0xA1)) && better)) {
        if (ghost_keep())
            gGameMode.ghostCharacter = gRaceParams.character;
    } else {
        ghost_restart();
    }
    return 1;
}

s32 state_22_gp_rosette(void)
{
    switch (gGameMode.gpClass) {
    case 0:
    case 1:
        return rosette_page_update(gWinSequenceNextStates[fe_get_mode_class()], -1);
    case 2:
    case 3:
        return rosette_page_update(gWinSequenceNextStates[fe_get_mode_class()], -1);
    }
    return 0;
}

s32 state_57_timetrial_win_page(void)
{
    if (is_unlocked(0x7A))
        return win_page_update(0x1B, 0x3A, 2, 3);
    switch (fe_get_mode_class()) {
    case 0:
        return win_page_update(0x19, 0x3A, 2, 3);
    case 1:
        return win_page_update(0x1A, 0x3A, 2, 3);
    }
    return 0;
}
