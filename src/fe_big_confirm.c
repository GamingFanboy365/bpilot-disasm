/* Front end: the YES / NO page */
#include "fe_big.h"

extern struct CubeWipe *gCubeWipe;
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);

/* Starts at NO for the questions about leaving a race or a save */
s32 confirm_update(s32 title, s32 question, s32 yesState, s32 noState)
{
    struct FeButton *button;
    s32 done = 0;
    s32 ret = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        fe_bg_request(3, 3);
        fe_title_bar_create(title, 2, 2, 0);
        if (spr_res_is_compressed(SPRITE_ID(32)) && !spr_res_is_loaded(SPRITE_ID(32)))
            spr_res_load(SPRITE_ID(32));
        spr_res_set_shared(SPRITE_ID(32));
        switch (question) {
        case 35:
        case 40:
        case 303:
            gFe->yesChosen = 0;
            break;
        default:
            gFe->yesChosen = 1;
            break;
        }
        button = &gFe->confirmText;
        button->text.sprite = text_sprite_create(question, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.x = 120 - (gTextWidth >> 1);
        button->text.y = 62;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 10;
        button->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 120;
        button->panel.y = 70;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 10;

        button = &gFe->confirmYes;
        button->text.sprite = text_sprite_create_line(37, 0, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 82;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(32));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 100;
        button->panel.y = 90;
        button->panel.flags = 0;
        button->panel.slideFrom = 1;
        button->panel.slideDelay = 0;
        if (!gFe->yesChosen)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        button = &gFe->confirmNo;
        button->text.sprite = text_sprite_create_line(37, 1, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 82;
        button->text.flags = 0;
        button->text.slideFrom = 1;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(32));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 140;
        button->panel.y = 90;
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
        if (gCubeWipe) {
            gFe->slideTimer = 0;
            if (counter_anim_update())
                gFe->step = 3;
        } else if (fe_slide_in()) {
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
#ifdef VERSION_PROTO
            gFe->soundCue = 4;
            if (gFe->yesChosen && yesState == 17)
                wipe_start_full(1, 0);
#else
            if (gFe->yesChosen) {
                gFe->soundCue = 26;
                if (yesState == 17)
                    wipe_start_full(0, 0);
            } else {
                gFe->soundCue = 4;
            }
#endif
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
        if (gFe->yesChosen && yesState == 17)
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
        if (gFe->yesChosen)
            fe_goto_state(yesState);
        else
            fe_goto_state(noState);
        ret = 1;
    } else {
        fe_item_draw2(&gFe->confirmText);
        fe_item_draw2(&gFe->confirmYes);
        fe_item_draw2(&gFe->confirmNo);
    }
    return ret;
}
