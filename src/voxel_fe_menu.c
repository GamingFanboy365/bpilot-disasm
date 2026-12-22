/* Front end: YES / NO page; character, class, cup and course pages: drawing and highlighting */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

extern struct CubeWipe *gCubeWipe;
extern const struct FePos gCharSelectLayers[9];
extern const struct FePos gCharSelectPos[9];
extern const s32 gCharNameTexts[9];
extern const s32 gCharSelectNamePos[2];
extern const s32 gCharSelectSprites[9];
extern const s32 gCharRatingRowY[3];
extern const s32 gCharRatings[9][3];
extern const s32 gClassNameTexts[4];
extern const s32 gClassNamePos[2];
extern const s32 gPlaneNameTexts[3];
extern const s32 gPlaneNamePos[2];
extern const s32 gPlaneAnimSpeeds[3];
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
                gGameMode.unk10 = -1;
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
        button = &gMenuState->cupTrophy;
        if (gCupAnimLoops[gGameMode.cup][tt_class_index()])
            sprite_step_anim(button->text.sprite, gCupAnimSpeeds[gGameMode.cup][tt_class_index()]);
        else
            sprite_anim_pingpong(button->text.sprite, gCupAnimSpeeds[gGameMode.cup][tt_class_index()]);
        fe_item_draw2(button);
        button = &gMenuState->cupOpponent;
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
        boss = &gMenuState->cupOpponent;
        if (sprite_gfx_is_compressed(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]])
            && !sprite_gfx_is_loaded(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]]))
            sprite_gfx_load(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]]);
        boss->text.sprite = sprite_create(gCharSelectSprites[gCupDuelOpponents[gGameMode.cup][class]]);
        sprite_set_layer(boss->text.sprite, 25, 1);
        trophy = &gMenuState->cupTrophy;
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

#endif
