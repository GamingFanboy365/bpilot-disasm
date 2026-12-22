/* The pause menu of the earlier race loop */
#include "frontend.h"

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
extern s32 gPauseStoppedFx;
extern const s32 gPauseOptionsJiggy[3];
extern const s32 gPauseOptionsTimeTrial[3];
extern const s32 gPauseOptionsNoRetry[2];

extern void audio_halt_fx(s32 handle);

/* The meaning of a row of the menu; -1 where there is no such menu */
s32 pause_option_map(s32 row)
{
    switch (gGameMode.mode) {
    case 1:
    case 2:
    case 0x10:
        return gPauseOptionsNoRetry[row];
    case 8:
        return gPauseOptionsJiggy[row];
    case 4:
        return gPauseOptionsTimeTrial[row];
    }
    return -1;
}

void pause_open(void)
{
    s32 i;

    gPauseMenu = mem_alloc(sizeof(struct PauseMenu), 8);
    if (gPauseStoppedFx != -1) {
        audio_halt_fx(gPauseStoppedFx);
        gPauseStoppedFx = -1;
    }
    gPauseMenu->title = -1;
    gPauseMenu->titlePanel = -1;
    for (i = 0; i < 3; i++) {
        gPauseMenu->items[i].text = -1;
        gPauseMenu->items[i].panel = -1;
    }
    switch (gGameMode.mode) {
    case 1:
    case 2:
    case 0x10:
        gPauseMenu->count = 2;
        break;
    case 4:
        gPauseMenu->count = 3;
        break;
    case 8:
        gPauseMenu->count = 3;
        break;
    }
    gPauseMenu->choice = 0;
}
