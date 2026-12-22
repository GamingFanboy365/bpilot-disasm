/* The pause menu of the earlier race loop (nothing calls it) */
#include "fe_big.h"
#include "scene.h"

struct PauseItem {
    s8 text;
    s32 textX;
    s32 textY;
    s8 panel;
    s32 panelX;
    s32 panelY;
};

struct PauseMenu {
    s8 title;
    s32 titleX;
    s32 titleY;
    s8 titlePanel;
    s32 titlePanelX;
    s32 titlePanelY;
    struct PauseItem items[3];  /* 0x18 */
    u8 choice;                  /* 0x60 */
    u8 count;
};

extern struct PauseMenu *gPauseMenu;
extern const s32 gPauseOptionTexts[];
extern vu16 gKeysHeld[];

extern s32 pause_option_map(s32 option) PURE;
extern void pause_highlight(void);
extern void pause_quit_state_set(void);

void pause_menu_update(void)
{
    s32 i;

    if (gPauseMenu->title == -1) {
        gPauseMenu->title = text_sprite_create(12, 0x1003);
        gPauseMenu->titleX = 120 - gTextWidth / 2;
        gPauseMenu->titleY = 72 - gTextHeight / 2;
    }
    if (gPauseMenu->title != -1) {
        text_sprite_wave_on(gPauseMenu->title);
        spr_set_pos(gPauseMenu->title, gPauseMenu->titleX, gPauseMenu->titleY, 0);
    }
    for (i = 0; i < gPauseMenu->count; i++) {
        struct PauseItem *item = &gPauseMenu->items[i];

        if (item->text == -1) {
            if (spr_res_is_compressed(SPRITE_ID(35)) && !spr_res_is_loaded(SPRITE_ID(35)))
                spr_res_load(SPRITE_ID(35));
            spr_res_set_shared(SPRITE_ID(35));
            item->panel = spr_create(SPRITE_ID(35));
            spr_set_layer(item->panel, 1, 0);
            item->panelX = 120;
            item->panelY = i * 12 + 100;
            item->text = text_sprite_create(gPauseOptionTexts[pause_option_map(i)], 0x1001);
            spr_set_layer(item->text, 1, 0);
            item->textX = item->panelX - (gTextWidth >> 1);
            item->textY = item->panelY - 8;
            if (i == gPauseMenu->count - 1)
                pause_highlight();
        }
        if (item->text != -1) {
            if (i == gPauseMenu->choice)
                text_sprite_wave_on(item->text);
            spr_set_pos(item->text, item->textX, item->textY, 0);
            spr_set_pos(item->panel, item->panelX, item->panelY, 0);
        }
    }
    /* L wins the race, R loses it */
    if (gKeysHeld[1] & 0x300) {
        if (gKeysHeld[1] & 0x200) {
            gGameMode.feReturn = 1;
            if (gGameMode.mode == 8)
                gGameMode.jiggyPages = 6;
        } else {
            gGameMode.feReturn = 2;
        }
        gScene->paused = 0;
        gScene->exit = 1;
        scene_set_state(5);
    }
    for (i = 0; i < gScene->inputCount[gScene->player]; i++) {
        if ((gScene->keysPressed[gScene->player][i] >> 6) & 1) {
            if (gPauseMenu->choice > 0) {
                gPauseMenu->choice--;
                pause_highlight();
            }
        }
        if ((gScene->keysPressed[gScene->player][i] >> 7) & 1) {
            if (gPauseMenu->choice < gPauseMenu->count - 1) {
                gPauseMenu->choice++;
                pause_highlight();
            }
        }
        if (gScene->keysPressed[gScene->player][i] & 9) {
            switch (pause_option_map(gPauseMenu->choice)) {
            case 0:
                gScene->paused ^= 1;
                break;
            case 1:
                gScene->paused ^= 1;
                gScene->exit = 2;
                gCoursePage = gCurrentPage;
                scene_set_state(5);
                break;
            case 2:
                gScene->paused ^= 1;
                gScene->exit = 1;
                scene_set_state(5);
                pause_quit_state_set();
                gGameMode.feReturn = 3;
                break;
            }
        }
    }
}
