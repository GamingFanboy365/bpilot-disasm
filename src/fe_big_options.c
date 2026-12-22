/* The options page: language, volumes, player name, erase */
#include "gba.h"
#include "fe_big.h"

/* EUR and the prototype have a row for the language, USA starts at row 1 */
#ifdef VERSION_USA
#define LANGUAGE_LAST 0
#define BARS_Y 60
#else
#define LANGUAGE_LAST 4
#define BARS_Y 70
#endif

#ifdef VERSION_PROTO
#define CUE_ROW 1
#define CUE_ENTER 4
#else
#define CUE_ROW 18
#define CUE_ENTER 3
#endif

extern const s32 gOptionsRowY[5];
extern const char *const gNameLetters[];
extern s8 gLanguage;
extern void sfx_volume_set(s32 volume);
extern void music_volume_set(s32 volume);
extern void volume_bar_update(struct FeItem *item, s32 volume);
#ifdef VERSION_PROTO
extern void options_items_create(s32 replace);
#else
extern void options_items_create(void);
#define options_items_create(replace) options_items_create()
#endif
extern void text_blocks_free(void);
extern void text_language_load(s32 when);

s32 state_64_options(void)
{
    struct FeButton *button;
    char *name;
    s32 x;
    s32 done = 0;
    s32 ret = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        fe_bg_request(3, 3);
        fe_title_bar_create(27, 2, 2, 0);
        music_volume_set((s16)(gSave.musicVolume & ~0x3F));
        sfx_volume_set((s16)(gSave.sfxVolume & ~0x3F));
        if (spr_res_is_compressed(SPRITE_ID(32)) && !spr_res_is_loaded(SPRITE_ID(32)))
            spr_res_load(SPRITE_ID(32));
        if (spr_res_is_compressed(SPRITE_ID(35)) && !spr_res_is_loaded(SPRITE_ID(35)))
            spr_res_load(SPRITE_ID(35));
        spr_res_set_shared(SPRITE_ID(32));
        spr_res_set_shared(SPRITE_ID(35));
        {
            s32 i;
            for (i = 0; i < 5; i++) {
#ifdef VERSION_USA
                if (i == 0)
                    i = 1;
#endif
                button = &gFe->options[i];
                button->text.y = gOptionsRowY[i] - 8;
                button->text.flags = 0;
                button->text.slideFrom = 4;
                button->text.slideDelay = 0;
                button->panel.y = gOptionsRowY[i];
                button->panel.flags = 0;
                button->panel.slideFrom = 4;
                button->panel.slideDelay = 0;
#ifdef VERSION_USA
                button->text.y -= 10;
                button->panel.y -= 10;
#endif
            }
        }
#ifndef VERSION_USA
        button = &gFe->languageName;
        button->text.y = 42;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(35));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.y = 50;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        x = (panel_sprite_width(SPRITE_ID(35)) >> 1) + 160;
        button->panel.x = x;
#endif

        button = &gFe->musicBar;
        volume_bar_update(&button->text, gSave.musicVolume);
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(35));
        spr_set_layer(button->panel.sprite, 30, 1);
#ifdef VERSION_USA
        x = (panel_sprite_width(SPRITE_ID(35)) >> 1) + 160;
#endif
        button->panel.x = x;
        button->text.y = button->panel.y = BARS_Y;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;

        button = &gFe->sfxBar;
        volume_bar_update(&button->text, gSave.sfxVolume);
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(35));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = x;
        button->text.y = button->panel.y = BARS_Y + 20;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;

        button = &gFe->playerName;
        name = mem_alloc(4, 8);
        name[4] = 0;
        {
            s32 i;
            for (i = 0; i < 3; i++)
                name[i] = gNameLetters[gSave.defaultName[i]][0];
        }
        button->text.sprite = text_sprite_create_str(name, 1);
        mem_free(name);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(32));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
#ifdef VERSION_PROTO
        button->panel.x = (gTextWidth >> 1) + 160;
#else
        button->panel.x = 176;
#endif
        button->panel.flags = 0;
        button->panel.y = BARS_Y + 40;
        button->text.x = button->panel.x - (gTextWidth >> 1);
        button->text.y = BARS_Y + 32;
        options_items_create(0);
#ifdef VERSION_USA
        gFe->optionChoice = 1;
#else
        gFe->optionChoice = 0;
#endif
        gFe->optionShown = -1;
        gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 5:
            switch (gFe->optionChoice) {
            case 4:
                gFe->soundCue = CUE_ENTER;
                gFe->step = STEP_LEAVE;
                fe_goto_state(65);
                break;
            case 3:
                gFe->soundCue = CUE_ENTER;
                gFe->step = STEP_LEAVE;
                fe_goto_state(67);
                break;
            }
            break;
        case 7:
            gFe->soundCue = CUE_BACK;
            gFe->step = STEP_BACK;
            break;
        case 1:
            gFe->soundCue = CUE_ROW;
            gFe->optionChoice = wrap_range(gFe->optionChoice - 1, 0, 4);
#ifdef VERSION_USA
            if (gFe->optionChoice == 0)
                gFe->optionChoice = wrap_range(gFe->optionChoice - 1, 0, 4);
#endif
            break;
        case 2:
            gFe->soundCue = CUE_ROW;
            gFe->optionChoice = wrap_range(gFe->optionChoice + 1, 0, 4);
#ifdef VERSION_USA
            if (gFe->optionChoice == 0)
                gFe->optionChoice = wrap_range(gFe->optionChoice + 1, 0, 4);
#endif
            break;
        case 3:
            switch (gFe->optionChoice) {
            case 0:
                gFe->soundCue = CUE_MOVE;
                gLanguage = wrap_range(gLanguage - 1, 0, LANGUAGE_LAST);
#ifndef VERSION_PROTO
                gFe->optionShown = -1;
#endif
                text_blocks_free();
                text_language_load(1);
                options_items_create(1);
                break;
            case 1:
                if (gSave.musicVolume > 0) {
                    gFe->soundCue = CUE_MOVE;
                    if (gSave.musicVolume <= 0x3F)
                        music_volume_set(0);
                    else
                        music_volume_set(gSave.musicVolume - 0x40);
                    volume_bar_update(&gFe->musicBar.text, gSave.musicVolume);
                }
                break;
            case 2:
                if (gSave.sfxVolume > 0) {
                    gFe->soundCue = CUE_MOVE;
                    if (gSave.sfxVolume <= 0x3F)
                        sfx_volume_set(0);
                    else
                        sfx_volume_set(gSave.sfxVolume - 0x40);
                    volume_bar_update(&gFe->sfxBar.text, gSave.sfxVolume);
                }
                break;
            }
            break;
        case 4:
            switch (gFe->optionChoice) {
            case 0:
                gFe->soundCue = CUE_MOVE;
                gLanguage = wrap_range(gLanguage + 1, 0, LANGUAGE_LAST);
#ifndef VERSION_PROTO
                gFe->optionShown = -1;
#endif
                text_blocks_free();
                text_language_load(1);
                options_items_create(1);
                break;
            case 1:
                if (gSave.musicVolume <= 0xFF) {
                    gFe->soundCue = CUE_MOVE;
                    if (gSave.musicVolume > 0xBF)
                        music_volume_set(0x100);
                    else
                        music_volume_set(gSave.musicVolume + 0x40);
                    volume_bar_update(&gFe->musicBar.text, gSave.musicVolume);
                }
                break;
            case 2:
                if (gSave.sfxVolume <= 0xFF) {
                    gFe->soundCue = CUE_MOVE;
                    if (gSave.sfxVolume > 0xBF)
                        sfx_volume_set(0x100);
                    else
                        sfx_volume_set(gSave.sfxVolume + 0x40);
                    volume_bar_update(&gFe->sfxBar.text, gSave.sfxVolume);
                }
                break;
            }
            break;
        }
        break;
    case STEP_LEAVE:
        done = fe_slide_out(30, 2);
        break;
    case STEP_BACK:
        if (fe_slide_out(30, 2))
            done = autosave_screen_update();
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gFe->step == STEP_LEAVE) {
            if (gFe->optionChoice == 3)
                fe_goto_state(67);
            else if (gFe->optionChoice == 4)
                fe_goto_state(65);
            else
                fe_goto_state(0);
        } else {
            fe_goto_state(0);
        }
        ret = 1;
    } else {
        if (gFe->optionShown != gFe->optionChoice) {
            if (gFe->optionShown != -1)
                spr_set_palette(gFe->options[gFe->optionShown].panel.sprite, 33);
            spr_set_palette(gFe->options[gFe->optionChoice].panel.sprite, 36);
            gFe->optionShown = gFe->optionChoice;
        }
        {
            s32 i;
            for (i = 0; i < 5; i++) {
#ifdef VERSION_USA
                if (i == 0)
                    i = 1;
#endif
                fe_item_draw2(&gFe->options[i]);
            }
        }
#ifndef VERSION_USA
        fe_item_draw2(&gFe->languageName);
#endif
        fe_item_draw2(&gFe->musicBar);
        fe_item_draw2(&gFe->sfxBar);
        fe_item_draw2(&gFe->playerName);
    }
    return ret;
}
