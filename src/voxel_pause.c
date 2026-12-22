/* The pause menu of a race; times of the race, volume of the music */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_race.h"

struct PauseItem {
    s8 text;
    s32 textX;
    s32 textY;
    s8 panel;
    s32 panelX;
    s32 panelY;
};

struct PauseMenu {
    struct PauseItem title;
    struct PauseItem items[3];  /* 0x18 */
    u8 choice;                  /* 0x60 */
    u8 count;
};

struct Save {
    u8 unk0[0x28];
    s16 musicVolume;
};

#define MAX_TIME 35999          /* 9:59.96 */
#define KEY_A 1
#define KEY_START 8
#define KEY_UP 0x40
#define KEY_DOWN 0x80
#define KEY_R 0x100
#define KEY_L 0x200
#define PAUSE_CONTINUE 0
#define PAUSE_RETRY 1
#define PAUSE_QUIT 2

extern struct RaceMode gGameMode;
extern struct Save gSaveData;
extern s32 gMusicTune;
extern s32 gMusicTuneNext;
extern struct PauseMenu *gPauseMenu;
extern u8 gPauseAllowed;
extern u8 gPauseMenuOpen;
extern s32 gPauseDelay;
extern s32 gPauseStoppedFx;
extern u8 gLinkVblankResult;
extern s16 gRaceLevel;
extern s16 gSelectedLevel;
extern s16 gTextWidth;
extern s16 gTextHeight;
extern const s32 gPauseOptionsGp[2];
extern const s32 gPauseOptionsTimeTrial[3];
extern const s32 gPauseOptionsJiggy[3];
extern const s32 gPauseTexts[3];

extern s16 text_create_by_id(s32 text, s32 flags);
extern void text_sprite_wave_on(s16 sprite);
extern void text_sprite_wave_off(s16 sprite);
extern s32 sprite_create(s16 resource);
extern void sprite_set_palette(s32 sprite, s32 palette);
extern void sprite_set_layer(s32 sprite, s32 layer, s32 a2);
extern void sprite_draw_at(s32 sprite, s32 x, s32 y, u32 flags);
extern void sprite_free_byte(s8 *id);
extern s32 sprite_gfx_is_compressed(s32 resource);
extern s32 sprite_gfx_is_loaded(s32 resource);
extern void sprite_gfx_load(s32 resource);
extern void sprite_res_set_shared(s32 resource);
extern void audio_halt_fx(s32 handle);
extern void audio_release_fx(s32 handle);
extern void obj_hide_world(void);
extern void voxel_set_grey(s32 on);
extern void hud_hide(void);
extern void hud_show(void);
extern void player_mark_finished(void);
extern void pause_quit_state_set(void);
extern void race_set_state(s32 state);
void pause_menu_open(void);
void pause_menu_update(void);
void pause_close(void);

void race_times_clear(void)
{
    struct RaceMode *mode = &gGameMode;
    s32 i;

    mode->raceTime = 0;
    mode->lapTime = 0;
    for (i = 0; i < mode->lapCount; i++)
        mode->lapTimes[i] = 0;
}

void race_timers_add(void)
{
    gGameMode.raceTime += 4;
    if (gGameMode.raceTime > MAX_TIME)
        gGameMode.raceTime = MAX_TIME;
    gGameMode.lapTime += 4;
    if (gGameMode.lapTime > MAX_TIME)
        gGameMode.lapTime = MAX_TIME;
}

/* Tunes 0, 2, 4, 6-8 play with the volume of the options */
s32 music_volume_calc(void)
{
    s32 tune = gMusicTuneNext;
    s32 volume;

    if (tune == -1)
        tune = gMusicTune;
    volume = -1;
    switch (tune) {
    case -1:
        volume = 0;
        break;
    case 0:
    case 2:
    case 4:
    case 6:
    case 7:
    case 8:
        volume = 127;
        break;
    }
    volume = volume * gSaveData.musicVolume >> 8;
    return volume;
}

void pause_delay_clear(void)
{
    gPauseDelay = 0;
}

void pause_toggle(void)
{
    if (!gPauseAllowed) {
        gRaceState->pauseRequest = 0;
    } else if (gRaceState->pauseRequest) {
        gRaceState->paused ^= 1;
        gRaceState->pauseRequest = 0;
    }
}

/* The meaning of a row of the menu; -1 where there is no such menu */
s32 pause_option_map(s32 row)
{
    switch (gGameMode.mode) {
    case 1:
    case 2:
    case 0x10:
        return gPauseOptionsGp[row];
    case 4:
        return gPauseOptionsTimeTrial[row];
    case 8:
        return gPauseOptionsJiggy[row];
    }
    return -1;
}

void pause_update(void)
{
    pause_toggle();
    if (gRaceState->paused) {
        if (!gPauseMenuOpen) {
            pause_delay_clear();
            if (gPauseDelay == 0)
                pause_menu_open();
        } else if (gPauseDelay == 0) {
            pause_menu_update();
        }
    }
    if (!gRaceState->paused && gPauseMenuOpen && gPauseDelay == 0)
        pause_close();
    gPauseMenuOpen = gRaceState->paused;
    gPauseAllowed = 1;
    gWorldPaused = 0;
    if (gRaceState->paused || gLinkVblankResult)
        gWorldPaused = 1;
}

void pause_menu_open(void)
{
    s32 i;

    gPauseMenu = heap_alloc(sizeof(struct PauseMenu), MEM_CLEAR);
    if (gPauseStoppedFx != -1) {
        audio_halt_fx(gPauseStoppedFx);
        gPauseStoppedFx = -1;
    }
    gPauseMenu->title.text = -1;
    gPauseMenu->title.panel = -1;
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
    obj_hide_world();
    voxel_set_grey(1);
    hud_hide();
}

void pause_highlight(void)
{
    struct PauseItem *item;
    s32 i;

    for (i = 0; i < gPauseMenu->count; i++) {
        item = &gPauseMenu->items[i];
        if (i == gPauseMenu->choice) {
            sprite_set_palette(item->panel, 0x25);
        } else {
            sprite_set_palette(item->panel, 0x22);
            text_sprite_wave_off(item->text);
        }
    }
}

void pause_menu_update(void)
{
    struct PauseItem *item;
    s32 i;

    if (gPauseMenu->title.text == -1) {
        gPauseMenu->title.text = text_create_by_id(12, 0x1004);
        gPauseMenu->title.textX = 120 - gTextWidth / 2;
        gPauseMenu->title.textY = 72 - gTextHeight / 2;
    }
    if (gPauseMenu->title.text != -1) {
        text_sprite_wave_on(gPauseMenu->title.text);
        sprite_draw_at(gPauseMenu->title.text, gPauseMenu->title.textX, gPauseMenu->title.textY, 0);
    }
    for (i = 0; i < gPauseMenu->count; i++) {
        item = &gPauseMenu->items[i];
        if (item->text == -1) {
            if (sprite_gfx_is_compressed(0x56) && !sprite_gfx_is_loaded(0x56))
                sprite_gfx_load(0x56);
            sprite_res_set_shared(0x56);
            item->panel = sprite_create(0x56);
            sprite_set_layer(item->panel, 1, 0);
            item->panelX = 120;
            item->panelY = 100 + i * 12;
            item->text = text_create_by_id(gPauseTexts[pause_option_map(i)], 0x1002);
            sprite_set_layer(item->text, 1, 0);
            item->textX = item->panelX - (gTextWidth >> 1);
            item->textY = item->panelY - 8;
            if (i == gPauseMenu->count - 1)
                pause_highlight();
        }
        if (item->text != -1) {
            if (i == gPauseMenu->choice)
                text_sprite_wave_on(item->text);
            sprite_draw_at(item->text, item->textX, item->textY, 0);
            sprite_draw_at(item->panel, item->panelX, item->panelY, 0);
        }
    }
    if (gJoyHeld.pressed & (KEY_L | KEY_R)) {
        /* left in from the development: L counts as won, R as lost */
        if (gJoyHeld.pressed & KEY_L) {
            gGameMode.feReturn = 1;
            if (gGameMode.mode == 8)
                gGameMode.jiggyResult = 6;
        } else {
            gGameMode.feReturn = 2;
        }
        if (gGameMode.mode != 2)
            player_mark_finished();
        gRaceState->paused = 0;
        gRaceState->nextMode = 0;
        race_set_state(5);
    }
    for (i = 0; i < gRaceState->inputCount[gRaceState->player]; i++) {
        if (gRaceState->keysPressed[gRaceState->player][i] & KEY_UP) {
            if (gPauseMenu->choice != 0) {
                gPauseMenu->choice--;
                pause_highlight();
            }
        }
        if (gRaceState->keysPressed[gRaceState->player][i] & KEY_DOWN) {
            if (gPauseMenu->choice < gPauseMenu->count - 1) {
                gPauseMenu->choice++;
                pause_highlight();
            }
        }
        if (gRaceState->keysPressed[gRaceState->player][i] & (KEY_A | KEY_START)) {
            switch (pause_option_map(gPauseMenu->choice)) {
            case PAUSE_CONTINUE:
                gRaceState->paused ^= 1;
                break;
            case PAUSE_RETRY:
                gRaceState->paused ^= 1;
                gRaceState->nextMode = 1;
                gSelectedLevel = gRaceLevel;
                race_set_state(5);
                break;
            case PAUSE_QUIT:
                gRaceState->paused ^= 1;
                gRaceState->nextMode = 0;
                race_set_state(5);
                pause_quit_state_set();
                gGameMode.feReturn = 3;
                break;
            }
        }
    }
}

void pause_close(void)
{
    s32 i;

    sprite_free_byte(&gPauseMenu->title.text);
    sprite_free_byte(&gPauseMenu->title.panel);
    for (i = 0; i < 3; i++) {
        sprite_free_byte(&gPauseMenu->items[i].text);
        sprite_free_byte(&gPauseMenu->items[i].panel);
    }
    heap_free(gPauseMenu);
    gPauseMenu = NULL;
    audio_release_fx(gPauseStoppedFx);
    voxel_set_grey(0);
    hud_show();
}

/* BG2X */
void credits_bg2_toggle(void)
{
    if (gGameMode.creditsBg2Shift)
        REG32(0x04000028) = -0xF000;
    else
        REG32(0x04000028) = 0;
}
#endif
