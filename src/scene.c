/* The earlier race loop and its pause menu (scene_main_old has no caller) */
#include "frontend.h"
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
extern u8 gPauseAllowed;
extern u8 gWorldPaused;
extern u8 gPauseMenuOpen;
extern s32 gPauseDelay;
extern s32 gPauseStoppedFx;
#ifdef VERSION_PROTO
extern u8 gLinkVblankResult;
#else
extern vu8 gLinkVblankResult;
#endif
extern vu16 gVblanksSinceFrame;
extern u16 gFrameDelta;
extern s32 gAudioPendingSong;
extern s32 gAudioSong;

extern void audio_release_fx(s32 handle);
extern void hdma_vblank(void);
extern void oam_commit_cpu(void);
extern void oam_dma_commit(void);
extern void pal_bg_upload(void);
extern void pal_obj_upload(void);
extern void spr_blink_update(void);
extern void vblank_intr(void);
extern void pal_nofade_clear(s32 palette);
extern void pal_nofade_set_all(void);
extern void text_blocks_free(void);
extern void text_block_load(s32 first, s32 a1);
extern void text_icon_create(void);
extern void pause_open(void);
extern const s32 gPauseOptionTexts[];
extern vu16 gKeysHeld[];
extern s32 pause_option_map(s32 option);
void pause_menu_update(void);

void scene_set_state(s32 state)
{
    gScene->previousState = gScene->state;
    gScene->state = state;
    gScene->timer = 0;
}

void scene_alloc(void)
{
    s32 i, j;

    gScene = mem_alloc(sizeof(struct Scene), 8);
    gScene->wipe = 0;
    gGameMode.feReturn = 0;
    if (gLinkMode)
        gScene->inputDelay = 10;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 10; j++) {
            gScene->keysPressed[i][j] = -1;
            gScene->keysHeld[i][j] = -1;
        }
        gScene->inputCount[i] = 1;
    }
    gScene->player = 0;
    scene_set_state(1);
}

s32 page_is_champion_stage(s32 page)
{
    if (page >= 0x3F && page <= 0x46)
        return 1;
    return 0;
}

void race_times_clear(void)
{
    struct GameMode *game = &gGameMode;
    s32 i;

    game->raceTime = 0;
    game->raceTime2 = 0;
    for (i = 0; i < game->lapCount; i++)
        game->lapTimes[i] = 0;
}

void scene_change_state(s32 state)
{
    if (gScene->state != state) {
        gScene->previousState = gScene->state;
        gScene->state = state;
        gScene->timer = 0;
    }
}

void scene_vblank_upload(void)
{
    gFrameDelta = gVblanksSinceFrame;
    gVblanksSinceFrame = 0;
    pal_bg_upload();
    pal_obj_upload();
    if (gLinkSafeDma)
        oam_commit_cpu();
    else
        oam_dma_commit();
    spr_blink_update();
}

void scene_vblank(void)
{
    u8 wipe;

    vblank_intr();
    if (gScene->blinkDone)
        gScene->blinkDone = 0;
    else
        spr_blink_update();
    wipe = gScene->wipe;
    if (wipe != 0) {
        if (wipe == 1) {
            if (wipe_update())
                gScene->wipe = 0;
        }
    }
    hdma_vblank();
}

/* Counts up to 9:59.98 */
void race_times_advance(void)
{
    if ((gGameMode.raceTime += 4) > 0x8C9F)
        gGameMode.raceTime = 0x8C9F;
    if ((gGameMode.raceTime2 += 4) > 0x8C9F)
        gGameMode.raceTime2 = 0x8C9F;
}

s32 music_volume_calc(void)
{
    s32 volume;

    if (gAudioPendingSong == -1 && gAudioSong == -1)
        volume = 0;
    else
        volume = 0x7F;
    return volume * gSave.musicVolume >> 8;
}

void pause_init(void)
{
    gPauseMenu = NULL;
    gWorldPaused = 0;
    gPauseMenuOpen = 0;
    gPauseAllowed = 0;
    gPauseStoppedFx = -1;
}

void pause_counter_clear(void)
{
    gPauseDelay = 0;
}

void pause_toggle(void)
{
    if (!gPauseAllowed) {
        gScene->pausePressed = 0;
    } else if (gScene->pausePressed) {
        gScene->paused ^= 1;
        gScene->pausePressed = 0;
    }
}

/* Colours the panels and makes the chosen text wave */
void pause_highlight(void)
{
    s32 i;

    for (i = 0; i < gPauseMenu->count; i++) {
        struct PauseItem *item = &gPauseMenu->items[i];

        if (i == gPauseMenu->choice) {
            spr_set_palette(item->panel, 0x24);
        } else {
            spr_set_palette(item->panel, 0x21);
            text_sprite_wave_off(item->text);
        }
    }
}

void pause_close(void)
{
    s32 i;

    spr_free_byte(&gPauseMenu->title);
    spr_free_byte(&gPauseMenu->titlePanel);
    for (i = 0; i < 3; i++) {
        spr_free_byte(&gPauseMenu->items[i].text);
        spr_free_byte(&gPauseMenu->items[i].panel);
    }
    mem_free(gPauseMenu);
    gPauseMenu = NULL;
    audio_release_fx(gPauseStoppedFx);
}

void pause_update(void)
{
    pause_toggle();
    if (gScene->paused) {
        if (!gPauseMenuOpen) {
            pause_counter_clear();
            if (gPauseDelay == 0)
                pause_open();
        } else if (gPauseDelay == 0) {
            pause_menu_update();
        }
    }
    if (!gScene->paused && gPauseMenuOpen && gPauseDelay == 0)
        pause_close();
    gPauseMenuOpen = gScene->paused;
    gPauseAllowed = 1;
    gWorldPaused = 0;
    if (gScene->paused || gLinkVblankResult)
        gWorldPaused = 1;
}

/* BG2X */
void credits_bg2_shift(void)
{
    s32 x = gGameMode.creditsShift;

    if (x)
        x = -0xF000;
    REG32(0x04000028) = x;
}

void credits_end(void)
{
    gScene->exit = 1;
    gScene->flags &= ~0x10;
    gScene->brightness = 0x100;
    pause_quit_state_set();
    scene_set_state(5);
}

void credits_script_init(void)
{
    REG16(0x04000020) = 0x200;
    text_block_load(10000, 0);
    text_icon_create();
    pal_nofade_set_all();
    pal_nofade_clear(11);
    gGameMode.creditsSprite = -1;
    gGameMode.creditsFade = 0;
    gGameMode.creditsTimer = 0;
    if (gGameMode.creditsShiftChange) {
        gGameMode.creditsShift ^= 1;
        gGameMode.creditsShiftChange = 0;
        credits_bg2_shift();
    }
}
