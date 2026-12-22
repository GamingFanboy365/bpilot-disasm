/* The title page: single player, multiplayer, options */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define WIPE_SHAPE 1
#define CUE_ROW 1
#define CUE_ENTER 4
#else
#define WIPE_SHAPE 0
#define CUE_ROW 18
#define CUE_ENTER 3
#endif

extern s8 gLanguage;
extern const s32 gTitleMenuTexts[3];
extern const s32 gTitleMenuSlides[3][4];
extern const struct FePos gTitleMenuPositions[3];
extern struct CubeWipe *gCubeWipe;
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void music_play_track(s32 track);
extern void link_stop_wrapper(void);

s32 state_00_title_menu(void)
{
    struct FeItem *picture;
    struct FeButton *row;
    s32 i, n;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        music_play_track(28);
        if (gLinkMode) {
            link_stop_wrapper();
            gLinkMode = 0;
            gLinkSafeDma = 0;
            gGameMode.myLinkId = 0;
            gGameMode.playerCount = 1;
        }
        fe_open_page(3);
#ifdef VERSION_PROTO
        fe_bg_request(3, 3);
#else
        fe_bg_blend_init();
        selection_reset();
#endif
        picture = &gFe->titlePicture;
        if (spr_res_is_compressed(SPRITE_ID(17)) && !spr_res_is_loaded(SPRITE_ID(17)))
            spr_res_load(SPRITE_ID(17));
        picture->sprite = spr_create(SPRITE_ID(17));
        spr_set_layer(picture->sprite, 30, 1);
        picture->x = 123;
        picture->y = 48;
        picture->flags = 0;
        picture->slideFrom = 2;
        picture->slideDelay = 15;
        for (i = 0; i < 3; i++) {
            row = &gFe->titleRows[i];
            row->text.sprite = text_sprite_create(gTitleMenuTexts[i], 0x1002);
            spr_set_layer(row->text.sprite, 25, 1);
            row->text.x = gTitleMenuPositions[i].x - (gTextWidth >> 1);
            row->text.y = gTitleMenuPositions[i].y - 11;
            row->text.flags = 0;
            row->text.slideFrom = gTitleMenuSlides[i][0];
            row->text.slideDelay = gTitleMenuSlides[i][1];
            row->panel.sprite = spr_create(panel_sprite_by_width(gTextWidth));
            spr_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = gTitleMenuPositions[i].x;
            row->panel.y = gTitleMenuPositions[i].y;
            row->panel.flags = 0;
            row->panel.slideFrom = gTitleMenuSlides[i][2];
            row->panel.slideDelay = gTitleMenuSlides[i][3];
        }
        if (spr_res_is_compressed(SPRITE_ID(48)) && !spr_res_is_loaded(SPRITE_ID(48)))
            spr_res_load(SPRITE_ID(48));
        gFe->titleCursors[0] = spr_create(SPRITE_ID(48));
        spr_set_layer(gFe->titleCursors[0], 20, 1);
        gFe->titleCursors[1] = spr_create(SPRITE_ID(48));
        spr_set_layer(gFe->titleCursors[1], 20, 1);
        if (gGameMode.mode & 0xA0) {
            gGameMode.mode = 0;
            wipe_start_full(WIPE_SHAPE, 1);
            gFe->slideTimer = 0;
            gFe->step = 1;
        } else {
            gFe->step = 3;
        }
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (gCubeWipe) {
            if (counter_anim_update())
                gFe->step = 5;
        } else {
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
            gFe->soundCue = CUE_ENTER;
            gFe->step = STEP_LEAVE;
            break;
        case 1:
            gFe->soundCue = CUE_ROW;
            text_sprite_wave_off(gFe->titleRows[gFe->titleChoice].text.sprite);
            if (gFe->titleChoice > 0)
                gFe->titleChoice--;
            else
                gFe->titleChoice = 2;
            break;
        case 2:
            gFe->soundCue = CUE_ROW;
            text_sprite_wave_off(gFe->titleRows[gFe->titleChoice].text.sprite);
            if (gFe->titleChoice > 1)
                gFe->titleChoice = 0;
            else
                gFe->titleChoice++;
            break;
        }
        break;
    case STEP_LEAVE:
        if (fe_slide_out(30, 2)) {
            gGameMode.gameType = 0;
            switch (gFe->titleChoice) {
            case 0:
                spr_res_free(SPRITE_ID(17));
                fe_goto_state(1);
                break;
            case 1:
                fe_goto_state(62);
                break;
            case 2:
                spr_res_free(SPRITE_ID(17));
                fe_goto_state(64);
                break;
            }
            done = 1;
        }
        break;
    }
    if (!done) {
        fe_bg_scroll_update();
        fe_item_draw(&gFe->titlePicture);
        for (n = 0; n < 3; n++) {
            struct FeButton *row = &gFe->titleRows[n];
            u32 flags;

            row->panel.flags = 0;
            if (gFe->titleChoice == n) {
                if (gFe->phase == 1 && gFe->step != 0 && gFe->step <= 5) {
                    text_sprite_wave_on(row->text.sprite);
                    flags = 0;
                } else {
                    flags = 0x40;
                }
                spr_anim_pingpong(gFe->titleCursors[0], 0x48);
                spr_anim_pingpong(gFe->titleCursors[1], 0x48);
#ifdef VERSION_EUR
                if (gLanguage == 4)     /* no room beside the text */
                    flags |= 0x40;
#endif
                spr_set_pos(gFe->titleCursors[0], 20, gTitleMenuPositions[n].y, flags);
                spr_set_pos(gFe->titleCursors[1], 226, gTitleMenuPositions[n].y, flags);
                spr_set_palette(row->panel.sprite, 36);
            } else {
                spr_set_palette(row->panel.sprite, 33);
            }
            fe_item_draw2(row);
        }
    }
    return done;
}
