/* The front end: its loop, one frame of it, the keys as menu actions, scrolling backgrounds */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_system.h"
#include "voxel_frontend.h"

#define LINK_PLAYERS 4
/* Each player's keys while the link is on */
struct LinkKeys {
    u16 held;
    u16 pressed;
    u8 unk4[0x1A];
    u16 playerHeld[LINK_PLAYERS];
    u16 playerPressed[LINK_PLAYERS];
    u16 anyHeld;
    u16 anyPressed;
};
#define gLinkKeys (*(struct LinkKeys *)&gJoyHeld)

extern s32 gNextMainMode;
extern vu16 gVblanksSinceFrame;
extern u16 gTextWavePhase;
extern void *gCubeWipe;
extern const s32 gCharSelectSounds[];

extern void link_init(void);
extern u32 link_player_count(void), link_my_id(void), link_get_errors(void);
extern void link_reset_sync(void), link_keys_exchange(u32 count);
extern void save_load_or_init(void);
extern void sprite_system_reset(void), sprite_system_init(s32 count);
extern void debug_text_init(void), debug_text_draw(void);
extern void obj_system_init(void), obj_update_all(void), obj_draw_all(void), obj_destroy_all(void);
extern void fe_init(void), frontend_update(void), fe_vblank_intr(void), vblank_handler(void);
extern void text_icons_init(void), text_icons_update(void), wipe_init(void);
extern void frame_wait(void), pal_bg_upload(void), pal_obj_upload(void), bg_update(void);
extern void oam_commit_cpu(void), oam_dma_commit(void), oam_shadow_flush(void);
extern void stub_joypad_update(void), camera2d_update(void), sprite_draw_all(void);
extern void brightness_update(void *fade);
extern void fe_slide_setup(s32 time, s32 x, s32 y);
extern s32 fe_bg_crossfade_update(void);
extern void fe_cube_wipe_draw(void);
extern void fe_bg_scroll_wrap(void);
extern void menu_read_input(s32 player, s32 linked);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);

void frontend_main(void)
{
    link_init();
    gMenuState = heap_alloc(sizeof(struct Fe), 8);
    if (!gSaveData.initialised) {
        gSaveData.initialised = 1;
        save_load_or_init();
    }
    sprite_system_reset();
    sprite_system_init(64);
    debug_text_init();
    obj_system_init();
    fe_init();
    text_icons_init();
    wipe_init();
    gVblanksSinceFrame = 0;
    irq_set_handler(0, fe_vblank_intr);
    while (gNextMainMode == -1) {
        pal_obj_set_brightness(0x100);
        frame_wait();
        gTextWavePhase = gVblanksSinceFrame;
        gVblanksSinceFrame = 0;
        pal_bg_upload();
        pal_obj_upload();
        bg_update();
        if (gLinkSafeCopy)
            oam_commit_cpu();
        else
            oam_dma_commit();
        if (gMenuState->bgFade)
            fe_bg_blend_apply();
        if (gMenuState->wipeActive) {
            s32 pos = gMenuState->wipePos;

            if (pos < 0x10000) {
                if (pos < 0)
                    REG16(0x04000040) = 0xFF;
                else
                    REG16(0x04000040) = pos | 0xFF;
            }
        }
        stub_joypad_update();
        if (gLinkActive && link_player_count())
            link_keys_exchange(link_player_count());
        if (gJoyHeld.pressed & 0x200)
            gNextMainMode = 3;
        frontend_update();
        obj_update_all();
        camera2d_update();
        obj_draw_all();
        text_icons_update();
        sprite_draw_all();
        debug_text_draw();
        oam_shadow_flush();
        brightness_update(gMenuState);
    }
    frame_wait();
    pal_bg_upload();
    pal_obj_upload();
    obj_destroy_all();
    irq_set_handler(0, vblank_handler);
}

void fe_init(void)
{
    s32 i, j;

    gMenuState->nextState = gGameMode.state;
    gMenuState->unk18 = 0;
    gMenuState->phase = 0;
    gMenuState->phaseNew = 1;
    fe_slide_setup(30, 8, 8);
    gMenuState->actionWait[0] = 0;
    gMenuState->actionWait[1] = 0;
    gMenuState->actionWait[2] = 0;
    gMenuState->actionWait[3] = 0;
    gMenuState->ready = 0;
    for (i = 0; i < 4; i++) {
        gMenuState->scroll[i].x = 0;
        gMenuState->scroll[i].y = 0;
    }
    gMenuState->bgFade = 0;
    gMenuState->brightness = 0x100;
    gMenuState->soundCue = 0;
    gMenuState->cueHandle = -1;
    gMenuState->wipeOpen = 0;
    gMenuState->wipeStarted = 0;
    gMenuState->titleRow = 0;
    gMenuState->cupOpponentShown = 1;
    gMenuState->speechBox = 0;
    gMenuState->speechFrame = 0;
    gMenuState->autosaveStep = 0;
    gMenuState->returnState = -1;
    for (j = 0; j < 4; j++)
        gMenuState->action[j] = 0;
    for (j = 0; j < 9; j++)
        gMenuState->rosetteOn[j] = 1;
    for (j = 0; j < 10; j++)
        gMenuState->trophyOn[j] = 1;
    gMenuState->windows[1] = NULL;
    gMenuState->windows[0] = NULL;
    if (sprite_gfx_is_compressed(0x7E) && !sprite_gfx_is_loaded(0x7E))
        sprite_gfx_load(0x7E);
    if (sprite_gfx_is_compressed(0x7F) && !sprite_gfx_is_loaded(0x7F))
        sprite_gfx_load(0x7F);
    if (sprite_gfx_is_compressed(0x89) && !sprite_gfx_is_loaded(0x89))
        sprite_gfx_load(0x89);
}

/* Turns the keys of a player into a menu action; held directions repeat */
void menu_read_input(s32 player, s32 linked)
{
    u32 pressed, held;

    if (linked) {
        pressed = gLinkKeys.playerPressed[player];
        held = gLinkKeys.playerHeld[player];
    } else {
        pressed = gJoyHeld.pressed;
        held = gJoyHeld.held;
    }
    gMenuState->heldSide = 0;
    if (gMenuState->ready == 0) {
        gMenuState->action[player] = 0;
        return;
    }
    if (gMenuState->actionWait[player])
        gMenuState->actionWait[player]--;
    if (!(held & 0x3FF))
        gMenuState->repeat = 12;
    if (pressed & 1) {
        gMenuState->action[player] = 5;
    } else if (pressed & 8) {
        gMenuState->action[player] = 6;
    } else if (pressed & 4) {
        gMenuState->action[player] = 8;
    } else if (pressed & 2) {
        gMenuState->action[player] = 7;
    } else if ((pressed & 0x40) || (gMenuState->actionWait[player] == 0 && (held & 0x40))) {
        gMenuState->action[player] = 1;
        gMenuState->actionWait[player] = gMenuState->repeat;
    } else if ((pressed & 0x80) || (gMenuState->actionWait[player] == 0 && (held & 0x80))) {
        gMenuState->action[player] = 2;
        gMenuState->actionWait[player] = gMenuState->repeat;
    } else if ((pressed & 0x20) || (gMenuState->actionWait[player] == 0 && (held & 0x20))) {
        gMenuState->action[player] = 3;
        gMenuState->actionWait[player] = gMenuState->repeat;
        gMenuState->heldSide = held & 0x20;
    } else if ((pressed & 0x10) || (gMenuState->actionWait[player] == 0 && (held & 0x10))) {
        gMenuState->action[player] = 4;
        gMenuState->actionWait[player] = gMenuState->repeat;
        gMenuState->heldSide = held & 0x10;
    } else {
        gMenuState->action[player] = 0;
    }
}

/* One frame: opens and closes the pages, runs the current one, plays its sound */
void frontend_update(void)
{
    u32 phase = gMenuState->phase;
    s32 done;

    fe_bg_crossfade_update();
    if (gMenuState->phaseNew) {
        gMenuState->phaseNew = 0;
        switch (gMenuState->phase) {
        case 0:
            if (gLinkActive) {
                gGameMode.myLinkId = link_my_id();
                gGameMode.playerCount = link_player_count();
                if (link_get_errors())
                    gMenuState->nextState = 0x36;
                else
                    link_reset_sync();
            } else {
                gGameMode.myLinkId = 0;
                gGameMode.playerCount = 1;
            }
            gMenuState->slideTimer = 30;
            gMenuState->ready = 0;
            gMenuState->repeat = 12;
            gMenuState->titleShown = 0;
            gMenuState->footerShown = 0;
            REG16(0x04000000) &= ~0x2000;
            gGameMode.state = gMenuState->nextState;
            gMenuState->step = 0;
            break;
        case 1:
            break;
        case 2:
            gMenuState->titleShown = 0;
            gMenuState->footerShown = 0;
            gMenuState->slideTimer = 0;
            gMenuState->ready = 0;
            break;
        }
    }
    switch (gMenuState->phase) {
    case 0:
        if (fe_slide_in())
            gMenuState->phase = 1;
    case 1:
        if (gLinkActive && link_player_count()) {
            s32 i;

            for (i = 0; i < link_player_count(); i++)
                menu_read_input(i, 1);
        } else {
            menu_read_input(0, 0);
        }
        done = 0;
        if (gLinkActive && link_player_count() && link_get_errors() && gGameMode.state != 0x36) {
            gMenuState->nextState = 0x36;
            done = 1;
        }
        if (!done)
            done = gMenuStates[gGameMode.state].update();
        if (gMenuState->titleShown)
            fe_item_draw2(&gMenuState->title);
        if (gMenuState->footerShown)
            fe_item_draw2(&gMenuState->footer);
        if (done)
            gMenuState->phase = 2;
        break;
    case 2:
        if (fe_slide_out(0, 1))
            gMenuState->phase = 0;
        break;
    }
    switch (gMenuState->soundCue) {
    case 0:
        break;
    case 1:
        gMenuState->cueHandle = snd_play(3, 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    case 2:
    case 3:
        gMenuState->cueHandle = snd_play(12, 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    case 4:
        gMenuState->cueHandle = snd_play(2, 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    case 5:
        gMenuState->cueHandle = snd_play(6, 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    case 6:
        gMenuState->cueHandle = snd_play(9, 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    case 7:
        gMenuState->cueHandle = snd_play(10, 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    case 8:
        gMenuState->cueHandle = snd_play(gCharSelectSounds[gGameMode.chosenChars[gGameMode.myLinkId]], 0xC8, 0x10000);
        gMenuState->soundCue = 0;
        break;
    }
    if (phase != gMenuState->phase)
        gMenuState->phaseNew = 1;
    if (gCubeWipe)
        fe_cube_wipe_draw();
}

void fe_bg_scroll_update(void)
{
    s32 i;

    if (gMenuState->bgFade == 0 || gMenuState->bgFade == 8) {
        switch (gGameMode.state) {
        case 0:
        case 1:
        case 2:
        case 10:
        case 14:
        case 17:
        case 18:
        case 19:
        case 22:
        case 23:
        case 27:
        case 53:
        case 54:
        case 55:
        case 56:
        case 58:
            gMenuState->scroll[1].x += 0x80;
            break;
        case 7:
            gMenuState->scroll[1].x += 0x80;
            gMenuState->scroll[0].y += 0x20;
            fe_bg_scroll_wrap();
            break;
        case 3:
        case 4:
        case 5:
        case 29:
        case 30:
        case 32:
        case 33:
        case 37:
        case 38:
        case 39:
        case 42:
        case 43:
        case 45:
        case 46:
        case 47:
        case 50:
            gMenuState->scroll[1].x += 0x80;
            gMenuState->scroll[0].y -= 0x20;
            fe_bg_scroll_wrap();
            break;
        }
    }
    for (i = 0; i < 4; i++) {
        gBgSystem->layers[i].x = gMenuState->scroll[i].x;
        gBgSystem->layers[i].y = gMenuState->scroll[i].y;
    }
}

#endif
