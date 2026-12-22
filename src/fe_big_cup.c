/* The cup select page */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define CUE_CUP 1
#define WIPE_SHAPE 1
#define PICTURE_FADE_OUT() (gFe->bgFade = 9)
#else
#define CUE_CUP 18
#define WIPE_SHAPE 0
#define PICTURE_FADE_OUT() fe_windows_fade_out()
#endif

struct CupRowSlide {
    s32 from;
    s32 delay;
};

extern const s32 gCupBackgrounds[4];
extern const s32 gCupEmblemSprites[4][2];
extern const struct FePos gCupRowPositions[4];
extern const struct CupRowSlide gCupRowSlides[4];
extern const s32 gCupShortNameTextsBottles[4];
extern const s32 gCupShortNameTextsGrunty[4];
extern const s32 gCupTrophyFlags[4][2];
extern const s8 gBossBySlot[4][2];
extern const s32 gCharSelectSprites[];
extern const struct FePos gCupSelectSpritePos[2];
extern const s32 gCupEmblemLoops[4][2];
extern const s32 gCupEmblemAnimSpeeds[4][2];
extern struct CubeWipe *gCubeWipe;

extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void cup_records_create(void);
extern void cup_records_refresh(void);
extern void cup_records_draw(void);
extern void cup_jiggy_stats_create(void);
extern void cup_jiggy_stats_refresh(void);
extern void cupsel_highlight_update(s32 cup);
extern s32 tt_wins_count(s32 cup);
extern s32 tt_lap_wins_count(s32 cup);
extern s32 jc_wins_count(s32 cup);
extern void music_mute(void);

s32 cupsel_update(s32 nextState, s32 leaveKind)
{
    struct CupRow *row;
    struct FeItem *badge;
    struct FeButton *button;
    struct FeButton *picture;
    struct CupRow *line;
    s32 i, j, k, m, n;
    s32 harder, cup, old, voice, won;
    s32 bg;
    s32 ret, done, draw, class;

    if (fe_get_mode_class() == 1)
        bg = 2;
    else
        bg = 0;
    done = 0;
    ret = 0;
    draw = 1;
    switch (gFe->step) {
    case 0:
        if (gBgSystem->page != 3) {
            bg_free();
            fe_open_page(3);
#ifdef VERSION_PROTO
            fe_bg_blend_init(3, 3);
#else
            fe_bg_blend_init();
#endif
        }
        fe_title_bar_create(4, 4, 3, 0);
        fe_slide_setup(30, 8, 8);
        switch (gGameMode.gameType) {
        case GAME_TYPE_0:
            fe_bg_request(bg, gCupBackgrounds[gGameMode.cup]);
            gFe->cupOpponentShown = 0;
            break;
        case GAME_TYPE_1:
            fe_bg_request(bg, gCupBackgrounds[gGameMode.cup]);
            gFe->cupOpponentShown = !gLinkMode;
            break;
        case GAME_TYPE_2:
#ifdef VERSION_PROTO
            if (!gLinkMode)
                cup_records_create();
            fe_bg_request(3, 0);
#else
            if (!gLinkMode) {
                cup_records_create();
                fe_bg_request(3, 0);
            }
#endif
            gFe->cupOpponentShown = 0;
            break;
        case GAME_TYPE_3:
#ifdef VERSION_PROTO
            if (!gLinkMode)
                cup_jiggy_stats_create();
            fe_bg_request(0, 1);
#else
            if (!gLinkMode) {
                cup_jiggy_stats_create();
                fe_bg_request(0, 1);
            }
#endif
            gFe->cupOpponentShown = 0;
            break;
        }
        class = 0;
        if (fe_get_mode_class() == 1)
            class = 1;
        if (!is_unlocked(fe_get_mode_class() * 4 + gGameMode.cup + 0x71))
            gGameMode.cup = 0;
        if (spr_res_is_compressed(SPRITE_ID(46)) && !spr_res_is_loaded(SPRITE_ID(46)))
            spr_res_load(SPRITE_ID(46));
        for (i = 0; i < 4; i++) {
            row = &gFe->cupRows[i];
            if (spr_res_is_compressed(gCupEmblemSprites[i][class]) && !spr_res_is_loaded(gCupEmblemSprites[i][class]))
                spr_res_load(gCupEmblemSprites[i][class]);
            row->pad.sprite = spr_create(SPRITE_ID(46));
            spr_set_layer(row->pad.sprite, 25, 1);
            row->pad.x = gCupRowPositions[i].x;
            row->pad.y = gCupRowPositions[i].y;
            row->pad.flags = 0;
            row->pad.slideFrom = gCupRowSlides[i].from;
            row->pad.slideDelay = gCupRowSlides[i].delay;
            if (fe_get_mode_class() == 1) {
                if (is_unlocked(i + 0x75))
                    row->name.sprite = text_sprite_create(gCupShortNameTextsGrunty[i], 0x1002);
                else
                    row->name.sprite = text_sprite_create(77, 2);
            } else {
                if (is_unlocked(i + 0x71))
                    row->name.sprite = text_sprite_create(gCupShortNameTextsBottles[i], 0x1002);
                else
                    row->name.sprite = text_sprite_create(77, 2);
            }
            spr_set_layer(row->name.sprite, 22, 1);
            row->name.x = gCupRowPositions[i].x + 35;
            row->name.y = gCupRowPositions[i].y - 11;
            row->name.flags = 0;
            row->name.slideFrom = gCupRowSlides[i].from;
            row->name.slideDelay = gCupRowSlides[i].delay;
            row->panel.sprite = spr_create(panel_sprite_by_width(130));
            spr_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = gCupRowPositions[i].x + 100;
            row->panel.y = gCupRowPositions[i].y;
            row->panel.flags = 0;
            row->panel.slideFrom = gCupRowSlides[i].from;
            row->panel.slideDelay = gCupRowSlides[i].delay;

            badge = &gFe->cupBadges[i];
            badge->sprite = spr_create(SPRITE_ID(102));
            spr_set_layer(badge->sprite, 25, 1);
            badge->x = row->panel.x + 74;
            badge->y = row->panel.y - 4;
            badge->flags = 0;
            won = 0;
            if (!gLinkMode) {
                switch (gGameMode.gameType) {
                case GAME_TYPE_0:
                    won = 0;
                    break;
                case GAME_TYPE_1:
                    won = is_unlocked(gCupTrophyFlags[i][fe_get_mode_class()]);
                    break;
                case GAME_TYPE_2:
                    if (tt_wins_count(i) == 4 && tt_lap_wins_count(i) == 4)
                        won = 1;
                    break;
                case GAME_TYPE_3:
                    if (jc_wins_count(i) == 4)
                        won = 1;
                    break;
                }
            }
            if (!won)
                badge->flags |= 0x40;
            badge->slideFrom = row->pad.slideFrom;
            badge->slideDelay = row->pad.slideDelay;
            gFe->cupScales[i] = 0x80;
        }
        if (gFe->cupOpponentShown) {
            for (i = 0; i < 4; i++) {
                if (spr_res_is_compressed(gCharSelectSprites[gBossBySlot[i][class]])
                    && !spr_res_is_loaded(gCharSelectSprites[gBossBySlot[i][class]]))
                    spr_res_load(gCharSelectSprites[gBossBySlot[i][class]]);
            }
            if (spr_res_is_compressed(SPRITE_ID(97)) && !spr_res_is_loaded(SPRITE_ID(97)))
                spr_res_load(SPRITE_ID(97));
            cupsel_highlight_update(0);
            for (j = 0; j < 2; j++) {
                button = &gFe->cupPictures[j];
                switch (j) {
                case 0:
                    button->text.flags = 0;
                    button->text.slideFrom = 1;
                    button->text.slideDelay = 0;
                    break;
                case 1:
                    button->text.flags = 0;
                    button->text.slideFrom = 1;
                    button->text.slideDelay = 0;
                    break;
                }
                button->text.x = gCupSelectSpritePos[j].x;
                button->text.y = gCupSelectSpritePos[j].y - 2;
                button->panel.sprite = spr_create(SPRITE_ID(97));
                spr_set_layer(button->panel.sprite, 30, 1);
                button->panel.x = gCupSelectSpritePos[j].x;
                button->panel.y = gCupSelectSpritePos[j].y;
                button->panel.flags = 0;
                button->panel.slideFrom = 1;
                button->panel.slideDelay = 0;
            }
        }
        if (!gLinkMode && gCubeWipe && (gGameMode.gameType == GAME_TYPE_2 || gGameMode.gameType == GAME_TYPE_3))
            gFe->windowFlags = 1;
        gFe->step = 1;
        break;
    case 1:
        if (counter_anim_update())
            gFe->step = 3;
        break;
    case 3:
        if (gFe->slideTimer == 0) {
            if (!gLinkMode && (gGameMode.gameType == GAME_TYPE_2 || gGameMode.gameType == GAME_TYPE_3))
                gFe->windowFlags = 1;
            gFe->step = 5;
        }
        break;
    case 5:
        harder = 0;
        if (fe_get_mode_class() == 1)
            harder = 1;
        switch (gFe->action[0]) {
        case 1:
            old = gGameMode.cup;
            if (old == 0)
                cup = 3;
            else
                cup = old - 1;
            if (is_unlocked(cup + harder * 4 + 0x71)) {
                gFe->soundCue = CUE_CUP;
                gGameMode.track = 0;
                gGameMode.cup = cup;
                cupsel_highlight_update(old);
                switch (gGameMode.gameType) {
                case GAME_TYPE_0:
                case GAME_TYPE_1:
                    fe_bg_request(bg, gCupBackgrounds[gGameMode.cup]);
                    break;
                case GAME_TYPE_2:
                    if (!gLinkMode)
                        cup_records_refresh();
                    break;
                case GAME_TYPE_3:
                    if (!gLinkMode)
                        cup_jiggy_stats_refresh();
                    break;
                }
#ifndef VERSION_PROTO
            } else {
                gFe->soundCue = 25;
#endif
            }
            break;
        case 2:
            old = gGameMode.cup;
            cup = old == 3 ? 0 : old + 1;
            if (is_unlocked(cup + harder * 4 + 0x71)) {
                gFe->soundCue = CUE_CUP;
                gGameMode.track = 0;
                gGameMode.cup = cup;
                cupsel_highlight_update(old);
                switch (gGameMode.gameType) {
                case GAME_TYPE_0:
                case GAME_TYPE_1:
                    fe_bg_request(bg, gCupBackgrounds[gGameMode.cup]);
                    break;
                case GAME_TYPE_2:
                    if (!gLinkMode)
                        cup_records_refresh();
                    break;
                case GAME_TYPE_3:
                    if (!gLinkMode)
                        cup_jiggy_stats_refresh();
                    break;
                }
#ifndef VERSION_PROTO
            } else {
                gFe->soundCue = 25;
#endif
            }
            break;
        case 5:
        case 6:
#ifndef VERSION_PROTO
            switch (fe_get_mode_class()) {
            case 0:
                switch (gGameMode.cup) {
                case CUP_0:
                    voice = 10;
                    break;
                case CUP_1:
                    music_mute();
                    voice = 11;
                    break;
                case CUP_2:
                    voice = 12;
                    break;
                case CUP_3:
                    music_mute();
                    voice = 13;
                    break;
                default:
                    voice = -1;
                    break;
                }
                break;
            case 1:
                switch (gGameMode.cup) {
                case CUP_0:
                    voice = 14;
                    break;
                case CUP_1:
                    voice = 15;
                    break;
                case CUP_2:
                    voice = 16;
                    break;
                case CUP_3:
                    voice = 17;
                    break;
                default:
                    voice = -1;
                    break;
                }
                break;
            default:
                voice = -1;
                break;
            }
            gFe->soundCue = voice;
#endif
            text_sprite_wave_off(gFe->cupRows[gGameMode.cup].name.sprite);
            switch (gGameMode.gameType) {
            case GAME_TYPE_0:
#ifdef VERSION_PROTO
                gFe->soundCue = 2;
#endif
                for (i = 0; i < 4; i++) {
                    row = &gFe->cupRows[i];
                    row->pad.slideFrom = 4;
                    row->name.slideFrom = 3;
                    row->panel.slideFrom = 3;
#ifndef VERSION_PROTO
                    badge = &gFe->cupBadges[i];
                    badge->slideFrom = 3;
#endif
                }
                gFe->step = 8;
                break;
            case GAME_TYPE_2:
            case GAME_TYPE_3:
#ifdef VERSION_PROTO
                gFe->soundCue = 2;
#endif
                PICTURE_FADE_OUT();
                for (i = 0; i < 4; i++) {
                    row = &gFe->cupRows[i];
                    row->pad.slideFrom = 4;
                    row->name.slideFrom = 3;
                    row->panel.slideFrom = 3;
#ifndef VERSION_PROTO
                    badge = &gFe->cupBadges[i];
                    badge->slideFrom = 3;
#endif
                }
                gFe->step = 8;
                break;
            default:
#ifdef VERSION_PROTO
                gFe->soundCue = 4;
#endif
                if (leaveKind == 3)
                    wipe_start_full(WIPE_SHAPE, 0);
                gFe->step = STEP_LEAVE;
                break;
            }
            break;
        case 7:
            gFe->soundCue = CUE_BACK;
            if (gGameMode.gameType == GAME_TYPE_2 || gGameMode.gameType == GAME_TYPE_3)
                PICTURE_FADE_OUT();
            gFe->step = STEP_BACK;
            break;
        case 8:
            if (gGameMode.gameType == GAME_TYPE_2 || gGameMode.gameType == GAME_TYPE_3)
                PICTURE_FADE_OUT();
            gFe->step = STEP_ASK_RETURN;
            break;
        }
        break;
    case 8:
        if (fe_slide_out(35, 1)) {
            for (m = 0; m < 4; m++) {
                spr_free(gFe->cupRows[m].pad.sprite);
                spr_free(gFe->cupRows[m].panel.sprite);
                spr_free(gFe->cupRows[m].name.sprite);
            }
            if (gFe->cupOpponentShown) {
                for (n = 0; n < 2; n++) {
                    spr_free(gFe->cupPictures[n].text.sprite);
                    spr_free(gFe->cupPictures[n].panel.sprite);
                }
            }
            draw = 0;
#ifdef VERSION_PROTO
            done = 1;
#endif
            gFe->step = STEP_LEAVE;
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
    if (draw) {
        for (k = 0; k < 4; k++) {
            line = &gFe->cupRows[k];
            if (k == gGameMode.cup) {
                text_sprite_wave_on(line->name.sprite);
                if (gFe->cupScales[k] < 0x100) {
                    gFe->cupScales[k] += 10;
                    if (gFe->cupScales[k] > 0x100)
                        gFe->cupScales[k] = 0x100;
                }
                spr_set_palette(line->pad.sprite, 36);
                spr_set_palette(line->panel.sprite, 36);
            } else {
                if (gFe->cupScales[k] > 0x80) {
                    gFe->cupScales[k] -= 10;
                    if (gFe->cupScales[k] < 0x80)
                        gFe->cupScales[k] = 0x80;
                }
                spr_set_palette(line->pad.sprite, 35);
                spr_set_palette(line->panel.sprite, 34);
            }
            spr_set_scale(line->pad.sprite, gFe->cupScales[k], gFe->cupScales[k], 0);
            fe_item_draw3((struct FeResultRow *)line);
            fe_item_draw(&gFe->cupBadges[k]);
        }
        if (gFe->cupOpponentShown) {
            picture = &gFe->cupPictures[0];
            if (gCupEmblemLoops[gGameMode.cup][fe_get_mode_class()])
                spr_anim_loop(picture->text.sprite, gCupEmblemAnimSpeeds[gGameMode.cup][fe_get_mode_class()]);
            else
                spr_anim_pingpong(picture->text.sprite, gCupEmblemAnimSpeeds[gGameMode.cup][fe_get_mode_class()]);
            fe_item_draw2(picture);
            picture = &gFe->cupPictures[1];
            if (gFe->cupOpponentLoop)
                spr_anim_loop(picture->text.sprite, gFe->cupOpponentSpeed);
            else
                spr_anim_pingpong(picture->text.sprite, gFe->cupOpponentSpeed);
            fe_item_draw2(picture);
        }
        if (!gLinkMode && (gGameMode.gameType == GAME_TYPE_2 || gGameMode.gameType == GAME_TYPE_3))
            cup_records_draw();
    }
    if (done) {
        if (gGameMode.gameType == GAME_TYPE_1)
            gGameMode.track = 0;
        fe_goto_state(nextState);
        ret = 1;
    }
    return ret;
}
