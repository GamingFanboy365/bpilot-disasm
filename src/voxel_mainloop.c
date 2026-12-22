/* The main loop of the program; reset of the globals between modes */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_frontend.h"

extern s32 gNextMainMode;
extern s32 gPrevMainMode;
extern u32 gMainMode;
extern u8 gPauseAllowed;
extern u8 gWorldPaused;
extern u8 gLinkSafeCopy;
extern u32 gFrameCount;
extern u32 gVblankCount;
struct DebugTextHead {
    void *first;
    u8 unk4[4];
    u8 count;
};
extern struct DebugTextHead *gDebugText;
extern struct RaceState *gRaceState;
extern void *gLocalPlayerObj;
extern void *gLocalPlayerStruct;
extern void *gPlayerObjects[8];
extern s32 gCamera[3];
extern void *gPalFade;
extern s32 gObjLayoutCount[4];
extern s32 gObjLayoutRecord;
extern s32 gUnk_03000404;
extern u16 gUnk_0300017C;
extern void *gColliders;
extern void *gSprites, *gOamShadow, *gSpriteGfxList, *gSharedTiles, *gTextWindow, *gHud;
extern s32 gObjPriority;
extern void *gUnk_03000494, *gUnk_030002A4;

extern void stub_080294E4(void), stub_08002D20(void), stub_0800189C(void);
extern void heap_free_all_unlocked(void), text_blocks_clear(void), blend_regs_clear(void);
extern void globals_reset(void);
extern void text_language_load(s32 mode);
extern void frame_wait(void);
extern void hdma_init(void), hdma_reset(void), hdma_stop(s32 channel);
extern s32 hdma_active(s32 channel);
extern void text_icons_clear(void), course_points_clear(void), bsp_ram_clear(void);
extern void pause_init(void), camera_reset(void);
extern void frontend_main(void), race_main(void), legal_screen_main(void);
extern void debug_menu_main(void), debug_page_view_main(void);

/* Never returns: runs the modes one after the other */
void game_loop(void)
{
    stub_080294E4();
    gNextMainMode = 2;          /* starts with the legal text */
    gPrevMainMode = -1;
    gGameMode.mode = 0x20;
    gSaveData.loaded = 1;
    gLinkSafeCopy = 0;
    hdma_init();
    for (;;) {
        frame_wait();
        if (hdma_active(0))
            hdma_stop(0);
        if (hdma_active(1))
            hdma_stop(1);
        stub_08002D20();
        stub_0800189C();
        bg_free();
        heap_free_all_unlocked();
        globals_reset();
        text_blocks_clear();
        text_language_load(gNextMainMode);
        blend_regs_clear();
        gMainMode = gNextMainMode;
        gNextMainMode = -1;
        switch (gMainMode) {
        case 0:
            frontend_main();
            break;
        case 1:
            race_main();
            break;
        case 2:
            legal_screen_main();
            break;
        case 3:
            debug_menu_main();
            break;
        case 4:
            debug_page_view_main();
            break;
        }
        gPrevMainMode = gMainMode;
    }
}

void globals_reset(void)
{
    s32 i;

    gRaceState = NULL;
    gMenuState = NULL;
    gPauseAllowed = 1;
    gWorldPaused = 0;
    gFrameCount = 0;
    gVblankCount = 0;
    gDebugText->first = NULL;
    gDebugText->count = 0;
    gLocalPlayerObj = NULL;
    gLocalPlayerStruct = NULL;
    for (i = 0; (u32)i < 8; i++)
        gPlayerObjects[i] = NULL;
    gCamera[0] = 0;
    gCamera[1] = 0;
    gCamera[2] = 0;
    gPalFade = NULL;
    gObjLayoutCount[0] = 0;
    gObjLayoutCount[3] = 0;
    gObjLayoutCount[1] = 0;
    gObjLayoutCount[2] = 0;
    gObjLayoutRecord = 0;
    gUnk_03000404 = 0;
    gUnk_0300017C = 0;
    gColliders = NULL;
    gSprites = NULL;
    gOamShadow = NULL;
    gSpriteGfxList = NULL;
    gSharedTiles = NULL;
    gObjPriority = -1;
    gUnk_03000494 = NULL;
    gUnk_030002A4 = NULL;
    gTextWindow = NULL;
    gHud = NULL;
    text_icons_clear();
    course_points_clear();
    hdma_reset();
    bsp_ram_clear();
    pause_init();
    camera_reset();
}

#endif
