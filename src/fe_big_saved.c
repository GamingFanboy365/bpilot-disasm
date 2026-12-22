/* The page that offers the saved Grand Prix: CONTINUE or START NEW */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define WIPE_SHAPE 1
#define CUE_START 4
#else
#define WIPE_SHAPE 0
#define CUE_START 3
#endif

extern const char gFmtRaceOf[];
extern const s32 gCupNameTextsGrunty[4];
extern const s32 gCupNameTextsBottles[4];
extern const s32 gCupTrackNameTexts[2][4][5];
extern const s32 gCourseNameTexts[];
extern s32 wipe_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern s32 text_copy(char *dst, s32 text);
extern void strcat_w(char *dst, s32 dstWide, const char *src, s32 srcWide);

s32 state_24_save_found(void)
{
    struct FeButton *button;
    struct FeItem *icon;
    char *text;
    char *number;
    s32 i, title, name, wide, course;
    s32 done = 0;
    s32 ret = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        fe_bg_request(3, 3);
        fe_title_bar_create(41, 2, 2, 0);
        if (spr_res_is_compressed(SPRITE_ID(36)) && !spr_res_is_loaded(SPRITE_ID(36)))
            spr_res_load(SPRITE_ID(36));
        spr_res_set_shared(SPRITE_ID(36));
        gFe->yesChosen = 1;

        button = &gFe->savedPicture;
        if (spr_res_is_compressed(SPRITE_ID(54)) && !spr_res_is_loaded(SPRITE_ID(54)))
            spr_res_load(SPRITE_ID(54));
        button->text.sprite = spr_create(SPRITE_ID(54));
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.x = 50;
        button->text.y = 74;
        button->text.flags = 0;
        button->text.slideFrom = 4;
        button->text.slideDelay = 0;
        if (spr_res_is_compressed(SPRITE_ID(51)) && !spr_res_is_loaded(SPRITE_ID(51)))
            spr_res_load(SPRITE_ID(51));
        button->panel.sprite = spr_create(SPRITE_ID(51));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = button->text.x;
        button->panel.y = button->text.y;
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;

        button = &gFe->savedCup;
        switch (gSave.gpClass) {
        case 0:
            title = gCupNameTextsBottles[gSave.gpCup];
            name = gCupTrackNameTexts[0][gSave.gpCup][gSave.gpTrack];
            break;
        case 1:
            title = gCupNameTextsGrunty[gSave.gpCup];
            name = gCupTrackNameTexts[1][gSave.gpCup][gSave.gpTrack];
            break;
        case 2:
            title = 57;
            name = gCourseNameTexts[gSave.courseOrder[gSave.gpTrack]];
            break;
        case 3:
            course = gSave.courseOrder[gSave.gpTrack];
            if (course > 16)
                course -= 16;
            title = 58;
            name = gCourseNameTexts[course];
            break;
        default:
            name = -1;
            title = -1;
            break;
        }
        button->text.sprite = text_sprite_create(title, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.x = 160 - (gTextWidth >> 1);
        button->text.y = 60;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 160;
        button->panel.y = 68;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        spr_set_palette(button->panel.sprite, 36);

        button = &gFe->savedCourse;
        button->text.sprite = text_sprite_create(name, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.x = 160 - (gTextWidth >> 1);
        button->text.y = 88;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 160;
        button->panel.y = 96;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        spr_set_palette(button->panel.sprite, 36);

        icon = &gFe->savedPlayer;
        icon->sprite = spr_create(char_icon_sprite_get(gSave.racers[gGameMode.myLinkId].character));
        spr_set_layer(icon->sprite, 25, 1);
        icon->x = 160;
        icon->y = 54;
        icon->flags = 0;
        icon->slideFrom = 3;
        icon->slideDelay = 0;

        button = &gFe->savedRace;
        text = mem_alloc(0x100, 8);
        number = mem_alloc(0x100, 8);
        wide = text_copy(text, 88);
        sprintf(number, gFmtRaceOf, gSave.gpTrack + 1, class_race_count(gSave.gpClass));
        strcat_w(text, wide, number, 0);
        if (gSave.gpClass <= 1 && gSave.gpTrack == 4)
            button->text.sprite = text_sprite_create(305, 1);
        else
            button->text.sprite = text_sprite_create_str(text, 1);
        mem_free(text);
        mem_free(number);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.x = 160 - (gTextWidth >> 1);
        button->text.y = 74;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 160;
        button->panel.y = 82;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        spr_set_palette(button->panel.sprite, 36);

        button = &gFe->confirmYes;
        button->text.sprite = text_sprite_create_line(42, 0, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 122;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(36));
        spr_set_layer(button->panel.sprite, 25, 1);
#ifdef VERSION_PROTO
        button->panel.x = 70;
#else
        button->panel.x = 65;
#endif
        button->panel.y = 130;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 0;
        if (!gFe->yesChosen)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        button = &gFe->confirmNo;
        button->text.sprite = text_sprite_create_line(42, 1, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 122;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 0;
#ifdef VERSION_PROTO
        button->panel.sprite = spr_create(SPRITE_ID(36));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 170;
#else
        button->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 175;
#endif
        button->panel.y = 130;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 0;
        if (gFe->yesChosen)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);
        gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
            gFe->soundCue = CUE_START;
            if (gFe->yesChosen)
                wipe_start_full(WIPE_SHAPE, 0);
            gFe->step = STEP_LEAVE;
            break;
        case 7:
            gFe->soundCue = CUE_BACK;
            gFe->step = STEP_BACK;
            break;
        case 4:
            if (gFe->yesChosen) {
                gFe->soundCue = CUE_MOVE;
                gFe->yesChosen = 0;
                gFe->confirmYes.panel.flags |= 0x40;
                gFe->confirmNo.panel.flags &= ~0x40;
            }
            break;
        case 3:
            if (!gFe->yesChosen) {
                gFe->soundCue = CUE_MOVE;
                gFe->yesChosen = 1;
                gFe->confirmYes.panel.flags &= ~0x40;
                gFe->confirmNo.panel.flags |= 0x40;
            }
            break;
        }
        break;
    case STEP_LEAVE:
        if (gFe->yesChosen)
            done = wipe_update();
        else
            done = fe_slide_out(30, 2);
        break;
    case STEP_BACK:
        done = fe_slide_out(30, 2);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gFe->step == STEP_LEAVE && gFe->yesChosen) {
            gGameMode.cup = gSave.gpCup;
            gGameMode.track = gSave.gpTrack;
            gGameMode.chosenChars[gGameMode.myLinkId] = gSave.gpCharacter;
            gGameMode.gpClass = gSave.gpClass;
            for (i = 0; i < 8; i++) {
                gGameMode.racers[i].character = gSave.racers[i].character;
                gGameMode.racers[i].plane = gSave.racers[i].plane;
                gGameMode.racers[i].slot = gSave.racers[i].slot;
                gGameMode.racers[i].input = gSave.racers[i].input;
                gGameMode.racers[i].place = gSave.racers[i].place;
                gGameMode.points[i] = gSave.gpPoints[i];
            }
            switch (fe_get_mode_class()) {
            case 0:
            case 1:
                if (gGameMode.track == 4)
                    fe_goto_state(17);
                else
                    fe_goto_state(14);
                break;
            case 2:
                fe_goto_state(33);
                break;
            case 3:
                fe_goto_state(28);
                break;
            }
        } else {
            fe_goto_state(25);
        }
        ret = 1;
    } else {
        spr_anim_pingpong(gFe->savedPicture.text.sprite, 48);
        fe_item_draw2(&gFe->savedPicture);
        fe_item_draw2(&gFe->savedCup);
        fe_item_draw2(&gFe->savedCourse);
        fe_item_draw2(&gFe->confirmYes);
        fe_item_draw2(&gFe->confirmNo);
        fe_item_draw(&gFe->savedPlayer);
        fe_item_draw2(&gFe->savedRace);
    }
    return ret;
}
