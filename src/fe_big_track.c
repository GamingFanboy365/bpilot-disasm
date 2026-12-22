/* The track select page */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define ROW_WIDTH 130
#define WIPE_SHAPE 1
#define PICTURE_FADE_OUT() (gFe->bgFade = 9)
#define CUE_ROW 1
#define CUE_ENTER 4
#define CUE_CANCEL 3
#else
#define ROW_WIDTH 145
#define WIPE_SHAPE 0
#define PICTURE_FADE_OUT() fe_windows_fade_out()
#define CUE_ROW 18
#define CUE_ENTER 3
#define CUE_CANCEL 4
#endif

extern const s32 gCupNameTextsGrunty[4];
extern const s32 gCupNameTextsBottles[4];
extern const struct FePos gTrackRowPositions[4];
extern const s32 gTrackRowSlides[4][2];
extern const s32 gTrackSelectJiggyX[6];
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern s32 course_is_open(s32 course) PURE;
extern void course_records_create(s32 noPanel);
extern void course_records_draw(s32 hideLast);
extern void music_unmute(void);
extern void tracksel_highlight_update(s32 track);

s32 tracksel_update(s32 nextState, s32 leaveKind)
{
    struct FeButton *button;
    s32 i, track, row, jiggy;
    s32 done = 0;
    s32 ret = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        switch (gGameMode.gameType) {
        case 0:
            gFe->cupOpponentShown = 0;
            break;
        case 3:
            fe_bg_request(0, 1);
            gFe->cupOpponentShown = 0;
            if (spr_res_is_compressed(SPRITE_ID(97)) && !spr_res_is_loaded(SPRITE_ID(97)))
                spr_res_load(SPRITE_ID(97));
            spr_res_set_shared(SPRITE_ID(97));
            spr_res_set_shared(SPRITE_ID(106));
            {
            s32 n;
            for (n = 0; n < 6; n++) {
                struct FeButton *button = &gFe->trackJiggies[n];
                button->panel.sprite = spr_create(SPRITE_ID(97));
                spr_set_layer(button->panel.sprite, 30, 1);
                button->panel.x = gTrackSelectJiggyX[n];
                button->panel.y = 140;
                button->panel.slideFrom = 1;
                button->panel.slideDelay = 0;
                button->text.sprite = spr_create(SPRITE_ID(106));
                spr_set_layer(button->text.sprite, 25, 1);
                button->text.x = button->panel.x - 1;
                button->text.y = button->panel.y - 1;
                button->text.slideFrom = 1;
                button->text.slideDelay = 0;
                spr_set_scale(button->text.sprite, 0x58, 0x58, 0);
            }
            }
            break;
        case 2:
            if (!gLinkMode) {
                course_records_create(1);
#ifndef VERSION_PROTO
                fe_bg_request(3, 0);
#endif
            }
#ifdef VERSION_PROTO
            fe_bg_request(3, 0);
#endif
            gFe->cupOpponentShown = 0;
            break;
        }
        fe_title_bar_create(9, 4, 3, 0);
        fe_slide_setup(35, 8, 8);
        {
        struct FeButton *button = &gFe->trackTitle;
        button->text.sprite = text_sprite_create(fe_get_mode_class() == 1 ? gCupNameTextsGrunty[gGameMode.cup] : gCupNameTextsBottles[gGameMode.cup], 2);
        spr_set_layer(button->text.sprite, 22, 1);
        button->text.x = 120 - (gTextWidth >> 1);
        button->text.y = 31;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 13;
        if (spr_res_is_compressed(SPRITE_ID(45)) && !spr_res_is_loaded(SPRITE_ID(45)))
            spr_res_load(SPRITE_ID(45));
        spr_res_set_shared(SPRITE_ID(45));
        button->panel.sprite = spr_create(SPRITE_ID(31));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 120;
        button->panel.y = 42;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 13;
        spr_set_palette(button->panel.sprite, 36);
        }
        for (i = 0; i < 4; i++) {
            button = &gFe->battleMaps[i];
            if (gGameMode.track == i)
                button->text.sprite = text_sprite_create(track_name_text_get(i), 0x1001);
            else if (course_is_open(course_id_get(i)))
                button->text.sprite = text_sprite_create(track_name_text_get(i), 1);
            else
                button->text.sprite = text_sprite_create(77, 1);
            spr_set_layer(button->text.sprite, 22, 1);
            button->text.x = 120 - (gTextWidth >> 1);
            button->text.y = gTrackRowPositions[i].y - 8;
            button->text.flags = 0;
            button->text.slideFrom = gTrackRowSlides[i][0];
            button->text.slideDelay = gTrackRowSlides[i][1];
            button->panel.sprite = spr_create(panel_sprite_by_width_2(ROW_WIDTH));
            spr_set_layer(button->panel.sprite, 30, 1);
            button->panel.x = gTrackRowPositions[i].x + (ROW_WIDTH + 16) / 2;
            button->panel.y = gTrackRowPositions[i].y;
            button->panel.flags = 0;
            button->panel.slideFrom = gTrackRowSlides[i][0];
            button->panel.slideDelay = gTrackRowSlides[i][1];
        }
#ifdef VERSION_PROTO
        if (gGameMode.feReturn == 3) {
#else
        if (gGameMode.feReturn == 3 || gFe->trackWipe != 0) {
            gFe->trackWipe = 0;
#endif
            if (!gLinkMode && gGameMode.gameType == 2)
                gFe->windowFlags = 1;
            gGameMode.feReturn = 0;
            wipe_start_full(WIPE_SHAPE, 1);
            gFe->slideTimer = 0;
            gFe->step = 1;
        } else {
            gFe->step = 2;
        }
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gFe->step = 2;
        break;
    case 2:
        if (counter_anim_update())
            gFe->step = 3;
        break;
    case 3:
        if (gFe->slideTimer == 0) {
#ifndef VERSION_PROTO
            music_unmute();
#endif
            if (!gLinkMode && gGameMode.gameType == 2)
                gFe->windowFlags = 1;
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[0]) {
        case 1:
#ifdef VERSION_PROTO
            gFe->soundCue = CUE_ROW;
#endif
            if (gGameMode.track == 0)
                track = 3;
            else
                track = gGameMode.track - 1;
#ifdef VERSION_PROTO
            if (course_is_open(course_id_get(track)))
                tracksel_highlight_update(track);
#else
            if (course_is_open(course_id_get(track))) {
                gFe->soundCue = CUE_ROW;
                tracksel_highlight_update(track);
            } else {
                gFe->soundCue = 25;
            }
#endif
            break;
        case 2:
#ifdef VERSION_PROTO
            gFe->soundCue = CUE_ROW;
#endif
            track = gGameMode.track == 3 ? 0 : gGameMode.track + 1;
#ifdef VERSION_PROTO
            if (course_is_open(course_id_get(track)))
                tracksel_highlight_update(track);
#else
            if (course_is_open(course_id_get(track))) {
                gFe->soundCue = CUE_ROW;
                tracksel_highlight_update(track);
            } else {
                gFe->soundCue = 25;
            }
#endif
            break;
        case 5:
        case 6:
            gFe->soundCue = CUE_ENTER;
            if (leaveKind == 3)
                wipe_start_full(WIPE_SHAPE, 0);
            gFe->step = STEP_LEAVE;
            break;
        case 7:
            gFe->soundCue = CUE_CANCEL;
            if (gGameMode.gameType == 2)
                PICTURE_FADE_OUT();
            for (i = 0; i < 4; i++) {
                button = &gFe->battleMaps[i];
                button->text.slideFrom = 4;
                button->panel.slideFrom = 3;
            }
            gFe->trackTitle.text.slideFrom = 2;
            gFe->trackTitle.text.slideDelay = 15;
            gFe->trackTitle.panel.slideFrom = 2;
            gFe->trackTitle.panel.slideDelay = 15;
            gFe->step = STEP_BACK;
            break;
        case 8:
            if (gGameMode.gameType == 2)
                PICTURE_FADE_OUT();
            gFe->step = STEP_ASK_RETURN;
            break;
        }
        break;
    case STEP_LEAVE:
        done = fe_leave_wipe_update(leaveKind);
        break;
    case STEP_BACK:
        done = fe_slide_out(35, 1);
        break;
    case STEP_ASK_RETURN:
        done = fe_slide_out(20, 1);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gGameMode.gameType == 3) {
            if (spr_res_is_compressed(SPRITE_ID(97)) && spr_res_is_loaded(SPRITE_ID(97)))
                spr_res_free(SPRITE_ID(97));
        }
        fe_goto_state(nextState);
        ret = 1;
    } else {
        fe_item_draw2(&gFe->trackTitle);
        for (row = 0; row < 4; row++) {
            struct FeButton *item = &gFe->battleMaps[row];
            if (gGameMode.track == row) {
                text_sprite_wave_on(item->text.sprite);
                spr_set_palette(item->panel.sprite, 36);
            } else {
                spr_set_palette(item->panel.sprite, 33);
            }
            fe_item_draw2(item);
        }
        if (gGameMode.gameType == 2) {
            if (!gLinkMode)
                course_records_draw(1);
        } else if (gGameMode.gameType == 3) {
            for (jiggy = 0; jiggy < 6; jiggy++) {
                struct FeButton *item = &gFe->trackJiggies[jiggy];
                if (gSave.jiggies[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.jiggyClass] > jiggy)
                    item->text.flags &= ~0x40;
                else
                    item->text.flags |= 0x40;
                fe_item_draw2(item);
            }
        }
    }
    return ret;
}
