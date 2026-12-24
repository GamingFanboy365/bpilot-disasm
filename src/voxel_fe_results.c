/* Front end: results of a race, name entry, starting a race */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

#define TROPHY_PLATINUM 0x16

extern u8 gPlayerCharacter[];
extern s16 gSelectedLevel;
extern s32 gNextMainMode;
extern const s32 gCupTrophies[4][2];
extern const s32 gFullCupPoints[4];
extern const s32 gDuelReachedFlags[4][2];
extern const s32 gDuelLevels[4][2];
extern s32 counter_obj_create(s32 sprite, s32 value, s32 a2);
extern void save_flag_set(s32 flag);
extern void fe_windows_close(void);
extern s16 text_create_char(s32 c, s32 font, s32 flags);
extern s32 mod(s32 denom, s32 num);
extern s32 obj_palette_find_bank(s32 id);
extern void pal_obj_rotate(s32 bank, s32 first, s32 last, s32 dir);
extern const s16 gSinTable256[256];
extern const char *gNameLetters[39];
extern const char gStrUnderscore[];
extern const struct FePos gNameLetterPos[3];
extern const s32 gDefaultName[3];
extern struct CubeWipe *gCubeWipe;
extern const s32 gCharNameTexts[9];
extern const s32 gRacePointsShown[8];
extern const s32 gRacePages[8][4];
extern const s32 gResultsRowY[8];
extern const struct FePos gResultsPanelPos;
extern const char gFmtShopPrice[];      /* "%d" */
extern const char gFmtTimeBehind[];
extern void music_play(s32 track);
extern s32 music_volume_calc(void);
extern void music_set_volume(s32 volume);
extern s32 char_icon_sprite_get(s32 character);
extern void sprite_gfx_unload(s32 resource);
extern s32 div(s32 denom, s32 num);
extern void fe_slide_setup(s32 time, s32 x, s32 y);
extern void local_place_calc(void);

/* The bonus for a platinum trophy in every Bottles and Grunty cup */
void gp_trophy_unlock_check(void)
{
    s32 i;
    s32 platinum = 1;

    for (i = 0; i < 4; i++) {
        if (gSaveData.trophies[gCupTrophies[i][0]] != TROPHY_PLATINUM || gSaveData.trophies[gCupTrophies[i][1]] != TROPHY_PLATINUM) {
            platinum = 0;
            break;
        }
    }
    if (platinum && !unlock_flag_test(0xA1)) {
        gSaveData.noticeFlags |= 8;
        save_flag_set(0xA1);
    }
}

/* next: state after the race, which tells the kind of race too */
s32 race_start(s32 next)
{
    fe_windows_close();
    gNextMainMode = 1;
    gMenuState->brightness = 0;
    gGameMode.state = next;
    switch (next) {
    case 10:
        gGameMode.mode = 0x40;
        gGameMode.gameType = 0;
        gSelectedLevel = gGameMode.cup * 4 + gGameMode.track + 14;
        break;
    case 22:
        gGameMode.mode = 0x40;
        gGameMode.gameType = 0;
        gSelectedLevel = gSaveData.courseOrder[gGameMode.track] + 14;
        break;
    case 27:
        gGameMode.mode = 0x40;
        gGameMode.gameType = 0;
        gSelectedLevel = gSaveData.courseOrder[gGameMode.track] + 14;
        break;
    case 15:
        gGameMode.mode = 2;
        gGameMode.gameType = 0;
        save_flag_set(gDuelReachedFlags[gGameMode.cup][tt_class_index()]);
        gSelectedLevel = gDuelLevels[gGameMode.cup][tt_class_index()];
        break;
    case 35:
        gGameMode.mode = 8;
        gGameMode.gameType = 2;
        gSelectedLevel = gGameMode.cup * 4 + gGameMode.track + 14;
        break;
    case 45:
    case 50:
        gGameMode.mode = 4;
        gGameMode.gameType = 1;
        gSelectedLevel = gGameMode.cup * 4 + gGameMode.track + 14;
        break;
    }
    if (tt_class_index() == 1 && gGameMode.mode != 2)
        gSelectedLevel += 16;
    return 0;
}

void results_draw(void)
{
    s32 i;

    if (gMenuState->step == 0)
        return;
    if (gMenuState->resultsWindow) {
        sprite_step_anim(gMenuState->resultsPanel.sprite, 0x40);
        fe_item_draw(&gMenuState->resultsPanel);
    }
    for (i = 0; i < 8; i++) {
        struct FeResultRow *row = &gMenuState->resultRows[i];
        s32 own;

        own = 0;
        if (gGameMode.racers[i].character == gGameMode.chosenChars[gGameMode.myLinkId])
            own = 1;
        if (own)
            text_sprite_wave_on(row->name.sprite);
        fe_item_draw3(row);
        if (gMenuState->step >= 4 && gMenuState->step <= 10) {
            struct FeButton *points = &gMenuState->resultPoints[i];

            if (own)
                text_sprite_wave_on(points->text.sprite);
            fe_item_draw2(points);
        }
    }
}

void results_rows_swap(s32 a, s32 b)
{
    struct FeResultRow *row1 = &gMenuState->resultRows[a];
    struct FeResultRow *row2 = &gMenuState->resultRows[b];
    struct FeButton *points1, *points2;
    s32 y;

    y = row1->name.y;
    row1->name.y = row2->name.y;
    row2->name.y = y;
    row1->icon.y = row1->panel.y = row1->name.y + 8;
    row2->icon.y = row2->panel.y = row2->name.y + 8;
    points1 = &gMenuState->resultPoints[a];
    points2 = &gMenuState->resultPoints[b];
    y = points1->panel.y;
    points1->panel.y = points2->panel.y;
    points2->panel.y = y;
    y = points1->panel.slideDelay;
    points1->panel.slideDelay = points2->panel.slideDelay;
    points2->panel.slideDelay = y;
    points1->text.y = points1->panel.y - 8;
    points1->text.slideDelay = points1->panel.slideDelay;
    points2->text.slideDelay = points2->panel.slideDelay;
    points2->text.y = points2->panel.y - 8;
}

void pages_award(s32 pages)
{
    gMenuState->counter = counter_obj_create(0x37, gSaveData.cheatoPages + pages, 0);
    gSaveData.cheatoPages += pages;
}

/* What Bottles says about the finished cup */

s32 gp_result_speech_id(void)
{
    s32 points = gGameMode.points[gGameMode.myLinkId];

    switch (gGameMode.gpClass) {
    case 0:
        if (points == gFullCupPoints[gGameMode.gpClass])
            return 6;
        return gGameMode.localPlace + 7;
    case 1:
        if (points == gFullCupPoints[1])
            return 0x1C;
        return gGameMode.localPlace + 0x1D;
    case 2:
        if (points == gFullCupPoints[2])
            return 0x2E;
        return gGameMode.localPlace + 0x2F;
    case 3:
        if (points == gFullCupPoints[3])
            return 0x35;
        return gGameMode.localPlace + 0x36;
    }
    return -1;
}

/* No name yet: B, A, N. (The second test was probably meant for three times -1) */
void name_entry_default(void)
{
    if ((gMenuState->nameLetters[0] == 0 && gMenuState->nameLetters[1] == 0 && gMenuState->nameLetters[2] == 0)
        || (gMenuState->nameLetters[0] == 0 && gMenuState->nameLetters[1] == -1 && gMenuState->nameLetters[2] == -1)) {
        gMenuState->nameLetters[0] = 1;
        gMenuState->nameLetters[1] = 0;
        gMenuState->nameLetters[2] = 13;
        gMenuState->nameLetterPos = 2;
        gMenuState->nameWheelLetter = gMenuState->nameLetters[2];
    }
}

/* The letters turn around (120, 180), those near the top are shown */
void name_entry_wheel_draw(void)
{
    s32 speed, width, height, scale;
    s32 i, first, last, angle, x, y;
    s32 s;
    u16 size;
    u8 a;

    if (gMenuState->step == 5) {
        if (gMenuState->nameWheelTurn < -0x1800 || gMenuState->nameWheelTurn > 0x1800)
            speed = 0x300;
        else
            speed = 0x180;
        width = 120;
        height = 60;
        scale = 0x100;
    } else {
        speed = 0x280;
        width = 120 - (gMenuState->nameWheelTurn >> 8);
        height = 60 - (gMenuState->nameWheelTurn >> 8);
        if (width < 0)
            width = 0;
        if (height < 0)
            height = 0;
        scale = 0x100 - (gMenuState->nameWheelTurn >> 6);
        if (scale < 0)
            scale = 0;
    }
    if (gMenuState->step == STEP_LEAVE || gMenuState->step == STEP_BACK) {
        gMenuState->nameWheelTurn += speed;
    } else if (gMenuState->nameWheelTurn > 0) {
        if (gMenuState->nameWheelTurn < speed)
            gMenuState->nameWheelTurn = 0;
        else
            gMenuState->nameWheelTurn -= speed;
    } else if (gMenuState->nameWheelTurn < 0) {
        if (gMenuState->nameWheelTurn > -speed)
            gMenuState->nameWheelTurn = 0;
        else
            gMenuState->nameWheelTurn += speed;
    }
    for (i = 0; i < 39; i++) {
        first = gMenuState->nameWheelLetter - 19;
        last = gMenuState->nameWheelLetter + 18 + mod(2, 39);
        angle = gMenuState->nameWheelTurn + (wrap_range(i, first, last) - gMenuState->nameWheelLetter) * 0xC00;
        if (angle > -0x3000 && angle < 0x3000) {
            if (gMenuState->nameWheel[i] == -1) {
                gMenuState->nameWheel[i] = text_create_char(gNameLetters[i][0], 3, 1);
                sprite_set_layer(gMenuState->nameWheel[i], 20, 1);
            }
            a = angle >> 8;
            if (i == gMenuState->nameWheelLetter) {
                gMenuState->pulse += 10;
                s = gSinTable256[gMenuState->pulse >> 1];
                size = s + 0x100;
                sprite_set_scale(gMenuState->nameWheel[i], size, size, a);
            } else {
                sprite_set_scale(gMenuState->nameWheel[i], scale, scale, a);
            }
            x = (width * gSinTable256[a] >> 8) + 120;
            y = 180 - (gSinTable256[(u8)(a + 0x40)] * height >> 8);
            sprite_draw_at(gMenuState->nameWheel[i], x, y, 0);
        } else {
            gMenuState->nameWheel[i] = -1;
        }
    }
}

/* The three letters of the name with the cursor */
void name_entry_letters_draw(void)
{
    s32 i, bank;

    gMenuState->nameLetters[gMenuState->nameLetterPos] = gMenuState->nameWheelLetter;
    for (i = 0; i < 3; i++) {
        if (gMenuState->nameSprites[i].sprite != -1)
            sprite_destroy(gMenuState->nameSprites[i].sprite);
        if (gMenuState->nameLetters[i] == -1)
            gMenuState->nameSprites[i].sprite = text_create(gStrUnderscore, 3);
        else
            gMenuState->nameSprites[i].sprite = text_create(gNameLetters[gMenuState->nameLetters[i]], 3);
        sprite_set_layer(gMenuState->nameSprites[i].sprite, 22, 1);
        if (i == gMenuState->nameLetterPos) {
            gMenuState->nameCursor.x = gNameLetterPos[i].x + 14;
            gMenuState->nameCursor.y = gNameLetterPos[i].y + 14;
            fe_item_draw(&gMenuState->nameCursor);
            sprite_set_scale(gMenuState->nameSprites[i].sprite, 0x200, 0x200, 0);
        } else {
            sprite_set_scale(gMenuState->nameSprites[i].sprite, 0x200, 0x200, 0);
        }
        fe_item_draw(&gMenuState->nameSprites[i]);
    }
    if (gMenuState->namePaletteWait == 0) {
        gMenuState->namePaletteWait = 2;
        bank = obj_palette_find_bank(0x26);
        if (bank != -1)
            pal_obj_rotate(bank, 2, 15, -1);
    } else {
        gMenuState->namePaletteWait--;
    }
}

s32 name_entry_update(s32 nextState)
{
    s32 done, ret;
    s32 i;

    done = 0;
    ret = 0;
    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        menu_set_background(3, 3);
        gMenuState->step = 3;
        menu_draw_title(1, 3, 4, 0);
        for (i = 0; i < 3; i++)
            gMenuState->nameLetters[i] = gSaveData.defaultName[i];
        gMenuState->nameLetterPos = 0;
        if (gMenuState->nameLetters[0] != -1)
            gMenuState->nameWheelLetter = gMenuState->nameLetters[0];
        gMenuState->nameWheelTurn = 0x4000;
        for (i = 0; i < 39; i++)
            gMenuState->nameWheel[i] = -1;
        for (i = 0; i < 3; i++) {
            gMenuState->nameSprites[i].sprite = -1;
            gMenuState->nameSprites[i].x = gNameLetterPos[i].x;
            gMenuState->nameSprites[i].y = gNameLetterPos[i].y;
            gMenuState->nameSprites[i].slideFrom = 3;
        }
        if (sprite_gfx_is_compressed(0x62) && !sprite_gfx_is_loaded(0x62))
            sprite_gfx_load(0x62);
        gMenuState->nameCursor.sprite = sprite_create(0x62);
        sprite_set_layer(gMenuState->nameCursor.sprite, 20, 1);
        gMenuState->nameCursor.slideFrom = 4;
        break;
    case 3:
        if (gCubeWipe) {
            if (fe_cube_wipe_uncover())
                gMenuState->step = 5;
        } else {
            if (gMenuState->nameWheelTurn == 0)
                gMenuState->step = 5;
        }
        break;
    case 5:
        switch (gMenuState->action[gGameMode.myLinkId]) {
        case 6:
            gMenuState->soundCue = 4;
            name_entry_default();
            gMenuState->step = STEP_LEAVE;
            break;
        case 5: {
            s32 pos = gMenuState->nameLetterPos;

            if (pos == 2) {
                gMenuState->soundCue = 4;
                name_entry_default();
                gMenuState->step = STEP_LEAVE;
            } else {
                gMenuState->soundCue = 2;
                gMenuState->nameLetters[pos] = gMenuState->nameWheelLetter;
                gMenuState->nameLetterPos++;
                if (gMenuState->nameLetters[gMenuState->nameLetterPos] != -1)
                    gMenuState->nameWheelLetter = gMenuState->nameLetters[gMenuState->nameLetterPos];
            }
            break;
        }
        case 7: {
            s32 pos = gMenuState->nameLetterPos;

            if (pos == 0) {
                if (gGameMode.state != gMenuStates[gGameMode.state].backState) {
                    gMenuState->soundCue = 5;
                    gMenuState->step = STEP_BACK;
                }
            } else {
                gMenuState->soundCue = 3;
                gMenuState->nameLetters[pos] = gDefaultName[pos];
                gMenuState->nameLetterPos--;
                gMenuState->nameWheelLetter = gMenuState->nameLetters[gMenuState->nameLetterPos];
            }
            break;
        }
        default:
            if (gMenuState->action[gGameMode.myLinkId] == 3) {
                gMenuState->soundCue = 1;
                gMenuState->nameWheelLetter = wrap_range(gMenuState->nameWheelLetter - 1, 0, 38);
                gMenuState->nameWheelTurn -= 0xC00;
                if (gMenuState->repeat > 5)
                    gMenuState->repeat--;
            } else if (gMenuState->action[gGameMode.myLinkId] == 4) {
                gMenuState->soundCue = 1;
                gMenuState->nameWheelLetter = wrap_range(gMenuState->nameWheelLetter + 1, 0, 38);
                gMenuState->nameWheelTurn += 0xC00;
                if (gMenuState->repeat > 5)
                    gMenuState->repeat--;
            }
            break;
        }
        break;
    case STEP_LEAVE:
    case STEP_BACK:
        done = fe_slide_out(30, 2);
        break;
    }
    fe_bg_scroll_update();
    name_entry_wheel_draw();
    name_entry_letters_draw();
    if (done) {
        for (i = 0; i < 3; i++)
            gSaveData.defaultName[i] = gMenuState->nameLetters[i];
        fe_goto_state(nextState);
        ret = 1;
    }
    return ret;
}

s32 results_update(void)
{
    s32 ret, done;
    s8 i, j;
    s32 place, wave;
    struct FeResultRow *row;
    struct FeButton *points;

    done = 0;
    ret = 0;
    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        music_play(6);
        music_set_volume(music_volume_calc());
        menu_draw_title(5, 2, 2, 10);
        if (gGameMode.feReturn == 1) {
            s32 own = gGameMode.racers[gGameMode.myLinkId].rank;
            s32 k;

            for (k = 0; k < 8; k++) {
                if (gGameMode.racers[k].rank == 0)
                    gGameMode.racers[k].rank = own;
                else if (gGameMode.racers[k].rank == own)
                    gGameMode.racers[k].rank = 0;
            }
        }
        pages_award(gRacePages[gGameMode.racers[gGameMode.myLinkId].rank][tt_class_index()]);
        wipe_start_full(1, 1);
        for (i = 0; i < 8; i++) {
            s8 character;

            place = gGameMode.racers[i].rank;
            row = &gMenuState->resultRows[i];
            character = gGameMode.racers[i].character;
            if (character == gGameMode.chosenChars[gGameMode.myLinkId])
                wave = 0x1000;
            else
                wave = 0;
            row->name.sprite = text_create_by_id(gCharNameTexts[character], wave |= 2);
            sprite_set_layer(row->name.sprite, 22, 1);
            row->name.x = 48;
            row->name.y = gResultsRowY[place] - 8;
            row->name.flags = 0;
            row->name.slideFrom = 4;
            row->name.slideDelay = place;
            row->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
            sprite_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = (gTextWidth >> 1) + 48;
            row->panel.y = row->name.y + 8;
            row->panel.flags = 0;
            row->panel.slideFrom = row->name.slideFrom;
            row->panel.slideDelay = row->name.slideDelay;
            if (sprite_gfx_is_compressed(char_icon_sprite_get(character)) && !sprite_gfx_is_loaded(char_icon_sprite_get(character)))
                sprite_gfx_load(char_icon_sprite_get(character));
            row->icon.sprite = sprite_create(char_icon_sprite_get(character));
            sprite_set_layer(row->icon.sprite, 25, 1);
            row->icon.x = 20;
            row->icon.y = row->panel.y;
            row->icon.flags = 0;
            row->icon.slideFrom = row->name.slideFrom;
            row->icon.slideDelay = row->name.slideDelay;
        }
        sprite_gfx_load(0x8A);
        gMenuState->resultsPanel.sprite = sprite_create(0x8A);
        sprite_set_layer(gMenuState->resultsPanel.sprite, 40, 1);
        sprite_set_scale(gMenuState->resultsPanel.sprite, 0x180, 0x180, 0);
        gMenuState->resultsPanel.x = gResultsPanelPos.x;
        gMenuState->resultsPanel.y = gResultsPanelPos.y;
        gMenuState->resultsPanel.flags = 0x80;
        gMenuState->resultsPanel.slideFrom = 1;
        gMenuState->resultsPanel.slideDelay = 0;
        gMenuState->resultsWindow = 1;
        gMenuState->resultPart = 0;
        fe_slide_setup(20, 6, 4);
        gMenuState->step = 1;
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gMenuState->step = 3;
        break;
    case 3:
        if (fe_slide_in()) {
            gMenuState->title.text.slideFrom = 0;
            gMenuState->title.panel.slideFrom = 0;
            gMenuState->resultsPanel.slideFrom = 0;
            for (i = 0; i < 8; i++) {
                place = gGameMode.racers[i].rank;
                row = &gMenuState->resultRows[i];
                row->icon.slideFrom = 0;
                row->name.slideFrom = 0;
                row->panel.slideFrom = 0;
                points = &gMenuState->resultPoints[i];
                if (sprite_gfx_is_compressed(0x54) && !sprite_gfx_is_loaded(0x54))
                    sprite_gfx_load(0x54);
                sprite_res_set_shared(0x54);
                points->panel.sprite = sprite_create(0x54);
                sprite_set_layer(points->panel.sprite, 30, 1);
                points->panel.x = 190;
                points->panel.y = gResultsRowY[place];
                points->panel.flags = 0;
                points->panel.slideFrom = 3;
                points->panel.slideDelay = place;
                if (gGameMode.racers[i].character == gGameMode.chosenChars[gGameMode.myLinkId])
                    wave = 0x1000;
                else
                    wave = 0;
                if (place == 0) {
                    points->text.sprite = text_create_line(0x62, 0, wave |= 2);
                } else {
                    switch ((u32)gGameMode.racers[i].lapsBehind) {
                    case 1: {
                        char *text = heap_alloc(0x100, 8);
                        s32 minutes = div(60, gGameMode.racers[i].timeBehind >> 8);
                        s32 seconds = div(60, gGameMode.racers[i].timeBehind & 15);

                        str_format(text, gFmtTimeBehind, minutes, seconds);
                        points->text.sprite = text_create(text, wave |= 2);
                        heap_free(text);
                        break;
                    }
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                        points->text.sprite = text_create_line(0x63, gGameMode.racers[i].lapsBehind - 2, wave |= 2);
                        break;
                    }
                }
                sprite_set_layer(points->text.sprite, 22, 1);
                points->text.x = 190 - (gTextWidth >> 1);
                points->text.y = points->panel.y - 8;
                points->text.flags = 0;
                points->text.slideFrom = points->panel.slideFrom;
                points->text.slideDelay = points->panel.slideDelay;
            }
            fe_slide_setup(46, 3, 2);
            gMenuState->step = 4;
            gMenuState->ready = 0;
        }
        break;
    case 4:
        if (fe_slide_in()) {
            gMenuState->step = 5;
            fe_slide_setup(0, 6, 4);
        }
        break;
    case 5:
        switch (gMenuState->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
            gMenuState->soundCue = 4;
            switch (gMenuState->resultPart) {
            case 0:
                gMenuState->title.text.slideFrom = 2;
                gMenuState->title.panel.slideFrom = 2;
                for (i = 0; i < 8; i++) {
                    row = &gMenuState->resultRows[i];
                    row->icon.slideFrom = 0;
                    row->name.slideFrom = 0;
                    row->panel.slideFrom = 0;
                }
                gMenuState->resultPart++;
                gMenuState->step = 6;
                break;
            case 1:
                for (i = 0; i < 8; i++) {
                    row = &gMenuState->resultRows[i];
                    row->icon.slideFrom = 4;
                    row->name.slideFrom = 4;
                    row->panel.slideFrom = 4;
                }
                gMenuState->resultPart++;
                gMenuState->step = 6;
                break;
            case 2:
                for (i = 0; i < 8; i++) {
                    row = &gMenuState->resultRows[i];
                    row->icon.slideFrom = 4;
                    row->name.slideFrom = 4;
                    row->panel.slideFrom = 4;
                    points = &gMenuState->resultPoints[i];
                    points->text.slideFrom = 3;
                    points->panel.slideFrom = 3;
                }
                switch (gGameMode.gpClass) {
                case 0:
                case 1:
                    gMenuState->cupFinished = gGameMode.track == 3;
                    break;
                case 2:
                    gMenuState->cupFinished = gGameMode.track == 15;
                    break;
                case 3:
                    gMenuState->cupFinished = gGameMode.track == 5;
                    break;
                }
                local_place_calc();
                if (!gMenuState->cupFinished || gGameMode.localPlace <= 2) {
                    gGameMode.track++;
                    gSaveData.cheatoVisit = 1;
                    gSaveData.cup = gGameMode.cup;
                    gSaveData.track = gGameMode.track;
                    gSaveData.character = gGameMode.chosenChars[gGameMode.myLinkId];
                    gSaveData.plane = gGameMode.plane;
                    gSaveData.gpClass = gGameMode.gpClass;
                    for (i = 0; i < 8; i++) {
                        gSaveData.racers[i].character = gGameMode.racers[i].character;
                        gSaveData.racers[i].plane = gGameMode.racers[i].plane;
                        gSaveData.racers[i].slot = gGameMode.racers[i].slot;
                        gSaveData.racers[i].input = gGameMode.racers[i].input;
                        gSaveData.racers[i].rank = gGameMode.racers[i].rank;
                        gSaveData.points[i] = gGameMode.points[i];
                    }
                }
                gMenuState->resultPart = 3;
                gMenuState->step = 6;
                break;
            }
            break;
        }
        break;
    case 6:
        if (fe_slide_out(30, 1))
            gMenuState->step = 7;
        break;
    case 7:
        for (i = 0; i < 8; i++) {
            place = gGameMode.racers[i].rank;
            if (gGameMode.racers[i].character == gGameMode.chosenChars[gGameMode.myLinkId])
                wave = 0x1000;
            else
                wave = 0;
            switch (gMenuState->resultPart) {
            case 1: {
                char *text;
                s32 won;

                sprite_destroy(gMenuState->title.text.sprite);
                sprite_destroy(gMenuState->title.panel.sprite);
                menu_draw_title(6, 2, 2, 10);
                points = &gMenuState->resultPoints[i];
                sprite_destroy(points->text.sprite);
                text = heap_alloc(0x100, 8);
                won = gRacePointsShown[place];
                str_format(text, gFmtShopPrice, won);
                points->text.sprite = text_create(text, wave |= 2);
                heap_free(text);
                points->text.x = 190 - (gTextWidth >> 1);
                sprite_destroy(points->panel.sprite);
                points->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
                sprite_set_layer(points->panel.sprite, 30, 1);
                gGameMode.points[i] += won;
                break;
            }
            case 2: {
                char *text;

                sprite_destroy(gMenuState->title.text.sprite);
                sprite_destroy(gMenuState->title.panel.sprite);
                menu_draw_title(7, 2, 2, 10);
                points = &gMenuState->resultPoints[i];
                sprite_destroy(points->text.sprite);
                text = heap_alloc(0x100, 8);
                str_format(text, gFmtShopPrice, gGameMode.points[i]);
                points->text.sprite = text_create(text, wave |= 2);
                heap_free(text);
                points->text.x = 190 - (gTextWidth >> 1);
                sprite_destroy(points->panel.sprite);
                points->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
                sprite_set_layer(points->panel.sprite, 30, 1);
                break;
            }
            case 3:
                break;
            }
        }
        if (gMenuState->resultPart == 2) {
            for (i = 0; i < 8; i++) {
                for (j = 0; j < 8; j++) {
                    if (gMenuState->resultRows[j].name.y > gMenuState->resultRows[i].name.y
                        && gGameMode.points[j] > gGameMode.points[i])
                        results_rows_swap(i, j);
                }
            }
        }
        if (gMenuState->resultPart == 3) {
            switch (tt_class_index()) {
            case 0:
            case 1:
                if (gMenuState->cupFinished && gGameMode.localPlace > 2) {
                    wipe_start_full(1, 0);
                    gMenuState->step = STEP_LEAVE;
                } else {
                    gMenuState->step = 9;
                }
                break;
            case 2:
            case 3:
                if (gMenuState->cupFinished) {
                    wipe_start_full(1, 0);
                    gMenuState->step = STEP_LEAVE;
                } else {
                    gMenuState->step = 9;
                }
                break;
            }
        } else {
            fe_slide_setup(46, 3, 2);
            gMenuState->step = 4;
        }
        break;
    case 9:
        if (autosave_screen_update()) {
            wipe_start_full(1, 0);
            gMenuState->step = STEP_LEAVE;
        }
        break;
    case STEP_LEAVE:
        if (wipe_update()) {
            done = 1;
            sprite_destroy(gMenuState->resultsPanel.sprite);
            sprite_gfx_unload(0x8A);
            gMenuState->resultsWindow = 0;
        }
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gMenuState->cupFinished) {
            switch (gGameMode.gpClass) {
            case 0:
            case 1:
                if (gLinkActive)
                    fe_goto_state(50);
                else
                    fe_goto_state(11);
                break;
            case 2:
                fe_goto_state(15);
                break;
            case 3:
                fe_goto_state(15);
                break;
            }
        } else {
            switch (gGameMode.gpClass) {
            case 0:
            case 1:
                fe_goto_state(9);
                break;
            case 2:
                fe_goto_state(26);
                break;
            case 3:
                fe_goto_state(21);
                break;
            }
        }
        ret = 1;
    } else {
        results_draw();
    }
    return ret;
}

#endif
