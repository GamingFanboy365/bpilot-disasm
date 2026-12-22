/* Front end: the page after a cup or with a new rosette, time sheet, trophy page */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

struct TimeSheetRow {
    s32 y;
    s32 text;
    s32 delay;
};

struct ClassRosette {
    s32 rosette;
    s32 flag;
};

extern u32 gFrameCount;
extern const s16 gSinTable256[256];
extern const struct FePicture gRosetteItems[9];
extern const struct FePicture gTrophyItems[10];
extern const s32 gCupTrophies[4][2];
extern const s32 gBottlesCupTitleTexts[4];
extern const s32 gGruntyCupTitleTexts[4];
extern const s32 gCupCourseTexts[4][5];
extern const s32 gCharPaletteRows[9];
extern const s32 gCharRacerSprites[9];
extern const struct ClassRosette gClassRosettes[4];
extern const struct TimeSheetRow gTimeSheetLapRows[3];
extern const struct FePos gResultsPanelPos;

extern void pal_bg_rotate(s32 first, s32 last, s32 step);
extern void pal_bg_save(u16 *buf, s32 first, s32 count);
extern void pal_bg_restore(u16 *buf, s32 first, s32 count);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern void audio_fx_volume_mod(s32 handle, s32 volume);
extern void audio_fx_pitch_mod(s32 handle, s32 pitch);
extern void audio_halt_fx(s32 handle);
extern void trophy_store(s32 trophy);
extern void pages_award(s32 pages);
extern void course_records_create(s32 noPanel);
extern void fe_slide_setup(s32 time, s32 x, s32 y);
extern s32 tt_all_times_beaten(s32 class);
extern void timesheet_draw(void);
extern void trophy_sparkle_place(const struct FeItem *picture, struct FeItem *sparkle);
extern s32 sprite_anim_once(s32 sprite, s32 speed);
extern void sprite_free_compressed(void);
extern void sprite_gfx_unload(s32 resource);

/* The character flies past behind the picture and comes back in front of it */
void rosette_page_draw(void)
{
    struct FeItem *item;
    s32 wave;
    u16 scale;
    s32 front;
    u32 step;
    s16 frame;

    if (!gMenuState->paletteWait) {
        gMenuState->paletteWait = 3;
        pal_bg_rotate(17, 31, -1);
    } else {
        gMenuState->paletteWait--;
    }
    gMenuState->pulse += 6;
    wave = gSinTable256[gMenuState->pulse >> 1];
    scale = wave + 0x80;
    item = &gMenuState->rosettePicture;
    if (gMenuState->rosetteShown) {
        if (gRosetteItems[gMenuState->rosette].pingpong)
            sprite_anim_pingpong(item->sprite, gRosetteItems[gMenuState->rosette].speed);
        else
            sprite_step_anim(item->sprite, gRosetteItems[gMenuState->rosette].speed);
    } else {
        if (gTrophyItems[gMenuState->rosette].pingpong)
            sprite_anim_pingpong(item->sprite, gTrophyItems[gMenuState->rosette].speed);
        else
            sprite_step_anim(item->sprite, gTrophyItems[gMenuState->rosette].speed);
    }
    sprite_set_scale(item->sprite, scale, scale, 0);
    fe_item_draw(item);
    fe_item_draw2(&gMenuState->rosetteText);
    front = 1;
    step = gMenuState->flyerStep;
    switch (step) {
    case 0:
        gMenuState->flyer.text.x += 2;
        gMenuState->flyer.panel.x += 2;
        if (gMenuState->flyer.text.x > 260) {
            gMenuState->flyerWait = 60;
            gMenuState->flyerStep = step + 1;
        }
        if (gMenuState->flyer.text.x < 120) {
            gMenuState->flyerVolume++;
        } else {
            if ((gMenuState->flyerVolume > 0) & (gFrameCount & 1))
                gMenuState->flyerVolume--;
            gMenuState->flyerPitch -= 0x100;
        }
        break;
    case 1:
        if (gMenuState->flyerWait == 0) {
            gMenuState->flyerVolume = 1;
            gMenuState->flyerPitch = 0x14000;
            gMenuState->flyer.text.flags |= 1;
            gMenuState->flyer.panel.flags |= 1;
            sprite_set_scale(gMenuState->flyer.text.sprite, 0x100, 0x100, 0);
            sprite_set_scale(gMenuState->flyer.panel.sprite, 0x100, 0x100, 0);
            gMenuState->flyer.text.y = 120;
            gMenuState->flyer.panel.y = 120;
            sprite_set_layer(gMenuState->flyer.panel.sprite, 25, 0);
            gMenuState->flyerStep++;
        } else {
            gMenuState->flyerWait--;
            if (gMenuState->flyerVolume > 0)
                gMenuState->flyerVolume--;
        }
        break;
    case 2:
        gMenuState->flyer.text.x -= 3;
        gMenuState->flyer.panel.x -= 3;
        if (gMenuState->flyer.text.x < -20) {
            gMenuState->flyerWait = 60;
            gMenuState->flyerStep = 3;
        }
        front = 0;
        if (gMenuState->flyer.text.x > 120) {
            if (gMenuState->flyerVolume < 250)
                gMenuState->flyerVolume += 3;
        } else {
            if (gMenuState->flyerVolume > 1)
                gMenuState->flyerVolume -= 2;
            gMenuState->flyerPitch -= 0x100;
        }
        break;
    case 3:
        if (gMenuState->flyerWait == 0) {
            gMenuState->flyerVolume = 1;
            gMenuState->flyerPitch = 0x14000;
            gMenuState->flyer.text.flags &= ~1;
            gMenuState->flyer.panel.flags &= ~1;
            sprite_set_scale(gMenuState->flyer.text.sprite, 0x80, 0x80, 0);
            sprite_set_scale(gMenuState->flyer.panel.sprite, 0x80, 0x80, 0);
            gMenuState->flyer.text.y = 50;
            gMenuState->flyer.panel.y = 50;
            sprite_set_layer(gMenuState->flyer.panel.sprite, 25, 1);
            gMenuState->flyerStep = 0;
        } else {
            gMenuState->flyerWait--;
            if (gMenuState->flyerVolume > 0)
                gMenuState->flyerVolume--;
        }
        break;
    }
    audio_fx_volume_mod(gMenuState->flyerSound, gMenuState->flyerVolume);
    audio_fx_pitch_mod(gMenuState->flyerSound, gMenuState->flyerPitch);
    gMenuState->flyerRoll += 3;
    frame = (gSinTable256[gMenuState->flyerRoll] << 1) + 0x880;
    if ((s8)gMenuState->flyerRoll >= 0)
        sprite_set_layer(gMenuState->flyer.text.sprite, 22, front);
    else
        sprite_set_layer(gMenuState->flyer.text.sprite, 30, front);
    sprite_set_frame(gMenuState->flyer.text.sprite, frame);
    sprite_set_frame(gMenuState->flyer.panel.sprite, frame);
    fe_item_draw2(&gMenuState->flyer);
}

/* rosette: -1 for the trophy of the cup just flown */
s32 rosette_page_update(s32 nextState, s32 rosette)
{
    struct FeItem *item;
    struct FeButton *button;
    s32 done = 0;

    switch (gMenuState->step) {
    case 0: {
        s32 text, row;

        fe_open_page(10);
        gMenuState->rosetteShown = 0;
        row = gCharPaletteRows[gGameMode.chosenChars[gGameMode.myLinkId]] * 16;
        pal_bg_save(gMenuState->rosetteColours, row, 16);
        pal_bg_restore(gMenuState->rosetteColours, 0, 16);
        pal_bg_save(gMenuState->rosetteColours, row + 16, 16);
        pal_bg_restore(gMenuState->rosetteColours, 16, 16);
        menu_draw_title(0x71, 0, 0, 10);
        if (rosette == -1) {
            switch (gSaveData.gpClass) {
            case 0:
            case 1:
                trophy_store(gCupTrophies[gGameMode.cup][gGameMode.gpClass]);
                break;
            case 2:
                trophy_store(9);
                break;
            case 3:
                trophy_store(8);
                break;
            }
            switch (tt_class_index()) {
            default:
                gMenuState->rosette = -1;
                text = 0;
                break;
            case 0:
            case 1:
                gMenuState->rosette = gCupTrophies[gGameMode.cup][gGameMode.gpClass];
                if (tt_class_index() == 1)
                    text = gGruntyCupTitleTexts[gGameMode.cup];
                else
                    text = gBottlesCupTitleTexts[gGameMode.cup];
                break;
            case 2:
                gMenuState->rosette = 9;
                text = 0x2E;
                wipe_start_full(1, 1);
                break;
            case 3:
                gMenuState->rosette = 8;
                text = 0x2F;
                wipe_start_full(1, 1);
                break;
            }
            if (!unlock_flag_test(gMenuState->rosette + 0x84)) {
                gSaveData.noticeFlags |= 0x10;
                save_flag_set(gMenuState->rosette + 0x84);
            }
            item = &gMenuState->rosettePicture;
            if (sprite_gfx_is_compressed(gTrophyItems[gMenuState->rosette].sprite)
                && !sprite_gfx_is_loaded(gTrophyItems[gMenuState->rosette].sprite))
                sprite_gfx_load(gTrophyItems[gMenuState->rosette].sprite);
            item->sprite = sprite_create(gTrophyItems[gMenuState->rosette].sprite);
            sprite_set_layer(item->sprite, 30, 0);
            item->x = 120;
            item->y = 80;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            sprite_set_palette(item->sprite, gGameMode.trophy);
        } else {
            gMenuState->rosetteShown = 1;
            item = &gMenuState->rosettePicture;
            if (sprite_gfx_is_compressed(gRosetteItems[rosette].sprite) && !sprite_gfx_is_loaded(gRosetteItems[rosette].sprite))
                sprite_gfx_load(gRosetteItems[rosette].sprite);
            item->sprite = sprite_create(gRosetteItems[rosette].sprite);
            sprite_set_layer(item->sprite, 30, 0);
            item->x = 120;
            item->y = 80;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            if (!unlock_flag_test(rosette + 0x8E)) {
                gSaveData.noticeFlags |= 0x10;
                save_flag_set(rosette + 0x8E);
            }
            switch (rosette) {
            case 6:
                text = 0x27;
                break;
            case 7:
                text = 0x72;
                break;
            case 8:
                text = 0x73;
                break;
            case 4:
                text = 0x26;
                break;
            case 5:
                text = 0xFC;
                break;
            default:
                text = 0;
                break;
            }
        }
        button = &gMenuState->rosetteText;
        button->text.sprite = text_create_by_id(text, 0x1003);
        sprite_set_layer(button->text.sprite, 25, 1);
        button->text.x = 120 - (gTextWidth >> 1);
        button->text.y = 140;
        button->text.flags = 0;
        button->text.slideFrom = 0;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(title_panel_sprite_by_width(gTextWidth));
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 120;
        button->panel.y = 148;
        button->panel.flags = 0;
        button->panel.slideFrom = 0;
        button->panel.slideDelay = 0;

        button = &gMenuState->flyer;
        button->text.sprite = sprite_create(gCharRacerSprites[gGameMode.chosenChars[gGameMode.myLinkId]]);
        sprite_set_layer(button->text.sprite, 30, 1);
        sprite_set_anim(button->text.sprite, 8, 0x800);
        button->text.x = -20;
        button->text.y = 50;
        button->text.flags = 0;
        button->text.slideFrom = 0;
        button->text.slideDelay = 0;
        sprite_set_scale(gMenuState->flyer.text.sprite, 0x80, 0x80, 0);
        button->panel.sprite = sprite_create(0);
        sprite_set_layer(button->panel.sprite, 25, 1);
        sprite_set_anim(button->panel.sprite, 8, 0x800);
        button->panel.x = button->text.x;
        button->panel.y = button->text.y;
        button->panel.flags = 0;
        button->panel.slideFrom = 0;
        button->panel.slideDelay = 0;
        sprite_set_scale(gMenuState->flyer.panel.sprite, 0x80, 0x80, 0);
        gMenuState->flyerVolume = 1;
        gMenuState->flyerPitch = 0x14000;
        gMenuState->flyerSound = snd_play(13, gMenuState->flyerVolume, gMenuState->flyerPitch);
        gMenuState->flyerStep = 0;
        gMenuState->flyerRoll = 0;
        gMenuState->paletteWait = 0;
        gMenuState->step = 3;
        break;
    }
    case 3:
        switch (tt_class_index()) {
        case 0:
        case 1:
            if (fe_cube_wipe_uncover())
                gMenuState->step = 5;
            break;
        case 2:
        case 3:
            if (wipe_update())
                gMenuState->step = 5;
            break;
        }
        break;
    case 5:
        switch ((u32)gMenuState->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
        case 7: {
            s32 class, fresh;

            if (!gMenuState->rosetteShown) {
                if (gGameMode.gameType != 0) {
                    fresh = 0;
                } else {
                    class = tt_class_index();
                    fresh = !unlock_flag_test(gClassRosettes[class].flag);
                    gMenuState->rosette = gClassRosettes[class].rosette;
                    if (class >= 0) {
                        if (class <= 1 && gGameMode.cup != 3)
                            fresh = 0;
                    }
                }
            } else {
                fresh = 0;
            }
            if (fresh) {
                s32 res;

                item = &gMenuState->rosettePicture;
                sprite_destroy(item->sprite);
                res = gRosetteItems[gMenuState->rosette].sprite;
                if (sprite_gfx_is_compressed(res) && !sprite_gfx_is_loaded(res))
                    sprite_gfx_load(res);
                item->sprite = sprite_create(res);
                sprite_set_layer(item->sprite, 25, 0);
                if (!unlock_flag_test(gMenuState->rosette + 0x8E)) {
                    gSaveData.noticeFlags |= 0x10;
                    save_flag_set(gMenuState->rosette + 0x8E);
                }
                gMenuState->rosetteShown = 1;
            } else {
                gMenuState->step = STEP_LEAVE;
            }
            break;
        }
        }
        break;
    case STEP_LEAVE:
        done = fe_cube_wipe_cover();
        break;
    case STEP_BACK:
        done = fe_cube_wipe_cover();
        break;
    }
    if (done) {
        audio_halt_fx(gMenuState->flyerSound);
        fe_goto_state(nextState);
        return 1;
    }
    rosette_page_draw();
    return 0;
}

s32 state_47_timetrial_timesheet(void)
{
    s32 done = 0;
    s32 i, j;
    struct FeItem *item;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        menu_set_background(3, 0);
        menu_draw_title(gCupCourseTexts[gGameMode.cup][gGameMode.track], 2, 2, 10);
        gMenuState->windowFlags = 3;
        if (gMenuState->newRaceRecord) {
            for (j = 0; j < 3; j++)
                gSaveData.raceRecordNames[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass][j] = gSaveData.defaultName[j];
        }
        if (gMenuState->newLapRecord) {
            for (j = 0; j < 3; j++)
                gSaveData.lapRecordNames[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass][j] = gSaveData.defaultName[j];
        }
        if (gMenuState->pagesWon) {
            pages_award(gMenuState->pagesWon);
            gMenuState->pagesWon = 0;
        }
        for (i = 0; i < gGameMode.lapCount; i++) {
            item = &gMenuState->lapNames[i];
            item->sprite = text_create_by_id(gTimeSheetLapRows[i].text, 2);
            sprite_set_layer(item->sprite, 25, 0);
            item->x = 70 - (gTextWidth >> 1);
            item->y = gTimeSheetLapRows[i].y - 8;
            item->flags = 0;
            item->slideFrom = gTimeSheetLapRows[i].delay;
            item->slideDelay = 0;
            item = &gMenuState->lapTimes[i];
            fe_time_sprite(item, i + 3);
            sprite_set_layer(item->sprite, 25, 0);
            item->x = 160 - (gTextWidth >> 1);
            item->y = gTimeSheetLapRows[i].y - 8;
            item->flags = 0;
            item->slideFrom = gTimeSheetLapRows[i].delay;
            item->slideDelay = 0;
        }
        item = &gMenuState->totalName;
        item->sprite = text_create_by_id(0x6D, 2);
        sprite_set_layer(item->sprite, 25, 0);
        item->x = 70 - (gTextWidth >> 1);
        item->y = 87;
        item->flags = 0;
        item->slideFrom = 3;
        item->slideDelay = 0;
        item = &gMenuState->totalTime;
        fe_time_sprite(item, 2);
        sprite_set_layer(item->sprite, 25, 0);
        item->x = 160 - (gTextWidth >> 1);
        item->y = 87;
        item->flags = 0;
        item->slideFrom = 3;
        item->slideDelay = 0;
        course_records_create(1);
        sprite_gfx_load(0x8A);
        gMenuState->resultsPanel.sprite = sprite_create(0x8A);
        sprite_set_layer(gMenuState->resultsPanel.sprite, 40, 1);
        sprite_set_scale(gMenuState->resultsPanel.sprite, 0x180, 0x180, 0);
        gMenuState->resultsPanel.x = gResultsPanelPos.x;
        gMenuState->resultsPanel.y = gResultsPanelPos.y;
        gMenuState->resultsPanel.flags = 0x80;
        gMenuState->resultsPanel.slideFrom = 1;
        gMenuState->resultsPanel.slideDelay = 20;
        fe_slide_setup(40, 5, 4);
        gMenuState->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gMenuState->step = 5;
        break;
    case 5:
        switch ((u32)gMenuState->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
        case 7:
            gMenuState->step = STEP_LEAVE;
            break;
        }
        break;
    case STEP_LEAVE:
        if ((gMenuState->newRaceRecord || gMenuState->newLapRecord) && tt_all_times_beaten(gGameMode.timeTrialClass)) {
            if (gMenuState->bgFade == 8)
                gMenuState->bgFade = 9;
            if (fe_leave_wipe_update(2)) {
                fe_goto_state(0x30);
                return 1;
            }
            return 0;
        }
        if (gMenuState->autosaveStep) {
            done = 1;
        } else if (fe_leave_wipe_update(1)) {
            gMenuState->title.text.y = -40;
            gMenuState->title.panel.y = -40;
            fe_windows_close();
            done = 1;
        }
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        s32 stored;

        if (gMenuState->newRaceRecord || gMenuState->newLapRecord)
            stored = autosave_screen_update();
        else
            stored = 1;
        if (stored) {
            fe_goto_state(0x2B);
            return 1;
        }
    } else {
        timesheet_draw();
    }
    return 0;
}

void trophy_page_draw(void)
{
    s32 i, j;
    struct FeItem *item;

    for (i = 0; i < 9; i++) {
        if (gMenuState->rosetteOn[i]) {
            item = &gMenuState->rosettes[i];
            if (gRosetteItems[i].pingpong)
                sprite_anim_pingpong(item->sprite, gRosetteItems[i].speed);
            else
                sprite_step_anim(item->sprite, gRosetteItems[i].speed);
            fe_item_draw(item);
        }
    }
    for (i = 0; i < 10; i++) {
        if (gMenuState->trophyOn[i]) {
            item = &gMenuState->trophies[i];
            if (gTrophyItems[i].pingpong)
                sprite_anim_pingpong(item->sprite, gTrophyItems[i].speed);
            else
                sprite_step_anim(item->sprite, gTrophyItems[i].speed);
            for (j = 0; j < 2; j++) {
                struct FeItem *sparkle = &gMenuState->sparkles[i][j];

                if (!(sparkle->flags & 0x40)) {
                    if (gMenuState->sparkleBack[i][j]) {
                        if (sprite_anim_once(sparkle->sprite, -0x90)) {
                            trophy_sparkle_place(item, sparkle);
                            gMenuState->sparkleBack[i][j] = 0;
                        }
                    } else {
                        if (sprite_anim_once(sparkle->sprite, 0x90))
                            gMenuState->sparkleBack[i][j] = 1;
                    }
                    fe_item_draw(sparkle);
                }
            }
            fe_item_draw(item);
        }
    }
}

void trophy_page_sprite_patrol()
{
    s32 arrived;

    switch (gMenuState->walkerStep) {
    case 0:
        arrived = 0;
        sprite_anim_pingpong(gMenuState->walker.sprite, 0x60);
        if (gMenuState->walker.flags & 1) {
            gMenuState->walker.x -= 0x50;
            if (gMenuState->walker.x < gMenuState->walkerTarget) {
                gMenuState->walker.x = gMenuState->walkerTarget;
                arrived = 1;
            }
        } else {
            gMenuState->walker.x += 0x50;
            if (gMenuState->walker.x > gMenuState->walkerTarget) {
                gMenuState->walker.x = gMenuState->walkerTarget;
                arrived = 1;
            }
        }
        if (arrived) {
            if (gMenuState->walker.flags & 1)
                sprite_set_anim(gMenuState->walker.sprite, 1, 0);
            else
                sprite_set_anim(gMenuState->walker.sprite, 2, 0);
            gMenuState->walkerStep = 1;
        }
        break;
    case 1:
        if (gMenuState->walker.flags & 1)
            gMenuState->walker.x -= 0x20;
        else
            gMenuState->walker.x += 0x20;
        if (sprite_anim_once(gMenuState->walker.sprite, 0x18)) {
            gMenuState->walkerStep = 2;
            gMenuState->walker.flags ^= 1;
        }
        break;
    case 2:
        if (gMenuState->walker.flags & 1)
            gMenuState->walker.x -= 0x20;
        else
            gMenuState->walker.x += 0x20;
        if (sprite_anim_once(gMenuState->walker.sprite, -0x18)) {
            gMenuState->walkerStep = 0;
            sprite_set_anim(gMenuState->walker.sprite, 0, 0);
            if (gMenuState->walker.flags & 1)
                gMenuState->walkerTarget = rand_range(0x1300, 0x1500);
            else
                gMenuState->walkerTarget = rand_range(0x2500, 0x2700);
        }
        break;
    }
    sprite_draw_at(gMenuState->walker.sprite, gMenuState->walker.x >> 8, gMenuState->walker.y >> 8, gMenuState->walker.flags);
}

s32 state_52_trophy_page(void)
{
    s32 done = 0;
    s32 i, j;
    struct FeItem *item;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(9);
        win_open();
        sprite_free_compressed();
        for (i = 0; i < 9; i++) {
            if (gMenuState->rosetteOn[i]) {
                item = &gMenuState->rosettes[i];
                if (sprite_gfx_is_compressed(gRosetteItems[i].sprite) && !sprite_gfx_is_loaded(gRosetteItems[i].sprite))
                    sprite_gfx_load(gRosetteItems[i].sprite);
                item->sprite = sprite_create(gRosetteItems[i].sprite);
                sprite_set_layer(item->sprite, 25, 1);
                item->x = gRosetteItems[gSaveData.rosettePlaces[i]].x;
                item->y = gRosetteItems[gSaveData.rosettePlaces[i]].y;
                item->slideFrom = 0;
                item->slideDelay = 0;
                if (unlock_flag_test(i + 0x8E))
                    item->flags = 0;
                else
                    item->flags = 0x40;
            }
        }
        for (i = 0; i < 10; i++) {
            if (gMenuState->trophyOn[i]) {
                item = &gMenuState->trophies[i];
                if (sprite_gfx_is_compressed(gTrophyItems[i].sprite) && !sprite_gfx_is_loaded(gTrophyItems[i].sprite))
                    sprite_gfx_load(gTrophyItems[i].sprite);
                item->sprite = sprite_create(gTrophyItems[i].sprite);
                sprite_set_layer(item->sprite, 30, 1);
                item->x = gTrophyItems[gSaveData.trophyPlaces[i]].x;
                item->y = gTrophyItems[gSaveData.trophyPlaces[i]].y;
                item->slideFrom = 0;
                item->slideDelay = 0;
                if (unlock_flag_test(i + 0x84)) {
                    s32 metal;

                    item->flags = 0;
                    metal = gSaveData.trophies[i];
                    sprite_set_palette(item->sprite, metal);
                    for (j = 0; j < 2; j++) {
                        if (metal != 0x16)
                            gMenuState->sparkles[i][j].flags = 0x40;
                        else
                            gMenuState->sparkles[i][j].flags = 0;
                    }
                } else {
                    item->flags = 0x40;
                    for (j = 0; j < 2; j++)
                        gMenuState->sparkles[i][j].flags = 0x40;
                }
                if (sprite_gfx_is_compressed(0xDE) && !sprite_gfx_is_loaded(0xDE))
                    sprite_gfx_load(0xDE);
                for (j = 0; j < 2; j++) {
                    struct FeItem *sparkle = &gMenuState->sparkles[i][j];

                    sparkle->sprite = sprite_create(0xDE);
                    sprite_set_layer(sparkle->sprite, 25, 1);
                    trophy_sparkle_place(item, sparkle);
                    sprite_set_frame(sparkle->sprite, rand(0x600));
                    if (j & 1)
                        gMenuState->sparkleBack[i][j] = 1;
                    else
                        gMenuState->sparkleBack[i][j] = 0;
                    sparkle->slideFrom = 0;
                    sparkle->slideDelay = 0;
                }
            }
        }
        if (sprite_gfx_is_compressed(0xCA) && !sprite_gfx_is_loaded(0xCA))
            sprite_gfx_load(0xCA);
        gMenuState->walker.sprite = sprite_create(0xCA);
        sprite_set_layer(gMenuState->walker.sprite, 25, 1);
        sprite_set_anim(gMenuState->walker.sprite, 0, 0);
        gMenuState->walker.x = 0x1A00;
        gMenuState->walker.y = 0x5300;
        gMenuState->walkerStep = 1;
        gMenuState->step = 3;
        break;
    case 3:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 5;
        break;
    case 5:
        switch ((u32)gMenuState->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
        case 7:
            gMenuState->step = STEP_LEAVE;
            break;
        }
        break;
    case STEP_LEAVE:
    case STEP_BACK:
        done = fe_cube_wipe_cover();
        break;
    }
    if (done) {
        s32 i;

        for (i = 0; i < 9; i++) {
            if (sprite_gfx_is_compressed(gRosetteItems[i].sprite) && sprite_gfx_is_loaded(gRosetteItems[i].sprite))
                sprite_gfx_unload(gRosetteItems[i].sprite);
        }
        for (i = 0; i < 10; i++) {
            if (sprite_gfx_is_compressed(gTrophyItems[i].sprite) && sprite_gfx_is_loaded(gTrophyItems[i].sprite))
                sprite_gfx_unload(gTrophyItems[i].sprite);
        }
        fe_goto_state(1);
        return 1;
    }
    trophy_page_draw();
    trophy_page_sprite_patrol(gMenuState->walker);
    return 0;
}

#endif
