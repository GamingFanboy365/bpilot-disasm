/* Last page of a won Grand Prix: the first three fly past under confetti */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define STEP_WIPE 10
#define SPR_CONFETTI 166
#else
#define STEP_WIPE STEP_LEAVE
#define SPR_CONFETTI 178
#endif

struct WinSprite {
    s16 sprite;
    s32 speed;
};

extern const struct WinSprite gCharWinSprites[];
extern const struct FePos gWinRacerPositions[3];
extern const s32 gWinRacerLayers[3];
extern const s32 gWinSequenceNextStates[4];
extern const u32 gCharWipeShapes[9];
extern const s32 gCharCheerVoices[9][2];

extern void wipe_start_full(s32 shape, s32 direction);
extern void music_play_track(s32 track);
extern void spr_set_frame(s32 sprite, s32 frame);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 rand(s32 range);
extern s32 rand_range(s32 from, s32 to);
extern void results_order_sort(void);
extern void win_sequence_prop_update(s32 i);
extern s32 state_18_gp_boss_result_speech(void);

s32 state_20_gp_win_sequence(void)
{
    struct FeItem *racer, *item, *drop;
    s32 i, j, k, m, page;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        if (gGameMode.feReturn == 2) {
            gGameMode.state = gWinSequenceNextStates[fe_get_mode_class()];
            return state_18_gp_boss_result_speech();
        }
        music_play_track(26);
        switch (fe_get_mode_class()) {
        case 0:
            page = gGameMode.cup + 13;
            break;
        case 1:
            page = gGameMode.cup + 17;
            break;
        default:
            page = -1;
            break;
        }
        fe_open_page(page);
#ifndef VERSION_PROTO
        gGameMode.racers[1].character = gSave.racers[1].character;
        results_order_sort();
#endif
        for (i = 0; i < 3; i++) {
#ifndef VERSION_PROTO
            {
                struct Fe *fe = gFe;

                fe->winChars[i] = -1;
                for (j = 0; j < 8; j++) {
                    if (fe->resultPlaces[j] == i) {
                        fe->winChars[i] = gGameMode.racers[j].character;
                        break;
                    }
                }
            }
#endif
            racer = &gFe->winRacers[i];
#ifdef VERSION_PROTO
            racer->sprite = spr_create(gCharWinSprites[gSave.racers[i].character].sprite);
            spr_set_layer(racer->sprite, 30, 0);
#else
            racer->sprite = spr_create(gCharWinSprites[gFe->winChars[i]].sprite);
            spr_set_layer(racer->sprite, gWinRacerLayers[i], 0);
#endif
            spr_set_frame(racer->sprite, rand(0x1000));
            racer->x = -1;
            racer->y = gWinRacerPositions[i].y << 8;
            racer->flags = 0;
            racer->slideFrom = 0;
            racer->slideDelay = 0;
        }
        for (k = 0; k < 35; k++) {
            item = &gFe->confetti[k];
            switch (rand(8)) {
            case 0:
                item->sprite = spr_create(SPR_CONFETTI);
                break;
            case 1:
            case 2:
                item->sprite = spr_create(SPR_CONFETTI + 1);
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
                item->sprite = spr_create(SPR_CONFETTI + 2);
                break;
            }
#ifdef VERSION_PROTO
            spr_set_layer(item->sprite, 25, 0);
#else
            spr_set_layer(item->sprite, 21, 0);
#endif
            spr_set_frame(item->sprite, rand(4));
            item->flags = 0;
            if (k & 1)
                item->flags = 1;
            item->x = rand(240 << 8);
            item->y = rand(160 << 8);
            item->slideFrom = 0;
            item->slideDelay = 0;
            gFe->confettiSpeeds[k].x = rand_range(-128, 128);
            gFe->confettiSpeeds[k].y = rand_range(32, 256);
            gFe->confettiAnimSpeeds[k] = rand_range(8, 32);
        }
        gFe->winTimer = 0;
#ifndef VERSION_PROTO
        for (i = 0; i < 3; i++)
            gFe->cheerWait[i] = rand(120) + 300;
#endif
        wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in()) {
            snd_play(233, 0xC0, 0x10000);
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
        case 7:
            wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 0);
            gFe->step = STEP_WIPE;
            break;
        }
        break;
    case STEP_WIPE:
        if (wipe_update()) {
            fe_goto_state(22);
            done = 1;
        }
        break;
    }
    fe_bg_scroll_update();
    if (done)
        return 1;
    gFe->winTimer++;
#ifdef VERSION_PROTO
    win_sequence_prop_update(2);
    win_sequence_prop_update(0);
    win_sequence_prop_update(1);
#else
    for (i = 0; i < 3; i++) {
        if (gFe->cheerWait[i] == 0) {
            snd_play(gCharCheerVoices[gFe->winChars[i]][rand(2)], 0xC0, 0x10000);
            gFe->cheerWait[i] = rand(120) + 120;
        } else {
            gFe->cheerWait[i]--;
        }
    }
#endif
    for (m = 0; m < 35; m++) {
        drop = &gFe->confetti[m];
        drop->x += gFe->confettiSpeeds[m].x;
        drop->y += gFe->confettiSpeeds[m].y;
        drop->x = wrap_range(drop->x, 0, 240 << 8);
        drop->y = wrap_range(drop->y, 0, 160 << 8);
        if (gFe->winTimer > 30 && gFe->scroll[0].x < 480 << 8)
            drop->x -= 0x100;
        spr_anim_pingpong(drop->sprite, gFe->confettiAnimSpeeds[m]);
        spr_set_pos(drop->sprite, drop->x, drop->y, drop->flags | 0x80);
    }
#ifndef VERSION_PROTO
    win_sequence_prop_update(2);
    win_sequence_prop_update(1);
    win_sequence_prop_update(0);
#endif
    return 0;
}
