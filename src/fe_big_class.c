/* The class select page */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define CUE_CLASS 1
#define WIPE_SHAPE 1
#define STEP_CHOSEN STEP_LEAVE
#else
#define CUE_CLASS 19
#define WIPE_SHAPE 0
#define STEP_CHOSEN 9           /* waits for the voice */
#endif

extern const s32 gClassSelectSprites[4];
extern const s32 gClassIdleAnims[4];
extern const s32 gClassPadFrames[4];
extern const s32 gClassBackgrounds[4];
extern const s32 gClassSelectNamePos[2];
extern const struct FePos gClassSelectPositions[4];
extern const s32 gClassSelectSlides[4][2];

extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void spr_set_frame(s32 sprite, s32 frame);
extern s32 snd_is_playing(s32 handle);

s32 classsel_update(enum PlaneClass *choice, s32 nextState, s32 leaveKind)
{
    struct FeButton *button;
    struct FeItem *item;
    u32 class;
    u32 i;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        switch (gGameMode.gameType) {
#ifndef VERSION_PROTO
        case 0:
#endif
        case 1:
            fe_bg_request(1, gClassBackgrounds[*choice]);
            break;
#ifndef VERSION_PROTO
        case 2:
            fe_bg_request(3, 0);
            break;
        case 3:
            fe_bg_request(0, 1);
            break;
#endif
        }
        switch (gGameMode.gameType) {
        case 1:
            fe_title_bar_create(8, 2, 2, 10);
            break;
        case 0:
        case 2:
        case 3:
            fe_title_bar_create(11, 2, 2, 10);
            break;
        }
        for (i = 0; i < 4; i++) {
            if (class_is_unlocked(i)) {
                button = &gFe->classIcons[i];
                if (spr_res_is_compressed(gClassSelectSprites[i]) && !spr_res_is_loaded(gClassSelectSprites[i]))
                    spr_res_load(gClassSelectSprites[i]);
                button->text.sprite = spr_create(gClassSelectSprites[i]);
                spr_set_layer(button->text.sprite, 25, 1);
                spr_set_anim(button->text.sprite, gClassIdleAnims[i], 0);
                button->text.x = gClassSelectPositions[i].x;
                button->text.y = gClassSelectPositions[i].y;
                button->text.flags = 0;
                button->text.slideFrom = gClassSelectSlides[i][0];
                button->text.slideDelay = gClassSelectSlides[i][1];
                spr_set_frame(button->text.sprite, (i & 3) << 8);
                if (spr_res_is_compressed(SPRITE_ID(98)) && !spr_res_is_loaded(SPRITE_ID(98)))
                    spr_res_load(SPRITE_ID(98));
                button->panel.sprite = spr_create(SPRITE_ID(98));
                spr_set_layer(button->panel.sprite, 30, 1);
                button->panel.x = gClassSelectPositions[i].x;
                button->panel.y = gClassSelectPositions[i].y;
                button->panel.flags = 0;
                button->panel.slideFrom = gClassSelectSlides[i][0];
                button->panel.slideDelay = gClassSelectSlides[i][1];
                spr_set_frame(button->panel.sprite, gClassPadFrames[i] << 8);
                if (i == 0 && !class_is_unlocked(1) && !class_is_unlocked(2) && !class_is_unlocked(3)) {
                    button->text.x = 120;
                    button->text.y = 80;
                    button->panel.x = 120;
                    button->panel.y = 80;
                }
            }
        }
        button = &gFe->className;
        button->text.y = gClassSelectNamePos[1] - 8;
        button->text.flags = 0;
        button->text.slideFrom = 4;
        button->text.slideDelay = 0;
        if (spr_res_is_compressed(SPRITE_ID(36)) && !spr_res_is_loaded(SPRITE_ID(36)))
            spr_res_load(SPRITE_ID(36));
        spr_res_set_shared(SPRITE_ID(36));
        button->panel.sprite = spr_create(SPRITE_ID(36));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = gClassSelectNamePos[0];
        button->panel.y = gClassSelectNamePos[1];
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        if (spr_res_is_compressed(SPRITE_ID(84)) && !spr_res_is_loaded(SPRITE_ID(84)))
            spr_res_load(SPRITE_ID(84));
        item = &gFe->classCursor;
        item->sprite = spr_create(SPRITE_ID(84));
        item->flags = 0;
        classsel_name_update(*choice, 0);
        gFe->step = 3;
        break;
    case 3:
        if (counter_anim_update())
            gFe->step = 5;
        break;
    case 5:
        gFe->classChanged = 0;
        if (gFe->bgFade == 0) {
            switch (gFe->action[0]) {
            case 5:
            case 6:
#ifndef VERSION_PROTO
                switch (fe_get_mode_class()) {
                case 0:
                    gFe->soundCue = 21;
                    break;
                case 1:
                    gFe->soundCue = 22;
                    break;
                case 2:
                    gFe->soundCue = 23;
                    break;
                case 3:
                    gFe->soundCue = 24;
                    break;
                }
#endif
                if (leaveKind == 3)
                    wipe_start_full(WIPE_SHAPE, 0);
                gFe->step = STEP_CHOSEN;
                break;
            case 1:
                if (class_is_unlocked(2) && *choice != 2) {
                    gFe->classChanged = 1;
                    *choice = 2;
#ifndef VERSION_PROTO
                    gGameMode.track = 0;
#endif
                    if (gGameMode.gameType == 1)
                        fe_bg_request(1, 3);
                }
                break;
            case 2:
                if (class_is_unlocked(3) && *choice != 3) {
                    gFe->classChanged = 1;
                    *choice = 3;
#ifndef VERSION_PROTO
                    gGameMode.track = 0;
#endif
                    if (gGameMode.gameType == 1)
                        fe_bg_request(1, 2);
                }
                break;
            case 3:
                if (*choice != 0) {
                    gFe->classChanged = 1;
                    *choice = 0;
#ifndef VERSION_PROTO
                    gGameMode.track = 0;
#endif
                    if (gGameMode.gameType == 1)
                        fe_bg_request(1, 0);
                }
                break;
            case 4:
                if (class_is_unlocked(1) && *choice != 1) {
                    gFe->classChanged = 1;
                    *choice = 1;
#ifndef VERSION_PROTO
                    gGameMode.track = 0;
#endif
                    if (gGameMode.gameType == 1)
                        fe_bg_request(1, 1);
                }
                break;
            case 7:
#ifndef VERSION_PROTO
                gFe->soundCue = CUE_BACK;
#endif
                gFe->nextState = gFeStates[gGameMode.state].backState;
                gFe->step = STEP_BACK;
                break;
            case 8:
                gFe->step = STEP_ASK_RETURN;
                break;
            }
        }
        if (gFe->classChanged)
            gFe->soundCue = CUE_CLASS;
        break;
#ifndef VERSION_PROTO
    case STEP_CHOSEN:
        if (!snd_is_playing(gFe->cueSound))
            gFe->step = STEP_LEAVE;
        break;
#endif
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
            if (spr_res_is_compressed(gClassSelectSprites[i]) && spr_res_is_loaded(gClassSelectSprites[i]))
                spr_res_free(gClassSelectSprites[i]);
        }
        fe_goto_state(nextState);
        return 1;
    }
    fe_bg_scroll_update();
    class = *choice;
    if (gFe->classChanged)
        classsel_name_update(class, 1);
    fe_item_draw2(&gFe->className);
    if (gFe->step != STEP_ASK_RETURN) {
        if (gFe->phase == 1)
            gFe->classCursor.flags = 0;
        else
            gFe->classCursor.flags = 0x40;
        spr_anim_loop(gFe->classCursor.sprite, 0x80);
        fe_item_draw(&gFe->classCursor);
    }
    {
        u32 i;
    for (i = 0; i < 4; i++) {
        if (class_is_unlocked(i)) {
            if (gFe->step != 8 || class != i)
                spr_anim_pingpong(gFe->classIcons[i].text.sprite, 0x60);
            fe_item_draw2(&gFe->classIcons[i]);
        }
    }
    }
    return 0;
}
