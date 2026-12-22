/* Front end: results of a race, name entry, starting a race */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

#define TROPHY_GOLD 0x16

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
extern void pal_obj_rotate(s32 bank, s32 first, s32 last);
extern const s16 gSinTable256[256];
extern const char *gNameLetters[39];
extern const char gStrUnderscore[];
extern const struct FePos gNameLetterPos[3];

/* The bonus for a gold trophy in every Bottles and Grunty cup */
void gp_trophy_unlock_check(void)
{
    s32 i;
    s32 gold = 1;

    for (i = 0; i < 4; i++) {
        if (gSaveData.trophies[gCupTrophies[i][0]] != TROPHY_GOLD || gSaveData.trophies[gCupTrophies[i][1]] != TROPHY_GOLD) {
            gold = 0;
            break;
        }
    }
    if (gold && !unlock_flag_test(0xA1)) {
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
static inline void pal_rot_if(s32 bank)
{
    if (bank != -1)
        pal_obj_rotate(bank, 2, 15);
}

void name_entry_letters_draw(void)
{
    s32 i, bank;
    const char *str;

    gMenuState->nameLetters[gMenuState->nameLetterPos] = gMenuState->nameWheelLetter;
    for (i = 0; i < 3; i++) {
        if (gMenuState->nameSprites[i].sprite != -1)
            sprite_destroy(gMenuState->nameSprites[i].sprite);
        if (gMenuState->nameLetters[i] == -1)
            str = gStrUnderscore;
        else
            str = gNameLetters[gMenuState->nameLetters[i]];
        gMenuState->nameSprites[i].sprite = text_create(str, 3);
        sprite_set_layer(gMenuState->nameSprites[i].sprite, 22, 1);
        if (i == gMenuState->nameLetterPos) {
            gMenuState->nameCursor.x = gNameLetterPos[i].x + 14;
            gMenuState->nameCursor.y = gNameLetterPos[i].y + 14;
            fe_item_draw(&gMenuState->nameCursor);
            sprite_set_scale(gMenuState->nameSprites[i].sprite, 0x200, 0x200, 0);
        } else {
            sprite_set_scale(gMenuState->nameSprites[i].sprite, 0x200, 0x200, 0);
        }
        fe_item_draw(gMenuState->nameSprites + i);
    }
    if (gMenuState->namePaletteWait == 0) {
        gMenuState->namePaletteWait = 2;
        bank = obj_palette_find_bank(0x26);
        if (bank != -1)
            pal_obj_rotate(bank, 2, 15);
    } else {
        gMenuState->namePaletteWait--;
    }
}
#endif
