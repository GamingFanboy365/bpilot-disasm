/* The character select page */
#include "gba.h"
#include "fe_big.h"

extern const s8 gCharSelectNeighbours[9][4];    /* left, right, up, down */
extern const s32 gCharSelectStats[9][3];
extern const s32 gCharSelectStatRowY[3];
extern const s32 gCharSelectSlides[9][2];
extern const s32 gCharSelectNamePos[2];
extern const struct FePos gCharSelectPositions[9];
extern const s32 gCharPadFrames[9];
extern const s32 gCharSelectChosenAnims[9];
extern const s32 gCharSelectIdleAnims[9];
extern const struct FePos gCharSelectLayers[9];
extern const s32 gCharSelectSprites[9];

extern s32 counter_anim_update(void);
extern s32 charsel_char_allowed(s32 character, s32 player);
extern void charsel_name_update(s32 replace);
extern void charsel_cursors_place(void);
extern void spr_set_frame(s32 sprite, s32 frame);
extern s32 spr_anim_once(s32 sprite, s32 speed);
extern void spr_anim_loop(s32 sprite, s32 speed);
extern void spr_res_free(s32 resource);
extern void heap_check(void);

#ifdef VERSION_EUR
extern s8 gLanguage;
#endif

#ifdef VERSION_PROTO
#define CUE_PICK 1
#define CUE_CHOOSE 8
#define CUE_TAKE_BACK 9
#else
#define CUE_PICK 19
#define CUE_CHOOSE 7
#define CUE_TAKE_BACK 8
#endif

#define CHAR_FLAG(character) ((character) + 100)

#define LOAD_SPRITE(res) \
    if (spr_res_is_compressed(res) && !spr_res_is_loaded(res)) \
        spr_res_load(res)

#define FREE_SPRITE(res) \
    if (spr_res_is_compressed(res) && spr_res_is_loaded(res)) \
        spr_res_free(res)

s32 charsel_update(s32 nextState, s32 leaveKind)
{
    s32 left, done;

    done = 0;
    left = 0;
    switch (gFe->step) {
    case 0: {
        struct FeButton *button;
        struct FeItem *item;
        s32 i, player, row, icon;
#ifdef VERSION_EUR
        s32 sprite;
#endif

        fe_open_page(3);
        switch ((u32)gGameMode.state) {
#ifndef VERSION_PROTO
        case 3:
        case 9:
        case 68:
            fe_bg_request(3, 3);
            break;
#endif
        case 37:
            fe_bg_request(0, 1);
            break;
        case 46:
#ifdef VERSION_PROTO
        case 68:
#endif
            fe_bg_request(3, 0);
            break;
        }
        fe_title_bar_create(3, 2, 2, 10);
        for (i = 0; i < 9; i++) {
            s32 sprite;

            button = &gFe->charIcons[i];
            if (is_unlocked(CHAR_FLAG(i)))
                sprite = gCharSelectSprites[i];
            else
                sprite = SPRITE_ID(82);
            LOAD_SPRITE(sprite);
            button->text.sprite = spr_create(sprite);
            spr_set_layer(button->text.sprite, gCharSelectLayers[i].x, 1);
            spr_set_anim(button->text.sprite, gCharSelectIdleAnims[i], rand(0x1000));
            button->text.x = gCharSelectPositions[i].x;
            button->text.y = gCharSelectPositions[i].y;
            button->text.flags = 0;
            button->text.slideFrom = gCharSelectSlides[i][0];
            button->text.slideDelay = gCharSelectSlides[i][1];
            LOAD_SPRITE(SPRITE_ID(98));
            button->panel.sprite = spr_create(SPRITE_ID(98));
            spr_set_layer(button->panel.sprite, gCharSelectLayers[i].y, 1);
            button->panel.x = gCharSelectPositions[i].x;
            button->panel.y = gCharSelectPositions[i].y;
            button->panel.flags = 0;
            button->panel.slideFrom = gCharSelectSlides[i][0];
            button->panel.slideDelay = gCharSelectSlides[i][1];
            spr_set_frame(button->panel.sprite, gCharPadFrames[i] << 8);
        }
        button = (struct FeButton *)&gFe->charName;
        button->text.y = gCharSelectNamePos[1] - 8;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        LOAD_SPRITE(SPRITE_ID(36));
#ifdef VERSION_PROTO
        spr_res_set_shared(SPRITE_ID(36));
#endif
        button->panel.sprite = spr_create(SPRITE_ID(36));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = gCharSelectNamePos[0];
        button->panel.y = gCharSelectNamePos[1];
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;
        for (player = 0; player < gGameMode.playerCount; player++) {


            gFe->charStates[player] = 0;
            item = &gFe->charCursors[player];
            if (gLinkMode) {
#ifdef VERSION_EUR
                switch (gLanguage) {
                case 0:
                    sprite = 85;
                    break;
                case 1:
                    sprite = 88;
                    break;
                case 2:
                    sprite = 86;
                    break;
                case 3:
                    sprite = 88;
                    break;
                case 4:
                    sprite = 87;
                    break;
                default:
                    sprite = -1;
                    break;
                }
#else
                s32 sprite = SPRITE_ID(85);
#endif
                LOAD_SPRITE(sprite);
                spr_res_set_shared(sprite);
                item->sprite = spr_create(sprite);
                spr_set_frame(item->sprite, player << 8);
            } else {
                LOAD_SPRITE(SPRITE_ID(84));
                item->sprite = spr_create(SPRITE_ID(84));
            }
            item->flags = 0;
        }
        item = &gFe->charStatPanel;
        LOAD_SPRITE(SPRITE_ID(100));
        item->sprite = spr_create(SPRITE_ID(100));
        spr_set_layer(item->sprite, 30, 1);
        item->x = 232;
        item->y = 160;
        item->flags = 0;
        item->slideFrom = 1;
        item->slideDelay = 0;
        LOAD_SPRITE(SPRITE_ID(101));
        for (row = 0; row < 3; row++) {
            for (icon = 0; icon < 3; icon++) {
                item = &gFe->charStats[row][icon];

                item->sprite = spr_create(SPRITE_ID(101));
                spr_set_layer(item->sprite, 25, 1);
                spr_set_anim(item->sprite, row, 0x100);
                item->x = -1;
                item->y = -1;
                item->flags = 0;
                item->slideFrom = 1;
                item->slideDelay = 0;
            }
        }
        charsel_name_update(0);
        charsel_cursors_place();
        gFe->step = 3;
        break;
    }
    case 3:
        if (counter_anim_update())
            gFe->step = 5;
        break;
    case 5: {
        s32 ready = 1;
        s32 moved = 0;
        s32 i;

        for (i = 0; i < gGameMode.playerCount; i++) {
            switch (gFe->charStates[i]) {
            case 0: {
                s32 character;

                ready = 0;
                gFe->charChanged[i] = 0;
                character = gGameMode.chosenChars[i];
                switch (gFe->action[i]) {
                case 3:
                    gFe->charChanged[i] = 1;
                    do {
                        character = gCharSelectNeighbours[character][0];
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                case 4:
                    gFe->charChanged[i] = 1;
                    do {
                        character = gCharSelectNeighbours[character][1];
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                case 1: {
                    s32 tries = 0;

                    do {
                        if (++tries > 2) {
#ifndef VERSION_PROTO
                            gFe->soundCue = 25;
#endif
                            gFe->charChanged[i] = 0;
                            character = gGameMode.chosenChars[i];
                        } else {
                            gFe->charChanged[i] = 1;
                            character = gCharSelectNeighbours[character][2];
                        }
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                }
                case 2: {
                    s32 tries = 0;

                    do {
                        if (++tries > 2) {
#ifndef VERSION_PROTO
                            gFe->soundCue = 25;
#endif
                            gFe->charChanged[i] = 0;
                            character = gGameMode.chosenChars[i];
                        } else {
                            gFe->charChanged[i] = 1;
                            character = gCharSelectNeighbours[character][3];
                        }
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                }
                case 5:
                case 6:
                    if (gGameMode.myLinkId == i)
                        gFe->soundCue = CUE_CHOOSE;
                    spr_set_anim(gFe->charIcons[gGameMode.chosenChars[i]].text.sprite,
                        gCharSelectChosenAnims[gGameMode.chosenChars[i]], 0);
                    gFe->charStates[i] = 1;
                    break;
                case 7:
                    if (i == 0) {
#ifndef VERSION_PROTO
                        gFe->soundCue = CUE_BACK;
#endif
                        gFe->step = STEP_BACK;
                    }
                    break;
#ifdef VERSION_PROTO
                case 8:
                    if (i == 0) {
                        s32 player;

                        for (player = 0; player < gGameMode.playerCount; player++)
                            gFe->charCursors[player].flags |= 0x40;
                        gFe->step = STEP_ASK_RETURN;
                    }
                    break;
#endif
                }
                if (gFe->charChanged[i]) {
                    if (is_unlocked(CHAR_FLAG(character))) {
                        moved = 1;
                        gGameMode.chosenChars[i] = character;
                        if (gGameMode.myLinkId == i)
                            gFe->soundCue = CUE_PICK;
                    }
                }
                break;
            }
            case 1:
                ready = 0;
                if (spr_anim_once(gFe->charIcons[gGameMode.chosenChars[i]].text.sprite, 0x60))
                    gFe->charStates[i] = 2;
                break;
            case 2:
                if (gFe->action[i] == 7) {
                    if (gGameMode.myLinkId == i)
                        gFe->soundCue = CUE_TAKE_BACK;
                    spr_set_anim(gFe->charIcons[gGameMode.chosenChars[i]].text.sprite,
                        gCharSelectIdleAnims[gGameMode.chosenChars[i]], 0);
                    gFe->charStates[i] = 0;
                }
                break;
            }
        }
        if (moved)
            charsel_cursors_place();
        if (ready)
            gFe->step = STEP_LEAVE;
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
            FREE_SPRITE(gCharSelectSprites[i]);
            FREE_SPRITE(SPRITE_ID(100));
            FREE_SPRITE(SPRITE_ID(101));
            FREE_SPRITE(SPRITE_ID(9));
        }
        fe_goto_state(nextState);
        left = 1;
    } else {
        struct FeItem *item;
        s32 i, player, row, icon;

        if (gFe->charChanged)   /* the array: always true */
            charsel_name_update(1);
        fe_item_draw2((struct FeButton *)&gFe->charName);
        if (gFe->step != STEP_ASK_RETURN) {
            for (player = 0; player < gGameMode.playerCount; player++) {
                item = &gFe->charCursors[player];
                if (gFe->phase == 1) {
                    if (gLinkMode && gGameMode.myLinkId == player && (gFrameCounter >> 3 & 1))
                        item->flags |= 0x40;
                    else
                        item->flags &= ~0x40;
                } else {
                    item->flags |= 0x40;
                }
                if (!gLinkMode)
                    spr_anim_loop(item->sprite, 0x80);
                fe_item_draw(item);
            }
        }
        for (i = 0; i < 9; i++) {
            s32 idle = 1;
            s32 player;

            for (player = 0; player < gGameMode.playerCount; player++) {
                if (gGameMode.chosenChars[player] == i && gFe->charStates[player] != 0)
                    idle = 0;
            }
            if (idle) {
                if (is_unlocked(CHAR_FLAG(i)))
                    spr_anim_pingpong(gFe->charIcons[i].text.sprite, 0x60);
                else
                    spr_anim_loop(gFe->charIcons[i].text.sprite, 0x18);
            }
            fe_item_draw2(&gFe->charIcons[i]);
        }
        item = &gFe->charStatPanel;
        fe_item_draw(item);
        for (row = 0; row < 3; row++) {
            s32 value = gCharSelectStats[gGameMode.chosenChars[gGameMode.myLinkId]][row];

            for (icon = 0; icon < 3; icon++) {
                struct FeItem *icon_ = &gFe->charStats[row][icon];

                icon_->x = item->x + icon * 8 - 21;
                icon_->y = item->y + gCharSelectStatRowY[row];
                if (icon * 2 < value)
                    icon_->flags &= ~0x40;
                else
                    icon_->flags |= 0x40;
                if (value >> 1 == icon && (value & 1)) {
                    icon_->flags &= ~0x40;
                    spr_set_frame(icon_->sprite, 0);
                } else {
                    spr_set_frame(icon_->sprite, 0x100);
                }
                fe_item_draw(icon_);
            }
        }
    }
    heap_check();
    return left;
}
