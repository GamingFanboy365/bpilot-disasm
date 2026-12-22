/* Front end: YES / NO page; character, class, cup and course pages: drawing and highlighting */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_system.h"
#include "voxel_frontend.h"

struct FeSlide {
    s32 from;                   /* as in FeItem */
    s32 delay;
};

extern struct CubeWipe *gCubeWipe;
extern void sprite_gfx_unload(s32 resource);
extern s32 plane_is_unlocked(s32 plane);
extern void planesel_highlight_update(s32 replace);
extern void planesel_draw(void);
extern void cupsel_draw(void);
extern void cupsel_highlight_update(s32 cup);
extern void cup_records_refresh(void);
extern void cup_jiggy_stats_refresh(void);
extern void cup_records_create(void);
extern void cup_jiggy_stats_create(void);
extern void fe_slide_setup(s32 time, s32 x, s32 y);
extern const struct FePos gCharSelectLayers[9];
extern const struct FePos gCharSelectPos[9];
extern const s32 gCharNameTexts[9];
extern const s32 gCharSelectNamePos[2];
extern const s32 gCharSelectSprites[9];
extern const s32 gCharRatingRowY[3];
extern const s32 gCharRatings[9][3];
extern const s32 gClassNameTexts[4];
extern const s32 gClassNamePos[2];
extern const struct FePos gCupSelectPos[4];
extern const struct FeSlide gCupSelectSlides[4];
extern const struct FePos gCupEmblemPos[2];
extern const s32 gCupBackgrounds[4];
extern const s32 gBottlesCupNameTexts[4];
extern const s32 gGruntyCupNameTexts[4];
extern const s32 gClassSprites[4];
extern const s32 gClassSpriteAnims[4];
extern const s32 gClassPanelFrames[4];
extern const s32 gClassBackgrounds[4];
extern const struct FePos gClassPos[4];
extern const struct FeSlide gClassSlides[4];
extern const s32 gPlaneNameTexts[3];
extern const s32 gPlaneNamePos[2];
extern const s32 gPlaneAnimSpeeds[3];
extern const s32 gPlaneSprites[4];
extern const s32 gPlanePanelFrames[3];
extern const struct FePos gPlanePos[3];
extern const struct FeSlide gPlaneSlides[3];
extern const s32 gCupAnimLoops[4][2];
extern const s32 gCupAnimSpeeds[4][2];
extern const s8 gCupDuelOpponents[4][2];
extern const s32 gCupTrophyFlags[4][2];
extern const s32 gCupTrophies[4][2];
extern const s32 gCupSprites[4][2];
extern const s32 gCupTrophyLoops[4][2];
extern const s32 gCupEmblemLoops[4][2];
extern const s32 gCupCourseTexts[4][5];
extern const struct FePicture gTrophyItems[10];
extern const struct FeSlide gCharSelectSlides[9];
extern const s32 gCharSelectIdleAnims[9];
extern const s32 gCharSelectChosenAnims[9];
extern const s32 gCharSelectPanelFrames[9];
/* The next character for each direction */
struct FeMoves {
    s8 left;
    s8 right;
    s8 up;
    s8 down;
};
extern const struct FeMoves gCharSelectMoves[9];
extern s32 sprite_anim_once(s32 sprite, s32 speed);
extern void charsel_draw(void);
extern void charsel_cursors_place(void);

#define LOAD_SPRITE(res) \
    if (sprite_gfx_is_compressed(res) && !sprite_gfx_is_loaded(res)) \
        sprite_gfx_load(res)
#define UNLOAD_SPRITE(res) \
    if (sprite_gfx_is_compressed(res) && sprite_gfx_is_loaded(res)) \
        sprite_gfx_unload(res)

extern const s32 gBottlesCupTitleTexts[4];
extern const s32 gGruntyCupTitleTexts[4];
extern const struct FePos gTrackSelectPos[4];
extern const struct FeSlide gTrackSelectSlides[4];
extern const s32 gTrackSelectJiggyX[6];
extern void course_records_create(s32 hideLast);
extern void tracksel_draw(void);
extern void tracksel_highlight_update(s32 previous);

extern void confirm_draw(void);

/* Starts at NO for the questions about leaving a race or a save */
s32 confirm_update(s32 title, s32 question, s32 yesState, s32 noState)
{
    struct FeButton *button;
    s32 ret, done;

    done = 0;
    ret = 0;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        menu_set_background(3, 3);
        menu_draw_title(title, 2, 2, 0);
        if (sprite_gfx_is_compressed(0x53) && !sprite_gfx_is_loaded(0x53))
            sprite_gfx_load(0x53);
        sprite_res_set_shared(0x53);
        if (question == 29)
            gMenuState->confirmChoice = 0;
        else
            gMenuState->confirmChoice = 1;
        button = &gMenuState->confirmText;
        button->text.sprite = text_create_by_id(question, 2);
        sprite_set_layer(button->text.sprite, 25, 1);
        button->text.x = 120 - (gTextWidth >> 1);
        button->text.y = 62;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 10;
        button->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 120;
        button->panel.y = 70;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 10;

        button = &gMenuState->confirmYes;
        button->text.sprite = text_create_line(31, 0, 2);
        sprite_set_layer(button->text.sprite, 25, 1);
        button->text.y = 82;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 100;
        button->panel.y = 90;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 0;
        if (!gMenuState->confirmChoice)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        button = &gMenuState->confirmNo;
        button->text.sprite = text_create_line(31, 1, 2);
        sprite_set_layer(button->text.sprite, 25, 1);
        button->text.y = 82;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 140;
        button->panel.y = 90;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 0;
        if (gMenuState->confirmChoice)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);
        gMenuState->step = 3;
        break;
    case 3:
        if (gCubeWipe) {
            gMenuState->slideTimer = 0;
            if (fe_cube_wipe_uncover())
                gMenuState->step = 3;
        } else if (fe_slide_in()) {
            gMenuState->step = 5;
        }
        break;
    case 5:
        switch (gMenuState->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
            gMenuState->soundCue = 4;
            if (gMenuState->confirmChoice && yesState == 12)
                wipe_start_full(1, 0);
            gMenuState->step = STEP_LEAVE;
            break;
        case 7:
            gMenuState->soundCue = 5;
            gMenuState->step = STEP_BACK;
            break;
        case 3:
            if (!gMenuState->confirmChoice) {
                gMenuState->soundCue = 1;
                gMenuState->confirmChoice = 1;
                gMenuState->confirmYes.panel.flags &= ~0x40;
                gMenuState->confirmNo.panel.flags |= 0x40;
            }
            break;
        case 4:
            if (gMenuState->confirmChoice) {
                gMenuState->soundCue = 1;
                gMenuState->confirmChoice = 0;
                gMenuState->confirmYes.panel.flags |= 0x40;
                gMenuState->confirmNo.panel.flags &= ~0x40;
            }
            break;
        }
        break;
    case STEP_LEAVE:
        if (gMenuState->confirmChoice && yesState == 12)
            done = fe_leave_wipe_update(3);
        else
            done = fe_slide_out(30, 2);
        break;
    case STEP_BACK:
        done = fe_slide_out(30, 2);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gMenuState->confirmChoice)
            fe_goto_state(yesState);
        else
        {
            fe_goto_state(noState);
            if (noState == 1)
                gGameMode.lastGameType = -1;
        }
        ret = 1;
    } else {
        confirm_draw();
    }
    return ret;
}

void charsel_cursors_place(void)
{
    s32 i;

    for (i = 0; i < gGameMode.playerCount; i++) {
        s32 character = gGameMode.chosenChars[i];
        struct FeItem *item = &gMenuState->charCursors[i];

        sprite_set_layer(item->sprite, gCharSelectLayers[character].x, 1);
        item->x = gCharSelectPos[character].x;
        item->y = gCharSelectPos[character].y;
    }
}

void charsel_name_update(s32 replace)
{
    struct FeItem *item = &gMenuState->charName.text;

    if (replace)
        sprite_destroy(item->sprite);
    item->sprite = text_create_by_id(gCharNameTexts[gGameMode.chosenChars[gGameMode.myLinkId]], 2);
    sprite_set_layer(item->sprite, 25, 1);
    item->x = gCharSelectNamePos[0] - (gTextWidth >> 1);
}

void classsel_highlight_update(s32 class, s32 replace)
{
    struct FeItem *item = &gMenuState->className.text;

    if (replace)
        sprite_destroy(item->sprite);
    item->sprite = text_create_by_id(gClassNameTexts[class], 2);
    sprite_set_layer(item->sprite, 25, 1);
    item->x = gClassNamePos[0] - (gTextWidth >> 1);
    sprite_set_layer(gMenuState->classCursor.sprite, 30, 1);
    gMenuState->classCursor.x = gMenuState->classIcons[class].text.x;
    gMenuState->classCursor.y = gMenuState->classIcons[class].text.y;
}

void classsel_draw(u32 class)
{
    u32 i;

    if (gMenuState->classChanged)
        classsel_highlight_update(class, 1);
    fe_item_draw2(&gMenuState->className);
    if (gMenuState->step != STEP_ASK_RETURN) {
        if (gMenuState->phase == 1)
            gMenuState->classCursor.flags = 0;
        else
            gMenuState->classCursor.flags = 0x40;
        sprite_step_anim(gMenuState->classCursor.sprite, 0x80);
        fe_item_draw(&gMenuState->classCursor);
    }
    for (i = 0; i < 4; i++) {
        if (class_is_unlocked(i)) {
            if (gMenuState->step != 8 || i != class)
                sprite_anim_pingpong(gMenuState->classIcons[i].text.sprite, 0x18);
            fe_item_draw2(&gMenuState->classIcons[i]);
        }
    }
}

void cupsel_draw(void)
{
    struct FeButton *button;
    s32 i;

    for (i = 0; i < 4; i++) {
        struct FeResultRow *row = &gMenuState->cups[i];

        if (i == gGameMode.cup) {
            text_sprite_wave_on(row->icon.sprite);
            if (gMenuState->cupScale[i] <= 0xFF) {
                gMenuState->cupScale[i] += 10;
                if (gMenuState->cupScale[i] > 0x100)
                    gMenuState->cupScale[i] = 0x100;
            }
            sprite_set_palette(row->name.sprite, 0x25);
            sprite_set_palette(row->panel.sprite, 0x25);
        } else {
            if (gMenuState->cupScale[i] > 0x80) {
                gMenuState->cupScale[i] -= 10;
                if (gMenuState->cupScale[i] < 0x80)
                    gMenuState->cupScale[i] = 0x80;
            }
            sprite_set_palette(row->name.sprite, 0x24);
            sprite_set_palette(row->panel.sprite, 0x23);
        }
        sprite_set_scale(row->name.sprite, gMenuState->cupScale[i], gMenuState->cupScale[i], 0);
        fe_item_draw3(row);
    }
    if (gMenuState->cupOpponentShown) {
        button = &gMenuState->cupPictures[0];
        if (gCupAnimLoops[gGameMode.cup][tt_class_index()])
            sprite_step_anim(button->text.sprite, gCupAnimSpeeds[gGameMode.cup][tt_class_index()]);
        else
            sprite_anim_pingpong(button->text.sprite, gCupAnimSpeeds[gGameMode.cup][tt_class_index()]);
        fe_item_draw2(button);
        button = &gMenuState->cupPictures[1];
        if (gMenuState->cupOpponentLoop)
            sprite_step_anim(button->text.sprite, gMenuState->cupOpponentSpeed);
        else
            sprite_anim_pingpong(button->text.sprite, gMenuState->cupOpponentSpeed);
        fe_item_draw2(button);
    }
    if (!gLinkActive) {
        switch (gGameMode.gameType) {
        case 1:
        case 2:
            cup_records_draw();
            break;
        }
    }
}

/* The boss of the cup and the trophy or the emblem next to the cups */
void cupsel_highlight_update(s32 cup)
{
    struct FeButton *boss;
    struct FeButton *trophy;
    s32 class, n;

    text_sprite_wave_off(gMenuState->cups[cup].icon.sprite);
    if (gMenuState->cupOpponentShown) {
        if (tt_class_index() == 1)
            class = 1;
        else
            class = 0;
        boss = &gMenuState->cupPictures[1];
        if (sprite_gfx_is_compressed(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]])
            && !sprite_gfx_is_loaded(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]]))
            sprite_gfx_load(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]]);
        boss->text.sprite = sprite_create(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]]);
        sprite_set_layer(boss->text.sprite, 25, 1);
        trophy = &gMenuState->cupPictures[0];
        if (unlock_flag_test(gCupTrophyFlags[gGameMode.cup][tt_class_index()])) {
            n = gCupTrophies[gGameMode.cup][gGameMode.gpClass];
            if (sprite_gfx_is_compressed(gTrophyItems[n].sprite) && !sprite_gfx_is_loaded(gTrophyItems[n].sprite))
                sprite_gfx_load(gTrophyItems[n].sprite);
            trophy->text.sprite = sprite_create(gTrophyItems[n].sprite);
            sprite_set_palette(trophy->text.sprite, gSaveData.trophies[n]);
            sprite_set_anim(boss->text.sprite, 2, 0);
            gMenuState->cupOpponentSpeed = 0x28;
            gMenuState->cupOpponentLoop = gCupTrophyLoops[gGameMode.cup][class];
        } else {
            trophy->text.sprite = sprite_create(gCupSprites[gGameMode.cup][class]);
            sprite_set_anim(boss->text.sprite, 0, 0);
            gMenuState->cupOpponentSpeed = 0x18;
            gMenuState->cupOpponentLoop = gCupEmblemLoops[gGameMode.cup][class];
        }
        sprite_set_layer(trophy->text.sprite, 25, 1);
    }
}

void cup_records_refresh(void)
{
    stats_cup_text(&gMenuState->cupRecords[1], 0);
    stats_cup_text(&gMenuState->cupRecords[3], 1);
}

void cup_jiggy_stats_refresh(void)
{
    stats_cup_text(&gMenuState->cupRecords[1], 8);
    stats_cup_text(&gMenuState->cupRecords[3], 9);
}

void tracksel_draw(void)
{
    s32 i, j;

    fe_item_draw2(&gMenuState->trackTitle);
    for (i = 0; i < 4; i++) {
        struct FeButton *button = &gMenuState->tracks[i];

        if (i == gGameMode.track) {
            text_sprite_wave_on(button->text.sprite);
            sprite_set_palette(button->panel.sprite, 0x25);
        } else {
            sprite_set_palette(button->panel.sprite, 0x22);
        }
        fe_item_draw2(button);
    }
    switch (gGameMode.gameType) {
    case 2:
        for (j = 0; j < 6; j++) {
            struct FeButton *button = &gMenuState->trackJiggies[j];

            if (j < gSaveData.jiggies[gGameMode.cup * 4 + gGameMode.track][gGameMode.jiggyClass])
                button->text.flags &= ~0x40;
            else
                button->text.flags |= 0x40;
            fe_item_draw2(button);
        }
        break;
    case 1:
        if (!gLinkActive)
            course_records_draw(1);
        break;
    }
}

void tracksel_highlight_update(s32 previous)
{
    text_sprite_wave_off(gMenuState->tracks[previous].text.sprite);
    gMenuState->tracks[previous].text.sprite = text_create_by_id(gCupCourseTexts[gGameMode.cup][previous], 2);
    gMenuState->tracks[gGameMode.track].text.sprite = text_create_by_id(gCupCourseTexts[gGameMode.cup][gGameMode.track], 0x1002);
    if (!gLinkActive && gGameMode.gameType == 1) {
        fe_time_sprite(&gMenuState->courseRecords[2], 0);
        fe_time_sprite(&gMenuState->courseRecords[3], 1);
        stats_name_text(&gMenuState->courseRecords[4], 1);      /* the wrong way round */
        stats_name_text(&gMenuState->courseRecords[5], 0);
    }
}

s32 plane_is_unlocked(s32 plane)
{
    switch (plane) {
    case 0:
        return 1;
    case 1:
        return unlock_flag_test(0x9E);
    case 2:
        return unlock_flag_test(0x9F);
    }
    return 0;
}

void planesel_highlight_update(s32 replace)
{
    struct FeItem *item = &gMenuState->planeName.text;
    s32 plane;

    if (replace)
        sprite_destroy(item->sprite);
    item->sprite = text_create_by_id(gPlaneNameTexts[gGameMode.plane], 2);
    sprite_set_layer(item->sprite, 25, 1);
    item->x = gPlaneNamePos[0] - (gTextWidth >> 1);
    sprite_set_layer(gMenuState->planeCursor.sprite, 30, 1);
    gMenuState->planeCursor.x = gMenuState->planes[plane = gGameMode.plane].text.x;
    gMenuState->planeCursor.y = gMenuState->planes[plane].text.y;
}

void planesel_draw(void)
{
    s32 i;

    if (gMenuState->planeChanged)
        planesel_highlight_update(1);
    fe_item_draw2(&gMenuState->planeName);
    if (gMenuState->step != STEP_ASK_RETURN) {
        if (gMenuState->phase == 1)
            gMenuState->planeCursor.flags = 0;
        else
            gMenuState->planeCursor.flags = 0x40;
        sprite_step_anim(gMenuState->planeCursor.sprite, 0x80);
        fe_item_draw(&gMenuState->planeCursor);
    }
    for (i = 0; i < 3; i++) {
        if (plane_is_unlocked(i)) {
            if (gMenuState->step != 8 || i != gGameMode.plane)
                sprite_anim_pingpong(gMenuState->planes[i].text.sprite, gPlaneAnimSpeeds[i]);
            fe_item_draw2(&gMenuState->planes[i]);
        }
    }
}

s32 planesel_update(s32 nextState, s32 leaveKind)
{
    s32 done = 0;
    s32 i;
    struct FeButton *item;
    struct FeItem *cursor;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        menu_draw_title(10, 2, 2, 10);
        for (i = 0; i < 3; i++) {
            if (plane_is_unlocked(i)) {
                item = &gMenuState->planes[i];
                if (sprite_gfx_is_compressed(gPlaneSprites[i]) && !sprite_gfx_is_loaded(gPlaneSprites[i]))
                    sprite_gfx_load(gPlaneSprites[i]);
                item->text.sprite = sprite_create(gPlaneSprites[i]);
                sprite_set_layer(item->text.sprite, 25, 1);
                item->text.x = gPlanePos[i].x;
                item->text.y = gPlanePos[i].y;
                item->text.flags = 0;
                item->text.slideFrom = gPlaneSlides[i].from;
                item->text.slideDelay = gPlaneSlides[i].delay;
                item->panel.sprite = sprite_create(0x89);
                sprite_set_layer(item->panel.sprite, 30, 1);
                item->panel.x = gPlanePos[i].x;
                item->panel.y = gPlanePos[i].y;
                item->panel.flags = 0;
                item->panel.slideFrom = gPlaneSlides[i].from;
                item->panel.slideDelay = gPlaneSlides[i].delay;
                sprite_set_frame(item->panel.sprite, gPlanePanelFrames[i] << 8);
                if (plane_is_unlocked(2)) {
                    item->text.y -= 20;
                    item->panel.y -= 20;
                }
            }
        }
        item = &gMenuState->planeName;
        item->text.y = gPlaneNamePos[1] - 8;
        item->text.flags = 0;
        item->text.slideFrom = 4;
        item->text.slideDelay = 0;
        if (sprite_gfx_is_compressed(0x57) && !sprite_gfx_is_loaded(0x57))
            sprite_gfx_load(0x57);
        sprite_res_set_shared(0x57);
        item->panel.sprite = sprite_create(0x57);
        sprite_set_layer(item->panel.sprite, 30, 1);
        item->panel.x = gPlaneNamePos[0];
        item->panel.y = gPlaneNamePos[1];
        item->panel.flags = 0;
        item->panel.slideFrom = 3;
        item->panel.slideDelay = 0;
        if (sprite_gfx_is_compressed(0x7E) && !sprite_gfx_is_loaded(0x7E))
            sprite_gfx_load(0x7E);
        cursor = &gMenuState->planeCursor;
        cursor->sprite = sprite_create(0x7E);
        cursor->flags = 0;
        planesel_highlight_update(0);
        gMenuState->step = 3;
        break;
    case 3:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 5;
        break;
    case 5:
        gMenuState->planeChanged = 0;
        switch (gMenuState->action[0]) {
        case 5:
        case 6:
            gMenuState->step = STEP_LEAVE;
            break;
        case 2:
            if (plane_is_unlocked(2) && gGameMode.plane != 2) {
                gMenuState->planeChanged = 1;
                gGameMode.plane = 2;
            }
            break;
        case 3:
            if (gGameMode.plane != 0) {
                gMenuState->planeChanged = 1;
                gGameMode.plane = 0;
            }
            break;
        case 4:
            if (plane_is_unlocked(1) && gGameMode.plane != 1) {
                gMenuState->planeChanged = 1;
                gGameMode.plane = 1;
            }
            break;
        case 7:
            gMenuState->nextState = gMenuStates[gGameMode.state].backState;
            gMenuState->step = STEP_BACK;
            break;
        case 8:
            gMenuState->step = STEP_ASK_RETURN;
            break;
        }
        if (gMenuState->planeChanged)
            gMenuState->soundCue = 1;
        break;
    case STEP_LEAVE:
        done = fe_leave_wipe_update(leaveKind);
        break;
    case STEP_BACK:
        done = fe_leave_wipe_update(1);
        break;
    case STEP_ASK_RETURN:
        done = fe_slide_out(20, 1);
        break;
    }
    if (done) {
        for (i = 0; i < 3; i++) {
            if (sprite_gfx_is_compressed(gPlaneSprites[i]) && sprite_gfx_is_loaded(gPlaneSprites[i]))
                sprite_gfx_unload(gPlaneSprites[i]);
        }
        fe_goto_state(nextState);
        return 1;
    }
    fe_bg_scroll_update();
    planesel_draw();
    return 0;
}

s32 classsel_update(u32 *choice, s32 nextState, s32 leaveKind)
{
    s32 done = 0;
    u32 i;
    struct FeButton *item;
    struct FeItem *cursor;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        if (gGameMode.gameType == 0)
            menu_set_background(1, gClassBackgrounds[*choice]);
        switch (gGameMode.gameType) {
        case 0:
            menu_draw_title(8, 2, 2, 10);
            break;
        case 1:
        case 2:
            menu_draw_title(11, 2, 2, 10);
            break;
        }
        for (i = 0; i < 4; i++) {
            if (class_is_unlocked(i)) {
                item = &gMenuState->classIcons[i];
                if (sprite_gfx_is_compressed(gClassSprites[i]) && !sprite_gfx_is_loaded(gClassSprites[i]))
                    sprite_gfx_load(gClassSprites[i]);
                item->text.sprite = sprite_create(gClassSprites[i]);
                sprite_set_layer(item->text.sprite, 25, 1);
                sprite_set_anim(item->text.sprite, gClassSpriteAnims[i], 0);
                item->text.x = gClassPos[i].x;
                item->text.y = gClassPos[i].y;
                item->text.flags = 0;
                item->text.slideFrom = gClassSlides[i].from;
                item->text.slideDelay = gClassSlides[i].delay;
                sprite_set_frame(item->text.sprite, (i & 3) << 8);
                if (sprite_gfx_is_compressed(0x89) && !sprite_gfx_is_loaded(0x89))
                    sprite_gfx_load(0x89);
                item->panel.sprite = sprite_create(0x89);
                sprite_set_layer(item->panel.sprite, 30, 1);
                item->panel.x = gClassPos[i].x;
                item->panel.y = gClassPos[i].y;
                item->panel.flags = 0;
                item->panel.slideFrom = gClassSlides[i].from;
                item->panel.slideDelay = gClassSlides[i].delay;
                sprite_set_frame(item->panel.sprite, gClassPanelFrames[i] << 8);
                if (i == 0 && !class_is_unlocked(1) && !class_is_unlocked(2) && !class_is_unlocked(3)) {
                    item->text.x = 120;
                    item->text.y = 80;
                    item->panel.x = 120;
                    item->panel.y = 80;
                }
            }
        }
        item = &gMenuState->className;
        item->text.y = gClassNamePos[1] - 8;
        item->text.flags = 0;
        item->text.slideFrom = 4;
        item->text.slideDelay = 0;
        if (sprite_gfx_is_compressed(0x57) && !sprite_gfx_is_loaded(0x57))
            sprite_gfx_load(0x57);
        sprite_res_set_shared(0x57);
        item->panel.sprite = sprite_create(0x57);
        sprite_set_layer(item->panel.sprite, 30, 1);
        item->panel.x = gClassNamePos[0];
        item->panel.y = gClassNamePos[1];
        item->panel.flags = 0;
        item->panel.slideFrom = 3;
        item->panel.slideDelay = 0;
        if (sprite_gfx_is_compressed(0x7E) && !sprite_gfx_is_loaded(0x7E))
            sprite_gfx_load(0x7E);
        cursor = &gMenuState->classCursor;
        cursor->sprite = sprite_create(0x7E);
        cursor->flags = 0;
        classsel_highlight_update(*choice, 0);
        gMenuState->step = 3;
        break;
    case 3:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 5;
        break;
    case 5:
        gMenuState->classChanged = 0;
        if (gMenuState->bgFade == 0) {
            switch (gMenuState->action[0]) {
            case 5:
            case 6:
                if (leaveKind == 3)
                    wipe_start_full(1, 0);
                gMenuState->step = STEP_LEAVE;
                break;
            case 1:
                if (class_is_unlocked(2) && *choice != 2) {
                    gMenuState->classChanged = 1;
                    *choice = 2;
                    if (gGameMode.gameType == 0)
                        menu_set_background(1, gClassBackgrounds[2]);
                }
                break;
            case 2:
                if (class_is_unlocked(3) && *choice != 3) {
                    gMenuState->classChanged = 1;
                    *choice = 3;
                    if (gGameMode.gameType == 0)
                        menu_set_background(1, gClassBackgrounds[3]);
                }
                break;
            case 3:
                if (*choice != 0) {
                    gMenuState->classChanged = 1;
                    *choice = 0;
                    if (gGameMode.gameType == 0)
                        menu_set_background(1, gClassBackgrounds[0]);
                }
                break;
            case 4:
                if (class_is_unlocked(1) && *choice != 1) {
                    gMenuState->classChanged = 1;
                    *choice = 1;
                    if (gGameMode.gameType == 0)
                        menu_set_background(1, gClassBackgrounds[1]);
                }
                break;
            case 7:
                gMenuState->nextState = gMenuStates[gGameMode.state].backState;
                gMenuState->step = STEP_BACK;
                break;
            case 8:
                gMenuState->step = STEP_ASK_RETURN;
                break;
            }
        }
        if (gMenuState->classChanged)
            gMenuState->soundCue = 1;
        break;
    case STEP_LEAVE:
        done = fe_leave_wipe_update(leaveKind);
        break;
    case STEP_BACK:
        done = fe_leave_wipe_update(1);
        break;
    case STEP_ASK_RETURN:
        done = fe_slide_out(20, 1);
        break;
    }
    if (done) {
        for (i = 0; i < 4; i++) {
            if (sprite_gfx_is_compressed(gClassSprites[i]) && sprite_gfx_is_loaded(gClassSprites[i]))
                sprite_gfx_unload(gClassSprites[i]);
        }
        /* without the second plane there is no plane page to go back to */
        if (gMenuState->step == STEP_BACK && !unlock_flag_test(0x9E))
            gMenuState->nextState = gMenuStates[gGameMode.state - 1].backState;
        else
            fe_goto_state(nextState);
        return 1;
    }
    fe_bg_scroll_update();
    classsel_draw(*choice);
    return 0;
}

#define SOUND_CUE(cue) \
    do { \
        gMenuState->soundCue = cue; \
    } while (0)

/* Unlock flags of the cups: 0x71-0x74 Bottles, 0x75-0x78 Grunty */
static inline s32 class_flag(s32 class)
{
    return class * 4;
}
static inline s32 cup_flag(s32 cup)
{
    return cup + 0x71;
}
s32 cupsel_update(s32 nextState, s32 leaveKind)
{
    struct FeResultRow *row;
    struct FeButton *item;
    s32 i, j, m, n;
    s32 harder, cup, old;
    s32 background;
    s32 ret, done, draw, class;

    if (tt_class_index() == 1)
        background = 2;
    else
        background = 0;
    done = 0;
    ret = 0;
    draw = 1;
    switch (gMenuState->step) {
    case 0:
        if (gBgSystem->page != 3) {
            bg_free();
            fe_open_page(3);
            fe_bg_blend_init(3, 3);
        }
        menu_draw_title(4, 4, 3, 0);
        fe_slide_setup(30, 8, 8);
        switch (gGameMode.gameType) {
        case 0:
            menu_set_background(background, gCupBackgrounds[gGameMode.cup]);
            gMenuState->cupOpponentShown = 0;
            if (!gLinkActive)
                gMenuState->cupOpponentShown = 1;
            break;
        case 1:
            if (!gLinkActive)
                cup_records_create();
            menu_set_background(3, 0);
            gMenuState->cupOpponentShown = 0;
            break;
        case 2:
            if (!gLinkActive)
                cup_jiggy_stats_create();
            menu_set_background(0, 1);
            gMenuState->cupOpponentShown = 0;
            break;
        }
        if (tt_class_index() == 1)
            class = 1;
        else
            class = 0;
        if (!unlock_flag_test(class_flag(tt_class_index()) + cup_flag(gGameMode.cup)))
            gGameMode.cup = 0;
        if (sprite_gfx_is_compressed(0x61) && !sprite_gfx_is_loaded(0x61))
            sprite_gfx_load(0x61);
        for (i = 0; i < 4; i++) {
            row = &gMenuState->cups[i];
            if (sprite_gfx_is_compressed(gCupSprites[i][class]) && !sprite_gfx_is_loaded(gCupSprites[i][class]))
                sprite_gfx_load(gCupSprites[i][class]);
            row->name.sprite = sprite_create(0x61);
            sprite_set_layer(row->name.sprite, 25, 1);
            row->name.x = gCupSelectPos[i].x;
            row->name.y = gCupSelectPos[i].y;
            row->name.flags = 0;
            row->name.slideFrom = gCupSelectSlides[i].from;
            row->name.slideDelay = gCupSelectSlides[i].delay;
            if (tt_class_index() == 1) {
                if (unlock_flag_test(i + 0x75))
                    row->icon.sprite = text_create_by_id(gGruntyCupNameTexts[i], 0x1003);
                else
                    row->icon.sprite = text_create_by_id(0x45, 3);
            } else {
                if (unlock_flag_test(i + 0x71))
                    row->icon.sprite = text_create_by_id(gBottlesCupNameTexts[i], 0x1003);
                else
                    row->icon.sprite = text_create_by_id(0x45, 3);
            }
            sprite_set_layer(row->icon.sprite, 22, 1);
            row->icon.x = gCupSelectPos[i].x + 35;
            row->icon.y = gCupSelectPos[i].y - 8;
            row->icon.flags = 0;
            row->icon.slideFrom = gCupSelectSlides[i].from;
            row->icon.slideDelay = gCupSelectSlides[i].delay;
            row->panel.sprite = sprite_create(title_panel_sprite_by_width(130));
            sprite_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = gCupSelectPos[i].x + 100;
            row->panel.y = gCupSelectPos[i].y;
            row->panel.flags = 0;
            row->panel.slideFrom = gCupSelectSlides[i].from;
            row->panel.slideDelay = gCupSelectSlides[i].delay;
            gMenuState->cupScale[i] = 0x80;
        }
        if (gMenuState->cupOpponentShown) {
            for (i = 0; i < 4; i++) {
                if (sprite_gfx_is_compressed(gCharSelectSprites[gCupDuelOpponents[i][class]])
                    && !sprite_gfx_is_loaded(gCharSelectSprites[gCupDuelOpponents[i][class]]))
                    sprite_gfx_load(gCharSelectSprites[gCupDuelOpponents[i][class]]);
            }
            if (sprite_gfx_is_compressed(0x88) && !sprite_gfx_is_loaded(0x88))
                sprite_gfx_load(0x88);
            cupsel_highlight_update(0);
            for (j = 0; j < 2; j++) {
                item = &gMenuState->cupPictures[j];
                switch (j) {
                case 0:
                    item->text.flags = 0;
                    item->text.slideFrom = 1;
                    item->text.slideDelay = 0;
                    break;
                case 1:
                    item->text.flags = 0;
                    item->text.slideFrom = 1;
                    item->text.slideDelay = 0;
                    break;
                }
                item->text.x = gCupEmblemPos[j].x;
                item->text.y = gCupEmblemPos[j].y - 2;
                item->panel.sprite = sprite_create(0x88);
                sprite_set_layer(item->panel.sprite, 30, 1);
                item->panel.x = gCupEmblemPos[j].x;
                item->panel.y = gCupEmblemPos[j].y;
                item->panel.flags = 0;
                item->panel.slideFrom = 1;
                item->panel.slideDelay = 0;
            }
        }
        if (!gLinkActive && gCubeWipe) {
            switch (gGameMode.gameType) {
            case 1:
            case 2:
                gMenuState->windowFlags = 1;
                break;
            }
        }
        gMenuState->step = 1;
        break;
    case 1:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 3;
        break;
    case 3:
        if (gMenuState->slideTimer == 0) {
            if (!gLinkActive) {
                switch (gGameMode.gameType) {
                case 1:
                case 2:
                    gMenuState->windowFlags = 1;
                    break;
                }
            }
            gMenuState->step = 5;
        }
        break;
    case 5:
        if (tt_class_index() == 1)
            harder = 1;
        else
            harder = 0;
        switch (gMenuState->action[0]) {
        case 1:
            old = gGameMode.cup;
            cup = old - 1;
            if (old == 0)
                cup = 3;
            if (unlock_flag_test(class_flag(harder) + cup_flag(cup))) {
                SOUND_CUE(1);
                gGameMode.cup = cup;
                gGameMode.track = 0;
                cupsel_highlight_update(old);
                switch (gGameMode.gameType) {
                case 0:
                    menu_set_background(background, gCupBackgrounds[gGameMode.cup]);
                    break;
                case 1:
                    if (!gLinkActive)
                        cup_records_refresh();
                    break;
                case 2:
                    if (!gLinkActive)
                        cup_jiggy_stats_refresh();
                    break;
                }
            }
            break;
        case 2:
            old = gGameMode.cup;
            cup = old + 1;
            if (old == 3)
                cup = 0;
            if (unlock_flag_test(class_flag(harder) + cup_flag(cup))) {
                SOUND_CUE(1);
                gGameMode.cup = cup;
                gGameMode.track = 0;
                cupsel_highlight_update(old);
                switch (gGameMode.gameType) {
                case 0:
                    menu_set_background(background, gCupBackgrounds[gGameMode.cup]);
                    break;
                case 1:
                    if (!gLinkActive)
                        cup_records_refresh();
                    break;
                case 2:
                    if (!gLinkActive)
                        cup_jiggy_stats_refresh();
                    break;
                }
            }
            break;
        case 5:
        case 6:
            text_sprite_wave_off(gMenuState->cups[gGameMode.cup].icon.sprite);
            switch (gGameMode.gameType) {
            case 1:
            case 2:
                gMenuState->soundCue = 2;
                gMenuState->bgFade = 9;
                for (i = 0; i < 4; i++) {
                    row = &gMenuState->cups[i];
                    row->name.slideFrom = 4;
                    row->icon.slideFrom = 3;
                    row->panel.slideFrom = 3;
                }
                gMenuState->step = 8;
                break;
            default:
                gMenuState->soundCue = 4;
                if (leaveKind == 3)
                    wipe_start_full(1, 0);
                gMenuState->step = STEP_LEAVE;
                break;
            }
            break;
        case 7:
            gMenuState->soundCue = 5;
            switch (gGameMode.gameType) {
            case 1:
            case 2:
                gMenuState->bgFade = 9;
                break;
            }
            gMenuState->step = STEP_BACK;
            break;
        case 8:
            switch (gGameMode.gameType) {
            case 1:
            case 2:
                gMenuState->bgFade = 9;
                break;
            }
            gMenuState->step = STEP_ASK_RETURN;
            break;
        }
        break;
    case 8:
        if (fe_slide_out(35, 1)) {
            for (m = 0; m < 4; m++) {
                sprite_destroy(gMenuState->cups[m].name.sprite);
                sprite_destroy(gMenuState->cups[m].panel.sprite);
                sprite_destroy(gMenuState->cups[m].icon.sprite);
            }
            if (gMenuState->cupOpponentShown) {
                for (n = 0; n < 2; n++) {
                    sprite_destroy(gMenuState->cupPictures[n].text.sprite);
                    sprite_destroy(gMenuState->cupPictures[n].panel.sprite);
                }
            }
            draw = 0;
            done = 1;
            gMenuState->step = STEP_LEAVE;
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
    if (draw)
        cupsel_draw();
    if (done) {
        if (gGameMode.gameType == 0)
            gGameMode.track = 0;
        fe_goto_state(nextState);
        ret = 1;
    }
    return ret;
}

s32 tracksel_update(s32 nextState, s32 leaveKind)
{
    struct FeButton *button;
    struct FeButton *title;
    s32 i, j, track;
    s32 ret, done;

    done = 0;
    ret = 0;
    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        switch (gGameMode.gameType) {
        case 2:
            menu_set_background(0, 1);
            gMenuState->cupOpponentShown = 0;
            if (sprite_gfx_is_compressed(0x88) && !sprite_gfx_is_loaded(0x88))
                sprite_gfx_load(0x88);
            sprite_res_set_shared(0x88);
            sprite_res_set_shared(0xA8);
            for (j = 0; j < 6; j++) {
                struct FeButton *button = &gMenuState->trackJiggies[j];

                button->panel.sprite = sprite_create(0x88);
                sprite_set_layer(button->panel.sprite, 30, 1);
                button->panel.x = gTrackSelectJiggyX[j];
                button->panel.y = 140;
                button->panel.slideFrom = 1;
                button->panel.slideDelay = 0;
                button->text.sprite = sprite_create(0xA8);
                sprite_set_layer(button->text.sprite, 25, 1);
                button->text.x = button->panel.x - 1;
                button->text.y = button->panel.y - 1;
                button->text.slideFrom = 1;
                button->text.slideDelay = 0;
                sprite_set_scale(button->text.sprite, 0x58, 0x58, 0);
            }
            break;
        case 1:
            if (!gLinkActive)
                course_records_create(1);
            menu_set_background(3, 0);
            gMenuState->cupOpponentShown = 0;
            break;
        }
        menu_draw_title(9, 4, 3, 0);
        fe_slide_setup(35, 8, 8);
        title = &gMenuState->trackTitle;
        if (tt_class_index() == 1)
            title->text.sprite = text_create_by_id(gGruntyCupTitleTexts[gGameMode.cup], 3);
        else
            title->text.sprite = text_create_by_id(gBottlesCupTitleTexts[gGameMode.cup], 3);
        sprite_set_layer(title->text.sprite, 22, 1);
        title->text.x = 120 - (gTextWidth >> 1);
        title->text.y = 34;
        title->text.flags = 0;
        title->text.slideFrom = 1;
        title->text.slideDelay = 13;
        if (sprite_gfx_is_compressed(0x60) && !sprite_gfx_is_loaded(0x60))
            sprite_gfx_load(0x60);
        sprite_res_set_shared(0x60);
        title->panel.sprite = sprite_create(0x52);
        sprite_set_layer(title->panel.sprite, 30, 1);
        title->panel.x = 120;
        title->panel.y = 42;
        title->panel.flags = 0;
        title->panel.slideFrom = 1;
        title->panel.slideDelay = 13;
        sprite_set_palette(title->panel.sprite, 0x25);
        for (i = 0; i < 4; i++) {
            button = &gMenuState->tracks[i];
            if (i == gGameMode.track)
                button->text.sprite = text_create_by_id(gCupCourseTexts[gGameMode.cup][i], 0x1002);
            else
                button->text.sprite = text_create_by_id(gCupCourseTexts[gGameMode.cup][i], 2);
            sprite_set_layer(button->text.sprite, 22, 1);
            button->text.x = 120 - (gTextWidth >> 1);
            button->text.y = gTrackSelectPos[i].y - 8;
            button->text.flags = 0;
            button->text.slideFrom = gTrackSelectSlides[i].from;
            button->text.slideDelay = gTrackSelectSlides[i].delay;
            button->panel.sprite = sprite_create(panel_sprite_by_width(130));
            sprite_set_layer(button->panel.sprite, 30, 1);
            button->panel.x = gTrackSelectPos[i].x + 73;
            button->panel.y = gTrackSelectPos[i].y;
            button->panel.flags = 0;
            button->panel.slideFrom = gTrackSelectSlides[i].from;
            button->panel.slideDelay = gTrackSelectSlides[i].delay;
        }
        if (gGameMode.feReturn == 3) {
            if (!gLinkActive && gGameMode.gameType == 1)
                gMenuState->windowFlags = 1;
            gGameMode.feReturn = 0;
            wipe_start_full(1, 1);
            gMenuState->slideTimer = 0;
            gMenuState->step = 1;
        } else {
            gMenuState->step = 2;
        }
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gMenuState->step = 2;
        break;
    case 2:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 3;
        break;
    case 3:
        if (gMenuState->slideTimer == 0) {
            if (!gLinkActive && gGameMode.gameType == 1)
                gMenuState->windowFlags = 1;
            gMenuState->step = 5;
        }
        break;
    case 5:
        switch (gMenuState->action[0]) {
        case 1:
            gMenuState->soundCue = 1;
            track = gGameMode.track;
            if (track == 0)
                gGameMode.track = 3;
            else
                gGameMode.track = track - 1;
            tracksel_highlight_update(track);
            break;
        case 2:
            gMenuState->soundCue = 1;
            track = gGameMode.track;
            if (track == 3)
                gGameMode.track = 0;
            else
                gGameMode.track = track + 1;
            tracksel_highlight_update(track);
            break;
        case 5:
        case 6:
            gMenuState->soundCue = 4;
            if (leaveKind == 3)
                wipe_start_full(1, 0);
            gMenuState->step = STEP_LEAVE;
            break;
        case 7:
            gMenuState->soundCue = 3;
            if (gGameMode.gameType == 1)
                gMenuState->bgFade = 9;
            for (i = 0; i < 4; i++) {
                button = &gMenuState->tracks[i];
                button->text.slideFrom = 4;
                button->panel.slideFrom = 3;
            }
            gMenuState->trackTitle.text.slideFrom = 2;
            gMenuState->trackTitle.text.slideDelay = 15;
            gMenuState->trackTitle.panel.slideFrom = 2;
            gMenuState->trackTitle.panel.slideDelay = 15;
            gMenuState->step = STEP_BACK;
            break;
        case 8:
            if (gGameMode.gameType == 1)
                gMenuState->bgFade = 9;
            gMenuState->step = STEP_ASK_RETURN;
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
        if (gGameMode.gameType == 2 && sprite_gfx_is_compressed(0x88) && sprite_gfx_is_loaded(0x88))
            sprite_gfx_unload(0x88);
        fe_goto_state(nextState);
        ret = 1;
    } else {
        tracksel_draw();
    }
    return ret;
}

s32 menu_character_select(s32 nextState, s32 leaveKind)
{
    s32 ret, done;

    done = 0;
    ret = 0;
    switch (gMenuState->step) {
    case 0: {
        struct FeButton *button;
        struct FeItem *item;
        s32 i, player, row, icon;

        fe_open_page(3);
        switch (gGameMode.state) {
        case 3:
            break;
        case 29:
            menu_set_background(0, 1);
            break;
        case 37:
            menu_set_background(3, 0);
            break;
        }
        menu_draw_title(3, 2, 2, 10);
        for (i = 0; i < 9; i++) {
            s32 sprite;

            button = &gMenuState->characters[i];
            if (unlock_flag_test(i + 0x64))
                sprite = gCharSelectSprites[i];
            else
                sprite = 0x7C;
            LOAD_SPRITE(sprite);
            button->text.sprite = sprite_create(sprite);
            sprite_set_layer(button->text.sprite, gCharSelectLayers[i].x, 1);
            sprite_set_anim(button->text.sprite, gCharSelectIdleAnims[i], 0);
            button->text.x = gCharSelectPos[i].x;
            button->text.y = gCharSelectPos[i].y;
            button->text.flags = 0;
            button->text.slideFrom = gCharSelectSlides[i].from;
            button->text.slideDelay = gCharSelectSlides[i].delay;
            sprite_set_frame(button->text.sprite, (i & 3) << 8);
            LOAD_SPRITE(0x89);
            button->panel.sprite = sprite_create(0x89);
            sprite_set_layer(button->panel.sprite, gCharSelectLayers[i].y, 1);
            button->panel.x = gCharSelectPos[i].x;
            button->panel.y = gCharSelectPos[i].y;
            button->panel.flags = 0;
            button->panel.slideFrom = gCharSelectSlides[i].from;
            button->panel.slideDelay = gCharSelectSlides[i].delay;
            sprite_set_frame(button->panel.sprite, gCharSelectPanelFrames[i] << 8);
        }
        button = &gMenuState->charName;
        button->text.y = gCharSelectNamePos[1] - 8;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        LOAD_SPRITE(0x57);
        sprite_res_set_shared(0x57);
        button->panel.sprite = sprite_create(0x57);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = gCharSelectNamePos[0];
        button->panel.y = gCharSelectNamePos[1];
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;
        for (player = 0; player < gGameMode.playerCount; player++) {
            gMenuState->charChosen[player] = 0;
            item = &gMenuState->charCursors[player];
            if (gLinkActive) {
                LOAD_SPRITE(0x7F);
                sprite_res_set_shared(0x7F);
                item->sprite = sprite_create(0x7F);
                sprite_set_frame(item->sprite, player << 8);
            } else {
                LOAD_SPRITE(0x7E);
                item->sprite = sprite_create(0x7E);
            }
            item->flags = 0;
        }
        item = &gMenuState->ratingBox;
        LOAD_SPRITE(0x8B);
        item->sprite = sprite_create(0x8B);
        sprite_set_layer(item->sprite, 30, 1);
        item->x = 232;
        item->y = 220;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;
        gMenuState->ratingBoxY = 220;
        LOAD_SPRITE(0x8C);
        for (row = 0; row < 3; row++) {
            for (icon = 0; icon < 3; icon++) {
                item = &gMenuState->ratings[row][icon];
                item->sprite = sprite_create(0x8C);
                sprite_set_layer(item->sprite, 25, 1);
                sprite_set_anim(item->sprite, row, 0x100);
                item->x = -1;
                item->y = -1;
                item->flags = 0;
                item->slideFrom = 0;
                item->slideDelay = 0;
            }
        }
        gMenuState->blink = 0;
        item = &gMenuState->ratingHint;
        LOAD_SPRITE(0x23);
        item->sprite = sprite_create(0x23);
        sprite_set_layer(item->sprite, 25, 1);
        sprite_set_anim(item->sprite, 8, 0);
        item->x = 200;
        item->y = 140;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;
        charsel_name_update(0);
        charsel_cursors_place();
        gMenuState->step = 3;
        break;
    }
    case 3:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 5;
        break;
    case 5: {
        s32 ready = 1;
        s32 moved = 0;
        s32 i;

        for (i = 0; i < gGameMode.playerCount; i++) {
            switch (gMenuState->charChosen[i]) {
            case 0: {
                s32 character;

                ready = 0;
                gMenuState->charChanged[i] = 0;
                character = gGameMode.chosenChars[i];
                switch (gMenuState->action[i]) {
                case 3:
                    gMenuState->charChanged[i] = 1;
                    do {
                        character = gCharSelectMoves[character].left;
                    } while (!unlock_flag_test(character + 0x64));
                    break;
                case 4:
                    gMenuState->charChanged[i] = 1;
                    do {
                        character = gCharSelectMoves[character].right;
                    } while (!unlock_flag_test(character + 0x64));
                    break;
                case 1: {
                    s32 tries = 0;

                    do {
                        if (++tries > 2) {
                            gMenuState->charChanged[i] = 0;
                            character = gGameMode.chosenChars[i];
                        } else {
                            gMenuState->charChanged[i] = 1;
                            character = gCharSelectMoves[character].up;
                        }
                    } while (!unlock_flag_test(character + 0x64));
                    break;
                }
                case 2: {
                    s32 tries = 0;

                    do {
                        if (++tries > 2) {
                            gMenuState->charChanged[i] = 0;
                            character = gGameMode.chosenChars[i];
                        } else {
                            gMenuState->charChanged[i] = 1;
                            character = gCharSelectMoves[character].down;
                        }
                    } while (!unlock_flag_test(character + 0x64));
                    break;
                }
                case 5:
                case 6:
                    gMenuState->soundCue = 8;
                    sprite_set_anim(gMenuState->characters[gGameMode.chosenChars[i]].text.sprite,
                        gCharSelectChosenAnims[gGameMode.chosenChars[i]], 0);
                    gMenuState->charChosen[i] = 1;
                    break;
                case 7:
                    gMenuState->step = STEP_BACK;
                    break;
                case 8: {
                    s32 player;

                    for (player = 0; player < gGameMode.playerCount; player++)
                        gMenuState->charCursors[player].flags |= 0x40;
                    gMenuState->step = STEP_ASK_RETURN;
                    break;
                }
                }
                if (gMenuState->charChanged[i] && unlock_flag_test(character + 0x64)) {
                    moved = 1;
                    gGameMode.chosenChars[i] = character;
                    if (i == gGameMode.myLinkId)
                        gMenuState->soundCue = 1;
                }
                if (gJoyHeld.pressed & 0x100) {
                    if (gMenuState->ratingBoxY == 220)
                        gMenuState->ratingBoxY = 160;
                    else
                        gMenuState->ratingBoxY = 220;
                }
                break;
            }
            case 1:
                ready = 0;
                if (sprite_anim_once(gMenuState->characters[gGameMode.chosenChars[i]].text.sprite, 0x30))
                    gMenuState->charChosen[i] = 2;
                break;
            case 2:
                break;
            }
        }
        if (moved)
            charsel_cursors_place();
        if (ready)
            gMenuState->step = STEP_LEAVE;
        break;
    }
    case STEP_LEAVE:
        done = fe_leave_wipe_update(leaveKind);
        break;
    case STEP_BACK:
        done = fe_window_wipe();
        break;
    case STEP_ASK_RETURN:
        done = fe_slide_out(20, 1);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        s32 i;

        for (i = 0; i < 9; i++) {
            UNLOAD_SPRITE(gCharSelectSprites[i]);
            UNLOAD_SPRITE(0x8B);
            UNLOAD_SPRITE(0x8C);
            UNLOAD_SPRITE(0x23);
        }
        fe_goto_state(nextState);
        ret = 1;
    } else {
        charsel_draw();
    }
    return ret;
}

void charsel_draw(void)
{
    struct FeItem *box;
    struct FeItem *item;
    s32 i, k, row, icon;

    if (gMenuState->charChanged)        /* the array: always true */
        charsel_name_update(1);
    fe_item_draw2(&gMenuState->charName);
    if (gMenuState->step != STEP_ASK_RETURN) {
        s32 player;

        for (player = 0; player < gGameMode.playerCount; player++) {
            box = &gMenuState->charCursors[player];
            if (gMenuState->phase == 1)
                box->flags = 0;
            else
                box->flags = 0x40;
            if (!gLinkActive)
                sprite_step_anim(box->sprite, 0x80);
            fe_item_draw(box);
        }
    }
    for (i = 0; i < 9; i++) {
        s32 idle = 1;

        for (k = 0; k < gGameMode.playerCount; k++) {
            if (i == gGameMode.chosenChars[k] && gMenuState->charChosen[k] != 0)
                idle = 0;
        }
        if (idle) {
            if (unlock_flag_test(i + 0x64))
                sprite_anim_pingpong(gMenuState->characters[i].text.sprite, 0x18);
            else
                sprite_step_anim(gMenuState->characters[i].text.sprite, 0x18);
        }
        fe_item_draw2(&gMenuState->characters[i]);
    }
    box = &gMenuState->ratingBox;
    if (box->y < gMenuState->ratingBoxY) {
        box->y += 4;
        if (box->y > gMenuState->ratingBoxY)
            box->y = gMenuState->ratingBoxY;
    } else if (box->y > gMenuState->ratingBoxY) {
        box->y -= 4;
        if (box->y < gMenuState->ratingBoxY)
            box->y = gMenuState->ratingBoxY;
    }
    fe_item_draw(box);
    item = &gMenuState->ratingHint;
    gMenuState->blink += 4;
    if (gMenuState->ratingBoxY == 220 && box->y == 220 && gMenuState->blink >= 0)
        item->flags &= ~0x40;
    else
        item->flags |= 0x40;
    fe_item_draw(item);
    for (row = 0; row < 3; row++) {
        s32 value = gCharRatings[gGameMode.chosenChars[gGameMode.myLinkId]][row];

        for (icon = 0; icon < 3; icon++) {
            struct FeItem *item = &gMenuState->ratings[row][icon];
            s32 x = icon * 8 - 21;

            item->x = box->x + x;
            item->y = box->y + gCharRatingRowY[row];
            if (icon * 2 < value)
                item->flags &= ~0x40;
            else
                item->flags |= 0x40;
            if (icon == value >> 1 && (value & 1)) {
                item->flags &= ~0x40;
                sprite_set_frame(item->sprite, 0);
            } else {
                sprite_set_frame(item->sprite, 0x100);
            }
            fe_item_draw(item);
        }
    }
}

#endif
