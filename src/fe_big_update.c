/* One frame of the front end: opens and closes the pages, runs the current one, plays its sound */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define PHASE_CLOSE 2
#else
#define PHASE_CLOSE 4
#endif

struct Cube {
    s32 state;                  /* 0 waiting, 2 falling, 3 at its place */
    s32 sprite;
    s32 delay;
    s32 y;                      /* 8.8 */
    s32 targetY;
    s32 speed;
    s32 acceleration;
    s32 maxSpeed;
};

struct CubeColumn {
    s32 delay;
    s32 x;
    struct Cube cubes[4];
};

struct CubeWipe {
    s32 unk0;
    struct CubeColumn columns[6];
};

extern struct CubeWipe *gCubeWipe;
extern const s32 gCharCheerVoices[9][2];
extern const s32 gCharSelectVoices[9][2];
extern const u8 gLinkSyncNewPage[];

extern s32 fe_bg_crossfade_update(void);
extern void fe_read_actions(s32 player, s32 linked);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 link_player_count_wrapper(void);
extern u32 link_my_id_wrapper(void);
extern u32 link_get_errors_wrapper(void);
extern void link_reset_sync_wrapper(void);
extern s32 link_sync_name_strict(const u8 *name);

void fe_update(void)
{
    s32 phase = gFe->phase;
    s32 i, j;
    s32 done;

    fe_bg_crossfade_update();
    if (gFe->phaseNew) {
        gFe->phaseNew = 0;
        switch (gFe->phase) {
        case 0:
            if (gLinkMode) {
                gGameMode.myLinkId = link_my_id_wrapper();
                gGameMode.playerCount = link_player_count_wrapper();
                if (link_get_errors_wrapper()) {
                    gFe->nextState = 63;
                } else {
                    link_reset_sync_wrapper();
#ifndef VERSION_PROTO
                    link_sync_name_strict(gLinkSyncNewPage);
#endif
                }
            } else {
                gGameMode.myLinkId = 0;
                gGameMode.playerCount = 1;
            }
            gFe->slideTimer = 30;
            *(s32 *)gFe->unk148 = 0;
            gFe->actionRepeat = 12;
            gFe->titleShown = 0;
            gFe->footerShown = 0;
            if (gFe->keepWindow)
                gFe->keepWindow = 0;
            else
                REG16(0x04000000) &= ~0x2000;
            gGameMode.state = gFe->nextState;
            gFe->step = 0;
            break;
        case PHASE_CLOSE:
            gFe->titleShown = 0;
            gFe->footerShown = 0;
            gFe->slideTimer = 0;
            *(s32 *)gFe->unk148 = 0;
            break;
        }
    }
    switch (gFe->phase) {
    case 0:
        if (fe_slide_in())
            gFe->phase = 1;
    case 1:
        if (gLinkMode && link_player_count_wrapper() > 0) {
            s32 i;

            for (i = 0; i < link_player_count_wrapper(); i++)
                fe_read_actions(i, 1);
        } else {
            fe_read_actions(0, 0);
        }
        done = 0;
        if (gLinkMode && link_player_count_wrapper() && link_get_errors_wrapper() && gGameMode.state != 63) {
            gFe->nextState = 63;
            done = 1;
        }
        if (!done)
            done = gFeStates[gGameMode.state].update();
        if (gFe->titleShown)
            fe_item_draw2(&gFe->title);
        if (gFe->footerShown)
            fe_item_draw2(&gFe->footer);
        if (done)
            gFe->phase = PHASE_CLOSE;
        break;
    case PHASE_CLOSE:
        if (fe_slide_out(0, 1))
            gFe->phase = 0;
        break;
    }
    switch (gFe->soundCue) {
    case 0:
        break;
#ifdef VERSION_PROTO
    case 1:
        gFe->cueSound = snd_play(0xF1, 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 2:
    case 3:
        gFe->cueSound = snd_play(0xFC, 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 4:
        gFe->cueSound = snd_play(0xB9, 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 5:
        gFe->cueSound = snd_play(0xBA, 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 6:
        gFe->cueSound = snd_play(0xF7, 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 7:
        gFe->cueSound = snd_play(0xF8, 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 8:
        gFe->cueSound = snd_play(gCharSelectVoices[gGameMode.chosenChars[gGameMode.myLinkId]][0], 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 9:
        gFe->cueSound = snd_play(gCharSelectVoices[gGameMode.chosenChars[gGameMode.myLinkId]][1], 0xC0, 0x10000);
        gFe->soundCue = 0;
        break;
    case 10: {
        s32 volume;

        switch (gFe->flyerStep) {
        case 0:
            volume = 0x60;
            break;
        case 2:
            volume = 0xC0;
            break;
        default:
            volume = 0;
            break;
        }
        gFe->cueSound = snd_play(gCharCheerVoices[gGameMode.chosenChars[gGameMode.myLinkId]][rand(2)], volume, 0x10000);
        gFe->soundCue = 0;
        break;
    }
#else
    case 1:
        gFe->cueSound = snd_play(0xF1, 0xC0, 0x10000);
        break;
    case 2:
    case 3:
        gFe->cueSound = snd_play(0xB9, 0xC0, 0x10000);
        break;
    case 4:
        gFe->cueSound = snd_play(0xBA, 0xC0, 0x10000);
        break;
    case 5:
        gFe->cueSound = snd_play(0xF7, 0xC0, 0x10000);
        break;
    case 6:
        gFe->cueSound = snd_play(0xF8, 0xC0, 0x10000);
        break;
    case 7:
        gFe->cueSound = snd_play(gCharSelectVoices[gGameMode.chosenChars[gGameMode.myLinkId]][0], 0xC0, 0x10000);
        break;
    case 8:
        gFe->cueSound = snd_play(gCharSelectVoices[gGameMode.chosenChars[gGameMode.myLinkId]][1], 0xC0, 0x10000);
        break;
    case 9: {
        s32 volume;

        switch (gFe->flyerStep) {
        case 0:
            volume = 0x60;
            break;
        case 2:
            volume = 0xC0;
            break;
        default:
            volume = 0;
            break;
        }
        gFe->cueSound = snd_play(gCharCheerVoices[gGameMode.chosenChars[gGameMode.myLinkId]][rand(2)], volume, 0x10000);
        break;
    }
    case 10:
        gFe->cueSound = snd_play(0xEE, 0xC0, 0x10000);
        break;
    case 11:
        gFe->cueSound = snd_play(0xEF, 0xC0, 0x10000);
        break;
    case 12:
        gFe->cueSound = snd_play(0x131, 0xC0, 0x10000);
        break;
    case 13:
        gFe->cueSound = snd_play(0x130, 0xC0, 0x10000);
        break;
    case 14:
        gFe->cueSound = snd_play(0x6B, 0xC0, 0x10000);
        break;
    case 15:
        gFe->cueSound = snd_play(0x6E, 0xC0, 0x10000);
        break;
    case 16:
        gFe->cueSound = snd_play(0x6D, 0xC0, 0x10000);
        break;
    case 17:
        gFe->cueSound = snd_play(0x74, 0xC0, 0x10000);
        break;
    case 18:
        gFe->cueSound = snd_play(0xAB, 0xC0, 0x10000);
        break;
    case 19:
        gFe->cueSound = snd_play(0xF1, 0xC0, 0x10000);
        break;
    case 20:
        gFe->cueSound = snd_play(0xAE, 0xC0, 0x10000);
        break;
    case 21:
        gFe->cueSound = snd_play(0x51, 0xC0, 0x10000);
        break;
    case 22:
        gFe->cueSound = snd_play(0x6C, 0xC0, 0x10000);
        break;
    case 23:
        gFe->cueSound = snd_play(0xA0, 0xC0, 0x10000);
        break;
    case 24:
        gFe->cueSound = snd_play(0xF6, 0xC0, 0x10000);
        break;
    case 27:
        gFe->cueSound = snd_play(0xAE, 0xC0, 0x10000);
        break;
    case 26:
        gFe->cueSound = snd_play(0x132, 0xC0, 0x10000);
        break;
    case 25:
        gFe->cueSound = snd_play(0xE0, 0xC0, 0x10000);
        break;
#endif
    }
#ifndef VERSION_PROTO
    gFe->soundCue = 0;
#endif
    if (phase != gFe->phase)
        gFe->phaseNew = 1;
    if (gCubeWipe) {
        for (i = 0; i < 6; i++) {
            for (j = 0; j < 4; j++) {
                struct Cube *cube = &gCubeWipe->columns[i].cubes[j];

                spr_set_pos(cube->sprite, gCubeWipe->columns[i].x << 8, cube->y, 0x80);
            }
        }
    }
}
