/* Front end: places after a race: linked games, final standings, the picture page after a win */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define WIPE_PLAIN 1
#define NUMBER_PANEL 34
#define NUMBER_X 170
#define PALETTE_GROUP_PICTURE 154
#else
#define WIPE_PLAIN 0
#define NUMBER_PANEL 35
#define NUMBER_X 180
#define PALETTE_GROUP_PICTURE 157
#endif

extern const u32 gCharWipeShapes[9];
extern const s32 gFinalStandingsRowY[4];
extern u16 gPalBgDirty;

extern void results_draw(s32 showPoints);
extern void results_rows_create(void);
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void bg_realloc(void);
extern void bg_system_alloc(void);
extern void bg_system_free(void);
extern void objtile_bitmap_mode_on(void);
extern void objtile_bitmap_mode_off(void);
extern void pal_bg_load(s32 palette);
extern void res_load_to(void *dst, s32 type, s32 index, u32 *size);
extern void multi_results_leave_on_button(void);
extern void dogfight_results_leave_on_button(void);
extern void spr_set_frame(s32 sprite, s32 frame);

s32 state_36_final_standings(void)
{
    s32 order[4];
    s32 used[4];
    s32 i;
    s32 j, n;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(0x15);
        fe_title_bar_create(311, 0, 0, 0);
        wipe_start_full(WIPE_PLAIN, 1);
        for (j = 0; j < gGameMode.playerCount; j++)
            used[j] = 0;
        for (n = 0; n < gGameMode.playerCount; n++) {
            s32 best = -1;
            s32 points = -1;
            s32 k;

            for (k = 0; k < gGameMode.playerCount; k++) {
                if (!used[k] && gGameMode.points[k] > points) {
                    best = k;
                    points = gGameMode.points[k];
                }
            }
            used[best] = 1;
            order[n] = best;
        }
        for (n = 0; n < gGameMode.playerCount; n++) {
            struct FeResultRow *row = &gFe->finalRows[n];

            if (order[n] == gGameMode.myLinkId) {
                gFe->battleMapList.unk0[0] = n;
                row->name.sprite = text_sprite_create_line(289, order[n], 0x1001);
            } else {
                row->name.sprite = text_sprite_create_line(289, order[n], 1);
            }
            spr_set_layer(row->name.sprite, 25, 1);
            row->name.y = gFinalStandingsRowY[n] - 8;
            row->name.flags = 0;
            row->name.slideFrom = 0;
            row->name.slideDelay = 0;
            row->panel.sprite = spr_create(SPRITE_ID(34));
            spr_set_layer(row->panel.sprite, 25, 1);
            row->panel.x = 185;
            row->panel.y = row->name.y + 8;
            row->panel.flags = 0;
            row->panel.slideFrom = 0;
            row->panel.slideDelay = 0;
            row->name.x = row->panel.x - (gTextWidth >> 1);
            row->icon.sprite = spr_create(char_icon_sprite_get(gGameMode.racers[order[n]].character));
            spr_set_layer(row->icon.sprite, 25, 1);
            row->icon.x = 230;
            row->icon.y = row->panel.y;
            row->icon.flags = 0;
            row->icon.slideFrom = 0;
            row->icon.slideDelay = 0;
        }
        gGameMode.feReturn = 0;
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
        case 7:
            gFe->step = STEP_LEAVE;
            break;
        }
        break;
    case STEP_LEAVE:
        if (fe_cube_wipe_update()) {
            fe_goto_state(1);
            done = 1;
        }
        break;
    }
    if (done)
        return 1;
    text_sprite_wave_on(gFe->finalRows[gFe->battleMapList.unk0[0]].name.sprite);
    for (i = 0; i < gGameMode.playerCount; i++)
        fe_item_draw3(&gFe->finalRows[i]);
    return 0;
}

s32 win_page_update(s32 page, s32 nextState, s32 a2, s32 a3)
{
    s32 i;
#ifdef VERSION_PROTO
    s32 done = 0;
#else
    s32 done;
    s32 leave = 0;
#endif

    switch (gFe->step) {
    case 0:
        switch (fe_get_mode_class()) {
        case 2:
#ifdef VERSION_PROTO
            bg_system_alloc();
#else
            bg_realloc();
#endif
            objtile_bitmap_mode_on();
            pal_bg_load(PALETTE_GROUP_PICTURE);
            pal_bg_set_brightness(0x100, 0);
            gPalBgDirty = -1;
            res_load_to((void *)0x06000000, 10, 0, 0);
            REG16(0x04000000) = 0x7444;
            REG16(0x04000020) = 0x100;
            REG16(0x04000022) = 0;
            REG16(0x04000024) = 0;
            REG16(0x04000026) = 0x100;
            REG16(0x04000018) = 0;
            REG16(0x0400001A) = 0;
            REG32(0x04000028) = 0;
            REG32(0x0400002C) = 0;
            REG32(0x0400000C) |= 1;
            results_rows_create();
            for (i = 0; i < gGameMode.racerCount; i++) {
                struct FeResultRow *row = &gFe->resultRows[i];
                struct FeButton *points = &gFe->resultPoints[i];
                struct FeItem *player = &gFe->resultPlayers[i];

                row->name.x -= 48;
                row->panel.x -= 48;
                row->icon.x -= 48;
                row->name.y -= 12;
                row->panel.y -= 12;
                row->icon.y -= 12;
                points->text.x -= 48;
                points->panel.x -= 48;
                points->text.y -= 12;
                points->panel.y -= 12;
                player->x -= 48;
                player->y -= 12;
            }
            break;
        case 3:
            fe_open_page(page);
            fe_title_bar_create(320, 2, 2, 10);
            results_rows_create();
            break;
        default:
            fe_open_page(page);
            break;
        }
        switch (a2) {
        case 2:
            gFe->step = 2;
            break;
        case 3:
            wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
            gFe->step = 1;
            break;
        }
        break;
    case 1:
        fe_slide_setup(120, 8, 8);
        if (wipe_update())
            gFe->step = 3;
        break;
    case 2:
        if (counter_anim_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
        case 7:
            gFe->step = 6;
            break;
        }
        break;
    case 6:
        if (fe_slide_out(120, 1)) {
            if (a3 == 3)
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 0);
            gFe->step = STEP_LEAVE;
        }
        break;
    case STEP_LEAVE:
#ifndef VERSION_PROTO
        done = 0;
#endif
        switch (a3) {
        case 2:
            done = fe_cube_wipe_update();
            break;
        case 3:
            done = wipe_update();
            break;
        }
        if (done) {
            if (fe_get_mode_class() == 2) {
                bg_system_free();
                objtile_bitmap_mode_off();
            }
            fe_goto_state(nextState);
#ifndef VERSION_PROTO
            leave = 1;
#endif
        }
        break;
    }
#ifdef VERSION_PROTO
    switch (gGameMode.gameType) {
    case 2:
    case 3:
        fe_bg_scroll_update();
        break;
    }
    if (done)
        return 1;
#else
    if (leave)
        return 1;
#endif
    switch (fe_get_mode_class()) {
    case 2:
    case 3:
        results_draw(1);
        break;
    }
    return 0;
}

s32 state_59_multi_results(void)
{
    struct FeButton *button;
    struct FeItem *icon;
    s32 place;
    s32 i;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(11);
        wipe_start_full(WIPE_PLAIN, 1);
        place = gGameMode.racers[gGameMode.myLinkId].place;
        gFe->mapPicture = spr_create(13);
        spr_set_layer(gFe->mapPicture, 25, 0);
        spr_set_frame(gFe->mapPicture, place << 8);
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
        multi_results_leave_on_button();
        break;
    case 5:
        if (gFe->resultWait == 0)
            gFe->step = 6;
        else
            gFe->resultWait--;
        multi_results_leave_on_button();
        break;
    case 6:
        if (fe_slide_out(20, 2))
            gFe->step = 7;
        multi_results_leave_on_button();
        break;
    case STEP_LEAVE:
        if (fe_cube_wipe_update()) {
            fe_goto_state(51);
            done = 1;
        }
        break;
    }
    spr_set_pos(gFe->mapPicture, 168, 34, 0);
    if (done)
        return 1;
    fe_item_draw2(&gFe->placeName);
    fe_item_draw(&gFe->placeIcon);
    fe_item_draw2(&gFe->placeNumber);
    return 0;
}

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
