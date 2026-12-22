/* The questions of the pause menu, "player n paused" and bubbles of lava */
#include "object.h"
#include "main.h"
#include "gba.h"
#include "gamesfx.h"
#include "animation.h"
#include "act_hud.h"
#include "act_pause.h"

#define KEY_A 0x0001
#define KEY_START 0x0008
#define KEY_BIT_UP 6
#define KEY_BIT_DOWN 7

struct LavaBubbleData {
    s32 state;
    s32 timer;
};

#ifdef VERSION_EUR
extern s8 gLanguage;
#endif

void init_pause_confirm_restart(struct Object *obj)
{
#ifdef VERSION_EUR
    s32 sprite = -1;
#endif

    obj->flags = 1 << OBJ_SCREEN | 3;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
#ifdef VERSION_EUR
    switch (gLanguage) {
    case 0:
        sprite = 175;
        break;
    case 1:
        sprite = 188;
        break;
    case 2:
        sprite = 189;
        break;
    case 3:
        sprite = 190;
        break;
    case 4:
        sprite = 191;
        break;
    }
    obj_setup_sprite(obj, sprite, SETUP_ANIM | SETUP_PALETTE);
#else
    obj_setup_sprite(obj, 175, SETUP_ANIM | SETUP_PALETTE);
#endif
    gPauseState.choice = 1;
}

void act_pause_confirm_restart(struct Object *obj)
{
    u16 keys;

    gSprites[obj->sprite].anim = gPauseState.choice + 1;
    if ((gRaceTicks & 0xF) > 10)
        gSprites[obj->sprite].anim = 0;
    keys = gRaceKeysPressed;
    if ((keys >> KEY_BIT_UP) & 1) {
        if (gPauseState.choice != 0)
            gamesfx_play(0xAE, 127, 0x10000, 0, 10, 0);
        gPauseState.choice = 0;
    } else if ((keys >> KEY_BIT_DOWN) & 1) {
        if (gPauseState.choice == 0)
            gamesfx_play(0xAE, 127, 0x10000, 0, 10, 0);
        gPauseState.choice = 1;
    } else if (keys & (KEY_START | KEY_A)) {
        if (gPauseState.choice == 1) {
#ifndef VERSION_PROTO
            gamesfx_play(0xBA, 127, 0x10000, 0, 10, 0);
#endif
            gPauseState.state = 0;
        } else {
#ifndef VERSION_PROTO
            gamesfx_play(0x132, 127, 0x10000, 0, 10, 0);
#endif
            gPauseState.state = 3;
        }
        obj_free(obj);
    }
}

void init_pause_confirm_quit(struct Object *obj)
{
#ifdef VERSION_EUR
    s32 sprite = -1;
#endif

    obj->flags = 1 << OBJ_SCREEN | 3;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
#ifdef VERSION_EUR
    switch (gLanguage) {
    case 0:
        sprite = 174;
        break;
    case 1:
        sprite = 192;
        break;
    case 2:
        sprite = 193;
        break;
    case 3:
        sprite = 194;
        break;
    case 4:
        sprite = 195;
        break;
    }
    obj_setup_sprite(obj, sprite, SETUP_ANIM | SETUP_PALETTE);
#else
    obj_setup_sprite(obj, 174, SETUP_ANIM | SETUP_PALETTE);
#endif
    gPauseState.choice = 1;
}

void act_pause_confirm_quit(struct Object *obj)
{
    u16 keys;

    gSprites[obj->sprite].anim = gPauseState.choice + 1;
    if ((gRaceTicks & 0xF) > 10)
        gSprites[obj->sprite].anim = 0;
    keys = gRaceKeysPressed;
    if ((keys >> KEY_BIT_UP) & 1) {
        if (gPauseState.choice != 0)
            gamesfx_play(0xAE, 127, 0x10000, 0, 10, 0);
        gPauseState.choice = 0;
    } else if ((keys >> KEY_BIT_DOWN) & 1) {
        if (gPauseState.choice == 0)
            gamesfx_play(0xAE, 127, 0x10000, 0, 10, 0);
        gPauseState.choice = 1;
    } else if (keys & (KEY_START | KEY_A)) {
        if (gPauseState.choice == 1) {
#ifndef VERSION_PROTO
            gamesfx_play(0xBA, 127, 0x10000, 0, 10, 0);
#endif
            gPauseState.state = 0;
        } else {
#ifndef VERSION_PROTO
            gamesfx_play(0x132, 127, 0x10000, 0, 10, 0);
#endif
            gPauseState.state = 4;
        }
        obj_free(obj);
    }
}

void init_hud_player_paused(struct Object *obj)
{
    s32 text = -1;

    obj->flags = HUD_SPRITE_FLAGS | 1 << 1;
    obj->x = 120 << 8;
    obj->y = 120 << 8;
    switch (pause_player_get()) {
    case 0:
        text = 0x143;
        break;
    case 1:
        text = 0x144;
        break;
    case 2:
        text = 0x145;
        break;
    case 3:
        text = 0x146;
        break;
    }
    obj->sprite = spr_get_info(text_length(text));
    hud_text_draw_id(text, 1, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_player_paused(struct Object *obj)
{
    if (!frame_flag_get(1))
        obj_free(obj);
}

void init_lava_bubble(struct Object *obj)
{
    struct LavaBubbleData *data;

    obj->flags = 5;
    data = obj->data;
    data->state = 0;
    data->timer = 0;
}

void act_lava_bubble(struct Object *obj)
{
    struct LavaBubbleData *data = obj->data;
    s32 sprite;

    switch (data->state) {
    case 0:
        data->state = 1;
        data->timer = (rng_a_u16() >> 11) + 32;
        break;
    case 1:
        if (data->timer > 0) {
            data->timer--;
        } else {
            data->state = 2;
            if (gGameSetup.course != 0x1C && gGameSetup.course != 0xC) {
                switch ((rng_a_u16() >> 12) * 3 >> 4) {
                case 0:
                    sprite = 81;
                    break;
                case 1:
                    sprite = 83;
                    break;
                default:
                    sprite = 81;
                    break;
                }
            } else {
                sprite = 82;
            }
            obj_setup_sprite(obj, sprite, SETUP_OWN_ANIM | SETUP_ANIM | SETUP_PALETTE);
            gSprites[obj->sprite].scale = (rng_a_u16() >> 10) + 48;
        }
        break;
    case 2:
        if (gAnims[gSprites[obj->sprite].anim & 0x7FFF].flags & 1) {
            data->state = 0;
            obj_destroy_sprite(obj);
        }
        break;
    }
}
