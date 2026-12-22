/* The page on which the player chooses the 3 letters of his name */
#include "fe_big.h"

#ifdef VERSION_PROTO
#define LETTERS 39
#define LETTER_LAST 38
#define POS_LAST 2
#define CUE_DELETE 3
#define CUE_DONE 4
#define WIPE_SHAPE 1
#define SPRITE_CURSOR 0x2E
#else
#define LETTERS 41
#define LETTER_LAST 40
#define LETTER_SPACE 39
#define LETTER_END 40
#define POS_LAST 3              /* END */
#define CUE_DELETE 4
#define CUE_DONE 3
#define WIPE_SHAPE 0
#define SPRITE_CURSOR 0x2F
#endif
#define CUE_LETTER 2
#define CUE_TURN 1

extern struct CubeWipe *gCubeWipe;
extern const s16 gSinTable256[256];
extern const char *const gNameLetters[LETTERS];
extern const char gStrUnderscore[];
extern const struct FePos gNameEntryLetterPos[3];

extern s32 mod(s32 denom, s32 num);
extern s16 text_sprite_create_char(u8 c, u32 font, s32 big);
extern s32 pal_obj_find_arm(s32 id);
extern void pal_obj_rotate(s32 slot, s32 first, s32 last, s32 dir);
extern void wipe_start_full(s32 shape, s32 direction);
extern s32 counter_anim_update(void);
extern void name_entry_default(void);

/* The letters turn around (120, 180), those near the top are shown */
static inline void name_entry_wheel_draw(void)
{
    s32 speed, width, height, scale;
    s32 i, angle, x, y;
    s32 s;
    u16 size;
    u8 a;

    if (gFe->step == 5) {
        if (gFe->nameWheelTurn < -0x1800 || gFe->nameWheelTurn > 0x1800)
            speed = 0x300;
        else
            speed = 0x180;
        width = 120;
        height = 60;
        scale = 0x100;
    } else {
        speed = 0x280;
        width = 120 - (gFe->nameWheelTurn >> 8);
        height = 60 - (gFe->nameWheelTurn >> 8);
        if (width < 0)
            width = 0;
        if (height < 0)
            height = 0;
        scale = 0x100 - (gFe->nameWheelTurn >> 6);
        if (scale < 0)
            scale = 0;
    }
    if (gFe->step == STEP_LEAVE || gFe->step == STEP_BACK) {
        gFe->nameWheelTurn += speed;
    } else if (gFe->nameWheelTurn > 0) {
        if (gFe->nameWheelTurn < speed)
            gFe->nameWheelTurn = 0;
        else
            gFe->nameWheelTurn -= speed;
    } else if (gFe->nameWheelTurn < 0) {
        if (gFe->nameWheelTurn > -speed)
            gFe->nameWheelTurn = 0;
        else
            gFe->nameWheelTurn += speed;
    }
    for (i = 0; i < LETTERS; i++) {
        s32 letter = wrap_range(i, gFe->nameLetter - LETTERS / 2, gFe->nameLetter + LETTERS / 2 - 1 + mod(2, LETTERS));

        angle = gFe->nameWheelTurn + (letter - gFe->nameLetter) * 0xC00;
        if (angle > -0x3000 && angle < 0x3000) {
            if (gFe->nameWheel[i] == -1) {
                gFe->nameWheel[i] = text_sprite_create_char(gNameLetters[i][0], 2, 1);
                spr_set_layer(gFe->nameWheel[i], 20, 1);
            }
            a = angle >> 8;
            if (i == gFe->nameLetter) {
                gFe->pulse += 10;
                s = gSinTable256[gFe->pulse >> 1];
                size = s + 0x100;
                spr_set_scale(gFe->nameWheel[i], size, size, a);
            } else {
                spr_set_scale(gFe->nameWheel[i], scale, scale, a);
            }
            x = (width * gSinTable256[a] >> 8) + 120;
            y = 180 - (gSinTable256[(u8)(a + 0x40)] * height >> 8);
            spr_set_pos(gFe->nameWheel[i], x, y, 0);
        } else {
            gFe->nameWheel[i] = -1;
        }
    }
}

static inline void name_entry_letters_draw(void)
{
    s32 i;

    gFe->nameLetters[gFe->namePosition] = gFe->nameLetter;
    for (i = 0; i < 3; i++) {
        if (gFe->nameItems[i].sprite != -1)
            spr_free(gFe->nameItems[i].sprite);
#ifdef VERSION_PROTO
        if (gFe->nameLetters[i] == -1)
#else
        if (gFe->nameLetters[i] == -1 || gFe->nameLetters[i] == LETTER_SPACE)
#endif
            gFe->nameItems[i].sprite = text_sprite_create_str(gStrUnderscore, 2);
        else
            gFe->nameItems[i].sprite = text_sprite_create_str(gNameLetters[gFe->nameLetters[i]], 2);
        spr_set_layer(gFe->nameItems[i].sprite, 22, 1);
        if (gFe->namePosition == i) {
            gFe->nameCursor.x = gNameEntryLetterPos[i].x + 14;
            gFe->nameCursor.y = gNameEntryLetterPos[i].y + 22;
#ifndef VERSION_PROTO
            gFe->nameCursor.flags &= ~0x40;
#endif
            fe_item_draw(&gFe->nameCursor);
            spr_set_scale(gFe->nameItems[i].sprite, 0x200, 0x200, 0);
        } else {
            spr_set_scale(gFe->nameItems[i].sprite, 0x200, 0x200, 0);
        }
        fe_item_draw(&gFe->nameItems[i]);
    }
#ifndef VERSION_PROTO
    if (gFe->namePosition == POS_LAST) {
        gFe->nameCursor.flags |= 0x40;
        fe_item_draw(&gFe->nameCursor);
    }
#endif
    if (gFe->nameColourWait == 0) {
        s32 slot;

        gFe->nameColourWait = 2;
        slot = pal_obj_find_arm(0x25);
        if (slot != -1)
            pal_obj_rotate(slot, 2, 15, -1);
    } else {
        gFe->nameColourWait--;
    }
}

s32 name_entry_update(s32 nextState)
{
    s32 left, done;
    s32 i;

    done = 0;
    left = 0;

    switch (gFe->step) {
    case 0: {

        fe_open_page(3);
        fe_bg_request(3, 3);
        fe_title_bar_create(1, 3, 4, 0);
        for (i = 0; i < 3; i++)
            gFe->nameLetters[i] = gSave.defaultName[i];
        gFe->namePosition = 0;
        if (gFe->nameLetters[0] != -1)
            gFe->nameLetter = gFe->nameLetters[0];
        gFe->nameWheelTurn = 0x4000;
        for (i = 0; i < LETTERS; i++)
            gFe->nameWheel[i] = -1;
        for (i = 0; i < 3; i++) {
            gFe->nameItems[i].sprite = -1;
            gFe->nameItems[i].x = gNameEntryLetterPos[i].x;
            gFe->nameItems[i].y = gNameEntryLetterPos[i].y;
            gFe->nameItems[i].slideFrom = 3;
        }
        if (spr_res_is_compressed(SPRITE_CURSOR) && !spr_res_is_loaded(SPRITE_CURSOR))
            spr_res_load(SPRITE_CURSOR);
        gFe->nameCursor.sprite = spr_create(SPRITE_CURSOR);
        spr_set_layer(gFe->nameCursor.sprite, 20, 1);
        gFe->nameCursor.slideFrom = 4;
        if (gGameMode.gameType == GAME_TYPE_2) {
            wipe_start_full(WIPE_SHAPE, 1);
            gFe->step = 1;
        } else {
            gFe->step = 3;
        }
        break;
    }
    case 1:
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (gCubeWipe == 0) {
            if (gFe->nameWheelTurn == 0)
                gFe->step = 5;
        } else {
            if (counter_anim_update())
                gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 6:
            gFe->soundCue = CUE_DONE;
            name_entry_default();
            gFe->step = STEP_LEAVE;
            break;
        case 5:
            if (gFe->namePosition == POS_LAST) {
                gFe->soundCue = CUE_DONE;
                name_entry_default();
                gFe->step = STEP_LEAVE;
            } else {
                gFe->soundCue = CUE_LETTER;
#ifndef VERSION_PROTO
                if (gFe->nameLetter == LETTER_END) {
                    for (; gFe->namePosition < 3; gFe->namePosition++)
                        gFe->nameLetters[gFe->namePosition] = LETTER_SPACE;
                } else
#endif
                {
                    gFe->nameLetters[gFe->namePosition] = gFe->nameLetter;
                    gFe->namePosition++;
                    if (gFe->nameLetters[gFe->namePosition] != -1)
                        gFe->nameLetter = gFe->nameLetters[gFe->namePosition];
                }
#ifndef VERSION_PROTO
                if (gFe->namePosition == POS_LAST)
                    gFe->nameLetter = LETTER_END;
#endif
            }
            break;
        case 7:
#ifndef VERSION_PROTO
            if (gFe->nameLetter == LETTER_END) {
                gFe->nameLetter = LETTER_SPACE;
                gFe->nameLetters[gFe->namePosition] = LETTER_SPACE;
            }
#endif
            if (gFe->namePosition == 0) {
                if (gGameMode.state != gFeStates[gGameMode.state].backState) {
                    gFe->soundCue = CUE_BACK;
                    gFe->step = STEP_BACK;
                }
            } else {
                gFe->soundCue = CUE_DELETE;
                gFe->namePosition--;
                gFe->nameLetter = gFe->nameLetters[gFe->namePosition];
            }
            break;
        default:
#ifndef VERSION_PROTO
            if (gFe->namePosition < POS_LAST)
#endif
            {
                if (gFe->action[gGameMode.myLinkId] == 3) {
                    gFe->soundCue = CUE_TURN;
                    gFe->nameLetter = wrap_range(gFe->nameLetter - 1, 0, LETTER_LAST);
                    gFe->nameWheelTurn -= 0xC00;
                    if (gFe->actionRepeat > 5)
                        gFe->actionRepeat--;
                } else if (gFe->action[gGameMode.myLinkId] == 4) {
                    gFe->soundCue = CUE_TURN;
                    gFe->nameLetter = wrap_range(gFe->nameLetter + 1, 0, LETTER_LAST);
                    gFe->nameWheelTurn += 0xC00;
                    if (gFe->actionRepeat > 5)
                        gFe->actionRepeat--;
                }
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
            gSave.defaultName[i] = gFe->nameLetters[i];
        fe_goto_state(nextState);
        left = 1;
    }
    return left;
}
