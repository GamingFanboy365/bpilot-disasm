/* Front end: the options page */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

extern s8 gLanguage;
extern const s32 gOptionsRowY[7];
extern const char *const gNameLetters[39];

extern void music_volume_set(s32 volume);
extern void sfx_volume_set(s32 volume);
extern s32 panel_sprite_width(s32 res);
extern void volume_bar_update(struct FeItem *item, s32 volume);
extern void options_items_create(s32 replace);
extern void text_blocks_free(void);
extern void text_language_load(s32 when);

void options_draw(void)
{
    s32 i;

    if (gMenuState->optionShown != gGameMode.optionRow) {
        if (gMenuState->optionShown != -1)
            sprite_set_palette(gMenuState->options[gMenuState->optionShown].panel.sprite, 0x22);
        sprite_set_palette(gMenuState->options[gGameMode.optionRow].panel.sprite, 0x25);
        gMenuState->optionShown = gGameMode.optionRow;
    }
    for (i = 0; i < 7; i++) {
        if (i == 0)             /* LANGUAGE is not shown */
            i = 1;
        fe_item_draw2(&gMenuState->options[i]);
    }
    fe_item_draw2(&gMenuState->optionWeapons[0]);
    fe_item_draw2(&gMenuState->optionWeapons[1]);
    fe_item_draw2(&gMenuState->optionVolumes[0]);
    fe_item_draw2(&gMenuState->optionVolumes[1]);
    fe_item_draw2(&gMenuState->optionReverse[0]);
    fe_item_draw2(&gMenuState->optionReverse[1]);
    fe_item_draw2(&gMenuState->optionName);
}

s32 state_55_options(void)
{
    s32 done = 0;
    s32 ret = 0;
    s32 i;
    struct FeButton *button;

    switch (gMenuState->step) {
    case 0: {
        char *name;

        fe_open_page(3);
        menu_set_background(3, 3);
        menu_draw_title(0x15, 2, 2, 0);
        music_volume_set((s16)(gSaveData.musicVolume & ~0x3F));
        sfx_volume_set((s16)(gSaveData.sfxVolume & ~0x3F));
        if (sprite_gfx_is_compressed(0x53) && !sprite_gfx_is_loaded(0x53))
            sprite_gfx_load(0x53);
        if (sprite_gfx_is_compressed(0x56) && !sprite_gfx_is_loaded(0x56))
            sprite_gfx_load(0x56);
        sprite_res_set_shared(0x53);
        sprite_res_set_shared(0x56);
        for (i = 0; i < 7; i++) {
            s32 y, n;

            if (i == 0)
                i = 1;
            n = i;
            button = &gMenuState->options[n];
            n = gOptionsRowY[i];
            y = n;
            button->text.flags = 0;
            button->text.slideFrom = 4;
            button->text.slideDelay = 0;
            button->panel.flags = 0;
            button->panel.slideFrom = 4;
            button->panel.slideDelay = 0;
            button->text.y = y - 18;
            button->panel.y = y - 10;
        }

        button = &gMenuState->optionWeapons[0];
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.y = gOptionsRowY[1] - 10;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        if (gSaveData.linkWeapons)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.y = button->panel.y - 8;

        button = &gMenuState->optionWeapons[1];
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.y = gOptionsRowY[1] - 10;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        if (!gSaveData.linkWeapons)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.y = button->panel.y - 8;

        button = &gMenuState->optionVolumes[0];
        button->text.sprite = sprite_create(0x53);
        sprite_set_layer(button->text.sprite, 25, 1);
        sprite_set_palette(button->text.sprite, 0x24);
        volume_bar_update(&button->text, gSaveData.musicVolume);
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x56);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = (panel_sprite_width(0x56) >> 1) + 160;
        button->panel.y = gOptionsRowY[2] - 10;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        button->text.y = button->panel.y;

        button = &gMenuState->optionVolumes[1];
        button->text.sprite = sprite_create(0x53);
        sprite_set_layer(button->text.sprite, 25, 1);
        sprite_set_palette(button->text.sprite, 0x24);
        volume_bar_update(&button->text, gSaveData.sfxVolume);
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x56);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = (panel_sprite_width(0x56) >> 1) + 160;
        button->panel.y = gOptionsRowY[3] - 10;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        button->text.y = button->panel.y;

        button = &gMenuState->optionReverse[0];
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.y = gOptionsRowY[4] - 10;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        if (gSaveData.invertY)
            button->panel.flags = 0x40;
        else
            button->panel.flags = 0;
        button->text.y = button->panel.y - 8;

        button = &gMenuState->optionReverse[1];
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.y = gOptionsRowY[4] - 10;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        if (!gSaveData.invertY)
            button->panel.flags = 0x40;
        button->text.y = button->panel.y - 8;

        button = &gMenuState->optionName;
        name = heap_alloc(4, 8);
        name[4] = 0;            /* past the end; [3] stays as it was */
        for (i = 0; i < 3; i++)
            name[i] = *gNameLetters[gSaveData.defaultName[i]];
        button->text.sprite = text_create(name, 2);
        heap_free(name);
        sprite_set_layer(button->text.sprite, 25, 1);
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = sprite_create(0x53);
        sprite_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = (gTextWidth >> 1) + 160;
        button->panel.y = gOptionsRowY[5] - 10;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        button->panel.flags = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);
        button->text.y = gOptionsRowY[5] - 18;
        options_items_create(0);
        gMenuState->optionShown = -1;
        gMenuState->step = 3;
        break;
    }
    case 3:
        if (fe_slide_in())
            gMenuState->step = 5;
        break;
    case 5:
        switch (gMenuState->action[gGameMode.myLinkId]) {
        case 5:
            switch (gGameMode.optionRow) {
            case 6:
                gMenuState->soundCue = 4;
                gMenuState->step = STEP_LEAVE;
                fe_goto_state(0x38);
                break;
            case 5:
                gMenuState->soundCue = 4;
                gMenuState->step = STEP_LEAVE;
                fe_goto_state(0x3A);
                break;
            }
            break;
        case 7:
            gMenuState->soundCue = 5;
            gMenuState->step = STEP_BACK;
            break;
        case 1:
            gMenuState->soundCue = 1;
            gGameMode.optionRow = wrap_range(gGameMode.optionRow - 1, 0, 6);
            if (gGameMode.optionRow == 0)
                gGameMode.optionRow = wrap_range(gGameMode.optionRow - 1, 0, 6);
            break;
        case 2:
            gMenuState->soundCue = 1;
            gGameMode.optionRow = wrap_range(gGameMode.optionRow + 1, 0, 6);
            if (gGameMode.optionRow == 0)
                gGameMode.optionRow = wrap_range(gGameMode.optionRow + 1, 0, 6);
            break;
        case 3:
            switch (gGameMode.optionRow) {
            case 0:
                gMenuState->soundCue = 1;
                gLanguage = wrap_range(gLanguage - 1, 0, 0);
                text_blocks_free();
                text_language_load(0);
                options_items_create(1);
                break;
            case 1:
                if (gSaveData.linkWeapons) {
                    gMenuState->soundCue = 1;
                    gSaveData.linkWeapons = 0;
                    gMenuState->optionWeapons[0].panel.flags &= ~0x40;
                    gMenuState->optionWeapons[1].panel.flags |= 0x40;
                }
                break;
            case 2:
                if (gSaveData.musicVolume > 0) {
                    gMenuState->soundCue = 1;
                    if (gSaveData.musicVolume < 0x40)
                        music_volume_set(0);
                    else
                        music_volume_set(gSaveData.musicVolume - 0x40);
                    volume_bar_update(&gMenuState->optionVolumes[0].text, gSaveData.musicVolume);
                }
                break;
            case 3:
                if (gSaveData.sfxVolume > 0) {
                    gMenuState->soundCue = 1;
                    if (gSaveData.sfxVolume < 0x40)
                        sfx_volume_set(0);
                    else
                        sfx_volume_set(gSaveData.sfxVolume - 0x40);
                    volume_bar_update(&gMenuState->optionVolumes[1].text, gSaveData.sfxVolume);
                }
                break;
            case 4:
                if (gSaveData.invertY) {
                    gMenuState->soundCue = 1;
                    gSaveData.invertY = 0;
                    gMenuState->optionReverse[0].panel.flags &= ~0x40;
                    gMenuState->optionReverse[1].panel.flags |= 0x40;
                }
                break;
            }
            break;
        case 4:
            switch (gGameMode.optionRow) {
            case 0:
                gMenuState->soundCue = 1;
                gLanguage = wrap_range(gLanguage + 1, 0, 0);
                text_blocks_free();
                text_language_load(0);
                options_items_create(1);
                break;
            case 1:
                if (!gSaveData.linkWeapons) {
                    gMenuState->soundCue = 1;
                    gSaveData.linkWeapons = 1;
                    gMenuState->optionWeapons[0].panel.flags |= 0x40;
                    gMenuState->optionWeapons[1].panel.flags &= ~0x40;
                }
                break;
            case 2:
                if (gSaveData.musicVolume < 0x100) {
                    gMenuState->soundCue = 1;
                    if (gSaveData.musicVolume >= 0xC0)
                        music_volume_set(0x100);
                    else
                        music_volume_set(gSaveData.musicVolume + 0x40);
                    volume_bar_update(&gMenuState->optionVolumes[0].text, gSaveData.musicVolume);
                }
                break;
            case 3:
                if (gSaveData.sfxVolume < 0x100) {
                    gMenuState->soundCue = 1;
                    if (gSaveData.sfxVolume >= 0xC0)
                        sfx_volume_set(0x100);
                    else
                        sfx_volume_set(gSaveData.sfxVolume + 0x40);
                    volume_bar_update(&gMenuState->optionVolumes[1].text, gSaveData.sfxVolume);
                }
                break;
            case 4:
                if (!gSaveData.invertY) {
                    gMenuState->soundCue = 1;
                    gSaveData.invertY = 1;
                    gMenuState->optionReverse[0].panel.flags |= 0x40;
                    gMenuState->optionReverse[1].panel.flags &= ~0x40;
                }
                break;
            }
            break;
        }
        break;
    case STEP_BACK:
        if (fe_slide_out(30, 2))
            done = autosave_screen_update();
        break;
    case STEP_LEAVE:
        done = fe_slide_out(30, 2);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gMenuState->step == STEP_LEAVE) {
            switch (gGameMode.optionRow) {
            case 6:
                fe_goto_state(0x38);
                break;
            case 5:
                fe_goto_state(0x3A);
                break;
            default:
                fe_goto_state(0);
                break;
            }
        } else {
            fe_goto_state(0);
        }
        ret = 1;
    } else {
        options_draw();
    }
    return ret;
}

#endif
