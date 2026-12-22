/* Start of the front end: resets struct Fe and takes over the results of the race */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define PALETTE_TINT_1 0x8C
#define PALETTE_TINT_2 0x92
#define ROSETTE_LOOPS 9
#else
#define PALETTE_TINT_1 0x8F
#define PALETTE_TINT_2 0x95
#define ROSETTE_LOOPS 10
#endif

struct RaceResults {
    s32 place[8];
    s32 lapMarks[8][10];
    s32 ending;                 /* 0x160: 3 quit, 4 link error */
    s32 linkError;
    u8 pages;
    u8 notes;                   /* 0x169: one bit for each note */
};

struct GameSetup {
#ifdef VERSION_PROTO
    u8 unk0[0x9C];
#else
    u8 unk0[0x38];
#endif
    u8 place[8];
};

extern struct RaceResults gRaceResults;
extern struct GameSetup gGameSetup;

extern void pal_res_unpack(s32 id, u16 *dst);
extern void music_play_track(s32 track);
extern void music_volume_set(s32 volume);
extern void sfx_volume_set(s32 volume);
extern void music_play(s32 track);
extern void music_set_volume(s32 volume);

void fe_init(void)
{
    u16 palette[256];
    u16 n, color;
    s32 i, j, k, m, best;

    gFe->nextState = gGameMode.state;
    gFe->unkDC = 0;
    gFe->phase = 0;
    gFe->phaseNew = 1;
    fe_slide_setup(30, 8, 8);
    gFe->actionWait[0] = 0;
    gFe->actionWait[1] = 0;
    gFe->actionWait[2] = 0;
    gFe->actionWait[3] = 0;
    *(s32 *)gFe->unk148 = 0;
    for (k = 0; k < 4; k++) {
        gFe->scroll[k].x = 0;
        gFe->scroll[k].y = 0;
    }
    gFe->bgFade = 0;
    gFe->brightness = 0x100;
    gFe->soundCue = 0;
    gFe->cueSound = -1;
    gFe->wipeOpen = 0;
#ifdef VERSION_PROTO
    gFe->wipeStarted = 0;
#endif
    if (fe_get_mode_class() == 1)
        gFe->bgTint = 0x100;
    else
        gFe->bgTint = 0;
    pal_res_unpack(PALETTE_TINT_1, palette);
    for (n = 0; n < 16; n++) {
        color = palette[0xF0 + n];
        gFe->bgColors[n][0] = color & 0x1F;
        gFe->bgColors[n][1] = (color >> 5) & 0x1F;
        gFe->bgColors[n][2] = (color >> 10) & 0x1F;
    }
    pal_res_unpack(PALETTE_TINT_2, palette);
    for (n = 0; n < 16; n++) {
        color = palette[0xF0 + n];
        gFe->bgColors2[n][0] = color & 0x1F;
        gFe->bgColors2[n][1] = (color >> 5) & 0x1F;
        gFe->bgColors2[n][2] = (color >> 10) & 0x1F;
    }
    switch (gGameMode.state) {
    case 8:
    case 15:
    case 18:
#ifndef VERSION_PROTO
    case 20:
#endif
    case 29:
    case 34:
    case 43:
    case 53:
    case 54:
        gFe->keepWindow = 1;
        break;
    default:
        gFe->keepWindow = gRaceResults.ending == 3;
        break;
    }
    if (fe_get_mode_class() == 1)
        gFe->bgTint = 0x100;
    else
        gFe->bgTint = 0;
    gFe->titleChoice = 0;
    gFe->cupOpponentShown = 1;
    gFe->speechBox = 0;
    gFe->speechFrame = 0;
    gFe->autosaveStep = 0;
    gFe->returnState = -1;
#ifndef VERSION_PROTO
    gFe->unkE14 = 0;
#endif
    for (i = 0; i < 4; i++)
        gFe->action[i] = 0;
    for (i = 0; i < ROSETTE_LOOPS; i++)
        gFe->rosettesShown[i] = 1;
    for (i = 0; i < 10; i++)
        gFe->trophiesShown[i] = 1;
    gFe->windows[1] = NULL;
    gFe->windows[0] = NULL;
    if (spr_res_is_compressed(SPRITE_ID(84)) && !spr_res_is_loaded(SPRITE_ID(84)))
        spr_res_load(SPRITE_ID(84));
    if (spr_res_is_compressed(SPRITE_ID(85)) && !spr_res_is_loaded(SPRITE_ID(85)))
        spr_res_load(SPRITE_ID(85));
    if (spr_res_is_compressed(SPRITE_ID(98)) && !spr_res_is_loaded(SPRITE_ID(98)))
        spr_res_load(SPRITE_ID(98));

    best = -1;
    for (j = 0; j < gGameMode.racerCount; j++) {
        if (gRaceResults.place[j] == 0) {
            best = gRaceResults.lapMarks[j][gGameMode.lapCount - 1];
            break;
        }
    }
    for (j = 0; j < gGameMode.racerCount; j++) {
        gGameMode.racers[j].place = gRaceResults.place[j];
        gGameMode.racers[j].behind = gRaceResults.lapMarks[j][gGameMode.lapCount - 1] - best;
        gGameMode.racers[j].finished = 1;
    }
    gGameMode.lapTimes[0] = gRaceResults.lapMarks[gGameMode.myLinkId][0];
    for (i = 1; i < gGameMode.lapCount; i++)
        gGameMode.lapTimes[i] = gRaceResults.lapMarks[gGameMode.myLinkId][i]
            - gRaceResults.lapMarks[gGameMode.myLinkId][i - 1];
    gGameMode.raceTime = gRaceResults.lapMarks[gGameMode.myLinkId][gGameMode.lapCount - 1];
    switch (gGameMode.mode) {
    case 0x100:
        gGameMode.feReturn = 3;
        break;
    case 1:
    case 4:
        if (gRaceResults.ending == 3)
            gGameMode.feReturn = 3;
        break;
    case 8:
        gGameMode.jiggyPages = gRaceResults.pages;
        if (gRaceResults.ending == 3)
            gGameMode.feReturn = 3;
        else if (gRaceResults.place[gGameMode.myLinkId] == 0)
            gGameMode.feReturn = 1;
        else
            gGameMode.feReturn = 2;
        break;
    case 2:
        if (gLinkMode) {
            if (gRaceResults.ending == 3)
                gGameMode.feReturn = 3;
            for (m = 0; m < gGameMode.playerCount; m++)
                gGameMode.racers[m].place = gGameSetup.place[m];
        } else if (gRaceResults.ending == 3) {
            gGameMode.feReturn = 3;
        } else if (gGameSetup.place[gGameMode.myLinkId] == gGameMode.myLinkId) {
            gGameMode.feReturn = 1;
        } else {
            gGameMode.feReturn = 2;
        }
        break;
    }
    gGameMode.notes = (gRaceResults.notes & 1) + ((gRaceResults.notes & 2) >> 1)
        + ((gRaceResults.notes & 4) >> 2) + ((gRaceResults.notes & 8) >> 3);
    if (gRaceResults.ending == 4) {
        gGameMode.state = 63;
        gFe->nextState = 63;
    }
#ifdef VERSION_PROTO
    music_play(28);
    music_set_volume(70);
#else
    music_volume_set(gSave.musicVolume);
    sfx_volume_set(gSave.sfxVolume);
    music_play_track(28);
#endif
}
