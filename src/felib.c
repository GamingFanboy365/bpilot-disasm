/* Helpers of the front end: menu items, slides, keys, volume */
#include "gba.h"
#include "frontend.h"
#include "link.h"

#define KEY(keys, bit) ((keys) >> (bit) & 1)
#define ACTION_WAIT(fe, player) ((&(fe)->unkFC)[player])

extern void fe_item_draw(struct FeItem *item);
extern void hdma_vblank(void);
extern void pal_bg_upload(void);
extern void vblank_intr(void);
extern void audio_set_fx_vol(s32 volume);
extern s32 music_volume_calc(s32 volume);
extern void music_set_volume(s32 volume);
extern s32 music_play_if_new(s32 song);

void fe_item_draw2(struct FeButton *button)
{
    fe_item_draw(&button->text);
    fe_item_draw(&button->panel);
}

void fe_item_draw3(struct FeResultRow *row)
{
    fe_item_draw(&row->name);
    fe_item_draw(&row->panel);
    fe_item_draw(&row->icon);
}

s32 panel_sprite_width(s32 res)
{
    if (res >= SPRITE_ID(0x20) && res <= SPRITE_ID(0x2D))
        return (res - SPRITE_ID(0x1E)) * 16;
    return 0;
}

void fe_vblank_intr(void)
{
#ifdef VERSION_PROTO
    pal_bg_upload();
#endif
    hdma_vblank();
    vblank_intr();
}

void fe_slide_setup(s32 time, s32 x, s32 y)
{
    gFe->slideTimer = time;
    gFe->slideX = x;
    gFe->slideY = y;
    gFe->unk348[0] = 0;
}

/* Class of the mode that is being chosen */
u32 fe_get_mode_class(void)
{
    if (gLinkMode) {
        switch (gGameMode.gameType) {
        case 0:
        case 1:
            return gGameMode.gpClass;
        case 2:
            return gGameMode.timeTrialClass;
        case 3:
            return 0;
        }
    } else {
        switch (gGameMode.gameType) {
        case 0:
        case 1:
            return gGameMode.gpClass;
        case 2:
            return gGameMode.timeTrialClass;
        case 3:
            return gGameMode.jiggyClass;
        case 4:
        case 5:
            return 0;
        }
    }
    return 0;
}

void sfx_volume_set(s32 volume)
{
    gSave.sfxVolume = volume;
    audio_set_fx_vol(gSave.sfxVolume >> 1);
}

void music_volume_set(s32 volume)
{
    gSave.musicVolume = volume;
    music_set_volume(music_volume_calc(volume));
}

void music_mute(void)
{
    music_set_volume(0);
}

void music_unmute(void)
{
    music_volume_set(gSave.musicVolume);
}

s32 fe_slide_in(void)
{
    if (gFe->slideTimer == 0) {
        *(s32 *)gFe->unk148 = 1;
        return 1;
    }
    gFe->slideTimer--;
    return 0;
}

s32 fe_slide_out(u32 time)
{
    if (gFe->slideTimer >= time) {
        *(s32 *)gFe->unk148 = 1;
        return 1;
    }
    gFe->slideTimer++;
    return 0;
}

/* Turns the keys of a player into a menu action; held directions repeat */
void fe_read_actions(s32 player, s32 linked)
{
    u16 pressed, held;

    if (linked) {
        pressed = gKeysHeld.playerPressed[player];
        held = gKeysHeld.playerHeld[player];
    } else {
        pressed = gKeysHeld.pressed;
        held = gKeysHeld.held;
    }
    *(s32 *)&gFe->unk10C[4] = 0;
    if (*(s32 *)gFe->unk148 == 0) {
        gFe->action[player] = 0;
        return;
    }
    if (ACTION_WAIT(gFe, player))
        ACTION_WAIT(gFe, player)--;
    if (!(held & 0x3FF))
        gFe->unk10C[0] = 12;
    if (KEY(pressed, 0)) {
        gFe->action[player] = 5;
    } else if (KEY(pressed, 3)) {
        gFe->action[player] = 6;
    } else if (KEY(pressed, 2)) {
        gFe->action[player] = 8;
    } else if (KEY(pressed, 1)) {
        gFe->action[player] = 7;
    } else if (KEY(pressed, 6) || (ACTION_WAIT(gFe, player) == 0 && KEY(held, 6))) {
        gFe->action[player] = 1;
        ACTION_WAIT(gFe, player) = gFe->unk10C[0];
    } else if (KEY(pressed, 7) || (ACTION_WAIT(gFe, player) == 0 && KEY(held, 7))) {
        gFe->action[player] = 2;
        ACTION_WAIT(gFe, player) = gFe->unk10C[0];
    } else if (KEY(pressed, 5) || (ACTION_WAIT(gFe, player) == 0 && KEY(held, 5))) {
        gFe->action[player] = 3;
        ACTION_WAIT(gFe, player) = gFe->unk10C[0];
        *(s32 *)&gFe->unk10C[4] = held & 0x20;
    } else if (KEY(pressed, 4) || (ACTION_WAIT(gFe, player) == 0 && KEY(held, 4))) {
        gFe->action[player] = 4;
        ACTION_WAIT(gFe, player) = gFe->unk10C[0];
        *(s32 *)&gFe->unk10C[4] = held & 0x10;
    } else {
        gFe->action[player] = 0;
    }
}

void music_play_track(s32 song)
{
    music_set_volume(music_volume_calc(music_play_if_new(song)));
}

void fe_bg_scroll_reset(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        gFe->scroll[i].x = 0;
        gFe->scroll[i].y = 0;
    }
}

void main_loop_start_null(void)
{
}
