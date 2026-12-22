/* Front end: sets up a race */
#include "gba.h"
#include "fe_big.h"

struct GameSetup {
    u8 unk0[0x14];
    s16 raceKind;
#ifdef VERSION_PROTO
    u8 unk16[0x204 - 0x16];
#else
    u8 unk16[0x198 - 0x16];
#endif
    u16 raceRecord;
    u16 lapRecord;
    s32 unk19C;
    u8 raceNumber;
    u8 raceCount;
};

struct RaceParams {
    s32 course;
    s32 racerCount;
    s32 character[8];
    s32 startPlace[8];
    s32 unk48[2];
    s32 mode;
};

extern struct GameSetup gGameSetup;
extern struct RaceParams gRaceParams;
extern u32 gRaceFlags;
extern const s32 gFeCharToRaceChar[];
extern const s32 gCupChampionSeenFlags[4][2];
extern const s32 gCupChampionPages[4][2];

extern void unlock_flag_set(s32 flag);
extern void racer_slot_set(s32 slot, s32 character);
extern s32 link_player_count_wrapper(void);
extern s32 rand(s32 range);
#ifdef VERSION_PROTO
extern u32 rand_sync_get(void);
extern void rand_sync_seed(u32 seed);
#endif
extern void rand_seed_save(void);
extern void rand_seed_restore(void);
extern void ghost_init(void);
extern s32 ghost_exists(void);
extern void ghost_load(const u8 *data, s32 size);
extern void rare_ghost_get(s32 index, const u8 **data, s32 *size);

#ifdef VERSION_PROTO
#define SETUP_JINJO 1
#else
#define SETUP_JINJO 3
#endif

/* next: state after the race, which tells the kind of race too */
s32 race_start(s32 next)
{
    const u8 *ghost;
    s32 ghostSize;
    s8 characters[8];
    s32 i, j, used, character, course;
#ifdef VERSION_PROTO
    s32 seed;
#endif

    fe_windows_close();
    gNextMode = 2;
    gFe->brightness = 0;
    gGameMode.state = next;
    switch (next) {
    case 8:
        gGameMode.mode = 0x100;
        gGameMode.gameType = GAME_TYPE_0;
        gGameSetup.raceKind = 0;
        gGameMode.racerCount = 8;
        gCoursePage = gGameMode.cup * 4 + gGameMode.track + 0x1F;
        break;
    case 15:
        gGameMode.mode = 1;
        gGameMode.gameType = GAME_TYPE_1;
        gGameSetup.raceKind = 0;
        gGameMode.racerCount = 8;
        gCoursePage = gGameMode.cup * 4 + gGameMode.track + 0x1F;
        break;
    case 43:
        gGameMode.mode = 8;
        gGameMode.gameType = GAME_TYPE_3;
        if (fe_get_mode_class() == 1)
            gGameSetup.raceKind = 5;
        else
            gGameSetup.raceKind = 4;
        gGameMode.racerCount = 2;
        gCoursePage = gGameMode.cup * 4 + gGameMode.track + 0x1F;
        break;
    case 53:
        gGameMode.mode = 4;
        gGameMode.gameType = GAME_TYPE_2;
        if (fe_get_mode_class() == 1)
            gGameSetup.raceKind = 1;
        else
            gGameSetup.raceKind = 0;
        gGameMode.racerCount = 1;
        gCoursePage = gGameMode.cup * 4 + gGameMode.track + 0x1F;
        break;
    case 29:
        gGameMode.mode = 1;
        gGameMode.gameType = GAME_TYPE_1;
        gGameSetup.raceKind = SETUP_JINJO;
        gGameMode.racerCount = 8;
        gCoursePage = gSave.courseOrder[gGameMode.track] + 0x1F;
        break;
    case 20:
        gGameMode.mode = 2;
        gGameMode.gameType = GAME_TYPE_1;
        gGameSetup.raceKind = 0;
        gGameMode.racerCount = 2;
        unlock_flag_set(gCupChampionSeenFlags[gGameMode.cup][fe_get_mode_class()]);
        gCoursePage = gCupChampionPages[gGameMode.cup][fe_get_mode_class()];
        break;
    case 0:
        gGameMode.mode = 0x80;
        gGameMode.gameType = GAME_TYPE_1;
        gGameSetup.raceKind = 0;
        gGameMode.racerCount = 8;
        gCoursePage = 0x4B;
        gRaceFlags |= 1 << 16;
        break;
    case 34:
        gGameMode.mode = 1;
        gGameMode.gameType = GAME_TYPE_1;
        gGameSetup.raceKind = 2;
        gGameMode.racerCount = 8;
        gCoursePage = gSave.courseOrder[gGameMode.track] + 0x1F;
        break;
    case 59:
        gGameMode.mode = 4;
        gGameMode.gameType = GAME_TYPE_2;
        if (fe_get_mode_class() == 1)
            gGameSetup.raceKind = 1;
        else
            gGameSetup.raceKind = 0;
        gGameMode.racerCount = gGameMode.playerCount;
        gCoursePage = gGameMode.cup * 4 + gGameMode.track + 0x1F;
        break;
    case 71:
        gGameMode.mode = 2;
        gGameMode.gameType = GAME_TYPE_3;
        gGameSetup.raceKind = 0;
        gGameMode.racerCount = gGameMode.playerCount;
        gCoursePage = gFe->battleMapList.ids[gGameMode.track] + 0x47;
        break;
    }
    if (fe_get_mode_class() == 1 && !(gGameMode.mode & (0x80 | 2)))
        gCoursePage += 16;

    switch (gGameMode.mode) {
    case 0x100:
        gRaceParams.mode = 1;
        if (gLinkMode)
            gRaceParams.mode = 5;
        gGameMode.lapCount = 3;
        gGameMode.racerCount = 8;
#ifdef VERSION_PROTO
        seed = -1;
        if (gLinkMode) {
            seed = rand_sync_get();
            rand_sync_seed(gSave.randSeed);
        }
#else
        if (gLinkMode)
            rand_seed_save();
#endif
        for (i = 0; i < gGameMode.playerCount; i++)
            characters[i] = gGameMode.chosenChars[i];
        for (i = gGameMode.playerCount; i < gGameMode.racerCount; i++) {
            do {
                used = 0;
                if (!gLinkMode && is_unlocked(0x6C))
                    character = rand(9);
                else
                    character = rand(8);
                for (j = 0; j < i; j++) {
                    if (characters[j] == character)
                        used = 1;
                }
            } while (used == 1);
            characters[i] = character;
        }
        for (i = 0; i < gGameMode.racerCount; i++)
            racer_slot_set(i, characters[i]);
        if (gLinkMode)
#ifdef VERSION_PROTO
            rand_sync_seed(seed);
#else
            rand_seed_restore();
#endif
        break;
    case 1:
        gRaceParams.mode = 1;
        if (gLinkMode)
            gRaceParams.mode = 5;
        gGameMode.lapCount = 3;
        gGameMode.racerCount = 8;
        if (gGameMode.track == 0) {
            if (gLinkMode)
                rand_seed_save();
            for (i = 0; i < gGameMode.playerCount; i++)
                characters[i] = gGameMode.chosenChars[i];
            for (i = gGameMode.playerCount; i < gGameMode.racerCount; i++) {
                do {
                    used = 0;
                    if (fe_get_mode_class() == 3) {
                        character = 3;
                        break;
                    }
                    if (!gLinkMode && is_unlocked(0x6C))
                        character = rand(9);
                    else
                        character = rand(8);
                    for (j = 0; j < i; j++) {
                        if (characters[j] == character)
                            used = 1;
                    }
                } while (used == 1);
                characters[i] = character;
            }
            for (i = 0; i < gGameMode.racerCount; i++)
                racer_slot_set(i, characters[i]);
            if (gLinkMode)
                rand_seed_restore();
        } else {
            for (i = 0; i < gGameMode.racerCount; i++)
                gGameMode.racers[i].slot = gGameMode.racerCount - gGameMode.racers[i].place - 1;
        }
        break;
    case 2:
        if (gLinkMode) {
            gRaceParams.mode = 6;
            gGameMode.racerCount = link_player_count_wrapper();
            for (i = 0; i < gGameMode.racerCount; i++)
                racer_slot_set(i, gGameMode.chosenChars[i]);
        } else {
            gRaceParams.mode = 4;
            gGameMode.racerCount = 2;
        }
        gGameMode.lapCount = 0;
        if (gLinkMode) {
            for (i = 0; i < gGameMode.racerCount; i++)
                racer_slot_set(i, gGameMode.chosenChars[i]);
        } else {
            racer_slot_set(0, gGameMode.chosenChars[gGameMode.myLinkId]);
            racer_slot_set(1, (s8)default_opponent_get());
        }
        break;
    case 8:
        gGameMode.lapCount = 3;
        gRaceParams.mode = 3;
        gGameMode.racerCount = 2;
        racer_slot_set(0, gGameMode.chosenChars[gGameMode.myLinkId]);
        if (gGameMode.jiggyClass == 1)
            racer_slot_set(1, 5);
        else
            racer_slot_set(1, 8);
        break;
    case 4:
        gRaceParams.mode = 2;
        gGameMode.lapCount = 3;
        if (gLinkMode) {
            gRaceParams.mode = 7;
            gGameMode.racerCount = link_player_count_wrapper();
        } else {
            gGameMode.racerCount = 1;
        }
        if (gLinkMode) {
            for (i = 0; i < gGameMode.racerCount; i++)
                racer_slot_set(i, gGameMode.chosenChars[i]);
        } else {
            racer_slot_set(0, gGameMode.chosenChars[gGameMode.myLinkId]);
        }
        break;
    case 0x80:
        gRaceParams.mode = 1;
        gGameMode.lapCount = 3;
        gGameMode.racerCount = 8;
        for (i = 0; i < gGameMode.racerCount; i++)
            racer_slot_set(i, 0);
        break;
    }

    gRaceParams.course = gCoursePage - 0x1F;
    gRaceParams.racerCount = gGameMode.racerCount;
    for (i = 0; i < gGameMode.racerCount; i++) {
        gRaceParams.character[i] = gFeCharToRaceChar[gGameMode.racers[i].character];
        gRaceParams.startPlace[i] = gGameMode.racers[i].slot;
    }
    gGameSetup.raceCount = 0;
    switch (gGameMode.gameType) {
    case GAME_TYPE_1:
        gGameSetup.raceNumber = gGameMode.track + 1;
        gGameSetup.raceCount = class_race_count(fe_get_mode_class());
        break;
    case GAME_TYPE_2:
        course = gCoursePage - 0x1F;
        if (fe_get_mode_class() == 1)
            course -= 16;
        gGameSetup.lapRecord = gSave.lapRecords[course * 2 + fe_get_mode_class()];
        gGameSetup.raceRecord = gSave.raceRecords[course * 2 + fe_get_mode_class()];
#ifndef VERSION_PROTO
        if (!gLinkMode) {
#endif
            if (gRaceParams.course != gGameMode.ghostCourse) {
                ghost_init();
                gGameMode.bestRaceTime = 999999;
            }
            if (is_unlocked(UNLOCK_ID(161)) && !ghost_exists()) {
                rare_ghost_get(gRaceParams.course, &ghost, &ghostSize);
                ghost_load(ghost, ghostSize);
                gRaceParams.character[1] = 8;
            } else {
                gRaceParams.character[1] = gGameMode.ghostCharacter;
            }
            gGameMode.ghostCourse = gRaceParams.course;
#ifndef VERSION_PROTO
        }
#endif
        break;
    }
    return 0;
}
