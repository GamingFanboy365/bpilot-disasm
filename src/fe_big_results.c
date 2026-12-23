/* Front end: the results of a dogfight */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define WIPE_PLAIN 1
#define NUMBER_PANEL 34
#define NUMBER_X 170
#else
#define WIPE_PLAIN 0
#define NUMBER_PANEL 35
#define NUMBER_X 180
#endif

extern void wipe_start_full(s32 shape, s32 direction);
extern void dogfight_results_leave_on_button(void);

s32 state_71_dogfight_results(void)
{
    struct FeButton *button;
    struct FeItem *icon;
    s32 i;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(0x16);
        wipe_start_full(WIPE_PLAIN, 1);
        gGameMode.feReturn = 0;
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update()) {
            fe_slide_setup(20, 8, 5);
            gFe->step = 7;
        }
        break;
    case 7:
        for (i = 0; gGameMode.racers[i].place != gFe->resultPlace; i++)
            ;
        button = &gFe->placeName;
        button->text.sprite = text_sprite_create_line(21, gFe->resultPlace, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 142;
        button->text.flags = 0;
        button->text.slideFrom = 4;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(32));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 70;
        button->panel.y = button->text.y + 8;
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        icon = &gFe->placeIcon;
        icon->sprite = spr_create(char_icon_sprite_get(gGameMode.racers[i].character));
        spr_set_layer(icon->sprite, 25, 1);
        icon->x = 114;
        icon->y = 150;
        icon->flags = 0;
        icon->slideFrom = 1;
        icon->slideDelay = 0;

        button = &gFe->placeNumber;
        button->text.sprite = text_sprite_create_line(289, i, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 142;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(NUMBER_PANEL));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = NUMBER_X;
        button->panel.y = button->text.y + 8;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        gFe->resultPlace = wrap_range(gFe->resultPlace + 1, 0, gGameMode.playerCount - 1);
        gFe->step = 4;
        break;
    case 4:
        if (fe_slide_in()) {
            gFe->resultWait = 90;
            gFe->step = 5;
        }
        dogfight_results_leave_on_button();
        break;
    case 5:
        if (gFe->resultWait == 0)
            gFe->step = 6;
        else
            gFe->resultWait--;
        dogfight_results_leave_on_button();
        break;
    case 6:
        if (fe_slide_out(20, 2))
            gFe->step = 7;
        dogfight_results_leave_on_button();
        break;
    case STEP_LEAVE:
        if (fe_cube_wipe_update()) {
            fe_goto_state(69);
            done = 1;
        }
        break;
    }
    if (done)
        return 1;
    fe_item_draw2(&gFe->placeName);
    fe_item_draw(&gFe->placeIcon);
    fe_item_draw2(&gFe->placeNumber);
    return 0;
}
