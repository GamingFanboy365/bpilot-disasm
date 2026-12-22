/* The page where the arena of the dogfight is chosen */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define ROW_WIDTH 130
#define WIPE_SHAPE 1
#define CUE_ENTER 4
#define CUE_CANCEL 3
#define PICTURE_FADE_OUT() (gFe->bgFade = 9)
#else
#define ROW_WIDTH 145
#define WIPE_SHAPE 0
#define CUE_ENTER 3
#define CUE_CANCEL 4
#define PICTURE_FADE_OUT() fe_windows_fade_out()
#endif

extern const s32 gBattleMapNames[4];
extern const struct FePos gTrackRowPositions[4];
extern const s32 gTrackRowSlides[4][2];
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void battlesel_highlight_update(s32 map);

s32 state_69_dogfight_map(void)
{
    struct FeButton *button;
    s32 i, previous;
    s32 ret, done;

    done = 0;
    ret = 0;
    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        fe_title_bar_create(9, 4, 3, 0);
        fe_slide_setup(35, 8, 8);
        gFe->battleMapList.count = 0;
        if (is_unlocked(UNLOCK_ID(0xA5))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 0;
            gFe->battleMapList.count++;
        }
        if (is_unlocked(UNLOCK_ID(0xA6))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 1;
            gFe->battleMapList.count++;
        }
        if (is_unlocked(UNLOCK_ID(0xA7))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 2;
            gFe->battleMapList.count++;
        }
        if (is_unlocked(UNLOCK_ID(0xA8))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 3;
            gFe->battleMapList.count++;
        }
        {
            struct FeButton *title = &gFe->trackTitle;

            title->text.sprite = text_sprite_create(49, 2);
            spr_set_layer(title->text.sprite, 22, 1);
            title->text.x = 120 - (gTextWidth >> 1);
            title->text.y = 31;
            title->text.flags = 0;
            title->text.slideFrom = 1;
            title->text.slideDelay = 13;
            if (spr_res_is_compressed(SPRITE_ID(45)) && !spr_res_is_loaded(SPRITE_ID(45)))
                spr_res_load(SPRITE_ID(45));
            spr_res_set_shared(SPRITE_ID(45));
            title->panel.sprite = spr_create(SPRITE_ID(31));
            spr_set_layer(title->panel.sprite, 30, 1);
            title->panel.x = 120;
            title->panel.y = 42;
            title->panel.flags = 0;
            title->panel.slideFrom = 1;
            title->panel.slideDelay = 13;
            spr_set_palette(title->panel.sprite, 36);
        }
        for (i = 0; i < gFe->battleMapList.count; i++) {
            button = &gFe->battleMaps[i];
            if (gGameMode.track == i)
                button->text.sprite = text_sprite_create(gBattleMapNames[gFe->battleMapList.ids[i]], 0x1001);
            else
                button->text.sprite = text_sprite_create(gBattleMapNames[gFe->battleMapList.ids[i]], 1);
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
        if (gGameMode.feReturn == 3) {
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
        if (gFe->slideTimer == 0)
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 1:
            gFe->soundCue = 1;
            previous = gGameMode.track;
            if (previous == 0)
                gGameMode.track = gFe->battleMapList.count - 1;
            else
                gGameMode.track = previous - 1;
            battlesel_highlight_update(previous);
            break;
        case 2:
            gFe->soundCue = 1;
            previous = gGameMode.track;
            if (gGameMode.track == gFe->battleMapList.count - 1)
                gGameMode.track = 0;
            else
                gGameMode.track = previous + 1;
            battlesel_highlight_update(previous);
            break;
        case 5:
        case 6:
            gFe->soundCue = CUE_ENTER;
            wipe_start_full(WIPE_SHAPE, 0);
            gFe->step = STEP_LEAVE;
            break;
        case 7:
            gFe->soundCue = CUE_CANCEL;
            if (gGameMode.gameType == 2)
                PICTURE_FADE_OUT();
            for (i = 0; i < gFe->battleMapList.count; i++) {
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
        done = fe_leave_wipe_update(3);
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
        fe_goto_state(70);
        ret = 1;
    } else {
        fe_item_draw2(&gFe->trackTitle);
        for (i = 0; i < gFe->battleMapList.count; i++) {
            button = &gFe->battleMaps[i];
            if (gGameMode.track == i) {
                text_sprite_wave_on(button->text.sprite);
                spr_set_palette(button->panel.sprite, 36);
            } else {
                spr_set_palette(button->panel.sprite, 33);
            }
            fe_item_draw2(button);
        }
    }
    return ret;
}
