/* Main loop of the program; reset of the globals between modes */
#include "gba.h"
#include "frontend.h"
#include "link.h"

struct Scroll {
    s32 type;
    s32 mode;
    s32 moveMode;
};

extern void *gScene;
extern u32 gVblankCounter;
extern struct Scroll gScroll;
extern void *gPalFade;
extern s32 gFeLayout[4];
extern s32 gFeLayoutRecord, gUnkB564;
extern u16 gUnkB560;
extern void *gSprArray, *gOamShadow, *gSprResLoaded, *gSharedTiles, *gTextWindow;
extern s32 gSprDefaultPriority;
extern void *gUnkB5FC, *gUnkB600;
extern u8 gPauseAllowed, gWorldPaused;

extern s32 gPreviousMode;
extern u32 gCurrentMode;

extern void intro_reset(void), text_icons_init(void), hdma_reset(void), pause_init(void);
extern void main_loop_start_null(void);
extern void ghost_reset(void), hdma_init(void), save_load_or_init(void);
extern s32 hdma_active(s32 channel);
extern void hdma_stop(s32 channel);
extern void heap_check(void), mode_end_null(void), bg_free(void), heap_free_unlocked(void);
extern void text_blocks_clear(void), text_language_load(s32 mode), blend_regs_clear(void);
extern void frame_wait(void);
extern void intro_main(void), fe_main(void), race_main(void), legal_main(void);

void globals_reset(void)
{
    gScene = NULL;
    gFe = NULL;
    gPauseAllowed = 1;
    gWorldPaused = 0;
    gFrameCounter = 0;
    gVblankCounter = 0;
    gScroll.type = 0;
    gScroll.mode = 0;
    gScroll.moveMode = 0;
    gPalFade = NULL;
    gFeLayout[0] = 0;
    gFeLayout[3] = 0;
    gFeLayout[1] = 0;
    gFeLayout[2] = 0;
    gFeLayoutRecord = 0;
    gUnkB564 = 0;
    gUnkB560 = 0;
    gSprArray = NULL;
    gOamShadow = NULL;
    gSprResLoaded = NULL;
    gSharedTiles = NULL;
    gSprDefaultPriority = -1;
    gUnkB5FC = NULL;
    gUnkB600 = NULL;
    gTextWindow = NULL;
    intro_reset();
    text_icons_init();
    hdma_reset();
    pause_init();
}

/* Never returns: runs the modes one after the other */
void game_main_loop(void)
{
    main_loop_start_null();
    ghost_reset();
#ifdef VERSION_PROTO
    gCoursePage = -1;
    gNextMode = 1;              /* starts in the menus */
    gGameMode.mode = 0x20;
    gSave.loaded = 1;
    gLinkSafeDma = 0;
    hdma_init();
#else
    gNextMode = 0;
    gSave.loaded = 1;
    gCoursePage = -1;
    gPreviousMode = -1;
    gGameMode.mode = 0x20;
    gLinkSafeDma = 0;
    hdma_init();
    if (!gSave.initialised) {
        gSave.initialised = 1;
        save_load_or_init();
    }
#endif
    for (;;) {
        frame_wait();
        if (hdma_active(0))
            hdma_stop(0);
        if (hdma_active(1))
            hdma_stop(1);
        if (hdma_active(2))
            hdma_stop(2);
        heap_check();
        mode_end_null();
        bg_free();
        heap_free_unlocked();
        globals_reset();
        text_blocks_clear();
        text_language_load(gNextMode);
        blend_regs_clear();
        gCurrentMode = gNextMode;
        gNextMode = -1;
        switch (gCurrentMode) {
        case 0:
            intro_main();
            break;
        case 1:
            fe_main();
            break;
        case 2:
            gKeysHeld.noReset = 0;
            race_main();
            break;
        case 3:
            legal_main();
            break;
        }
        gPreviousMode = gCurrentMode;
    }
}
