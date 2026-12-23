/* "Waiting for players" box, link error box and the keys of the players */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_util.h"
#include "voxel_text.h"
#include "voxel_link.h"
#include "voxel_linklobby.h"

#define KEY_A 1
#define KEY_B 2
#define KEY_SELECT 4
#define KEY_START 8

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

extern void pal_nofade_set(s32 palette);
extern void sprite_set_frame(s32 sprite, s32 frame);
extern void sprite_gfx_unload(s32 res);
extern void sprite_res_set_shared(s32 res);
extern void sprite_set_scale(s32 sprite, s32 sx, s32 sy, s32 angle);
extern const s16 gSinTable256[256];

#define CENTER_TEXT(x, y)                                                                       \
    text_center_in_box(gLinkLobby->text->pos, gLinkLobby->text->font, gLinkLobby->left,         \
        gLinkLobby->top, gLinkLobby->right, gLinkLobby->bottom, &x, &y);                        \
    gLinkLobby->text->x = x;                                                                    \
    gLinkLobby->text->y = y

void link_lobby_open(s32 minPlayers, s32 maxPlayers, const u8 *name, s32 unk0)
{
    gLinkLobby = heap_alloc(sizeof(struct LinkLobby), 8);
    gLinkLobby->unk0 = unk0;
    gLinkLobby->maxPlayers = maxPlayers;
    gLinkLobby->minPlayers = minPlayers;
    gLinkLobby->unkC = 1;
    gLinkLobby->unk46 = -1;
    gLinkLobby->lastCount = -1;
    strcpy_w(gLinkLobby->name, 0, name, 0);
    sprite_gfx_load(0x3E);
    sprite_gfx_load(0x3F);
    sprite_gfx_load(0x40);
    sprite_res_set_shared(0x3E);
    pal_nofade_set(0x12);
    gLinkLobby->dots[0] = sprite_create(0x40);
    gLinkLobby->dots[1] = sprite_create(0x40);
    gLinkLobby->dots[2] = sprite_create(0x40);
    sprite_set_layer(gLinkLobby->dots[0], 3, 1);
    sprite_set_layer(gLinkLobby->dots[1], 3, 1);
    sprite_set_layer(gLinkLobby->dots[2], 3, 1);
    sprite_set_frame(gLinkLobby->dots[0], 0);
    sprite_set_frame(gLinkLobby->dots[1], 0x100);
    sprite_set_frame(gLinkLobby->dots[2], 0x200);
    sprite_draw_at(gLinkLobby->dots[0], 0, 0, 0x40);
    sprite_draw_at(gLinkLobby->dots[1], 0, 0, 0x40);
    sprite_draw_at(gLinkLobby->dots[2], 0, 0, 0x40);
    gLinkLobby->icons[0] = sprite_create(0x3E);
    gLinkLobby->icons[1] = sprite_create(0x3E);
    gLinkLobby->icons[2] = sprite_create(0x3E);
    gLinkLobby->icons[3] = sprite_create(0x3E);
    gLinkLobby->numbers[0] = sprite_create(0x3F);
    gLinkLobby->numbers[1] = sprite_create(0x3F);
    gLinkLobby->numbers[2] = sprite_create(0x3F);
    gLinkLobby->numbers[3] = sprite_create(0x3F);
    sprite_set_layer(gLinkLobby->icons[0], 2, 1);
    sprite_set_layer(gLinkLobby->icons[1], 2, 1);
    sprite_set_layer(gLinkLobby->icons[2], 2, 1);
    sprite_set_layer(gLinkLobby->icons[3], 2, 1);
    sprite_set_layer(gLinkLobby->numbers[0], 1, 1);
    sprite_set_layer(gLinkLobby->numbers[1], 1, 1);
    sprite_set_layer(gLinkLobby->numbers[2], 1, 1);
    sprite_set_layer(gLinkLobby->numbers[3], 1, 1);
    gLinkLobby->scale[0] = 0x10;
    gLinkLobby->scale[1] = 0x10;
    gLinkLobby->scale[2] = 0x10;
    gLinkLobby->scale[3] = 0x10;
    sprite_draw_at(gLinkLobby->icons[0], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->icons[1], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->icons[2], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->icons[3], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->numbers[0], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->numbers[1], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->numbers[2], 120, 80, 0x40);
    sprite_draw_at(gLinkLobby->numbers[3], 120, 80, 0x40);
    switch (maxPlayers) {
    case 2:
        gLinkLobby->iconX[0] = 90;
        gLinkLobby->iconX[1] = 150;
        gLinkLobby->dotsX = 178;
        break;
    case 3:
        gLinkLobby->iconX[0] = 30;
        gLinkLobby->iconX[1] = 90;
        gLinkLobby->iconX[2] = 150;
        gLinkLobby->dotsX = 120;
        break;
    case 4:
        gLinkLobby->iconX[0] = 30;
        gLinkLobby->iconX[1] = 90;
        gLinkLobby->iconX[2] = 150;
        gLinkLobby->iconX[3] = 210;
        gLinkLobby->dotsX = 120;
        break;
    }
    gLinkLobby->iconY[0] = 74;
    gLinkLobby->iconY[1] = 74;
    gLinkLobby->iconY[2] = 74;
    gLinkLobby->iconY[3] = 74;
    win_open();
    gLinkLobby->left = 8;
    gLinkLobby->right = 232;
    gLinkLobby->top = 112;
    gLinkLobby->bottom = 152;
    gLinkLobby->window = win_draw_frame(gLinkLobby->left, gLinkLobby->top, gLinkLobby->right, gLinkLobby->bottom);
    gLinkLobby->timer = 0;
    gLinkLobby->badVersionTime = 0;
    gLinkLobby->badVersion = 0;
    gLinkLobby->badGameTime = 0;
    gLinkLobby->badGame = 0;
    gLinkLobby->started = 0;
}

s32 link_lobby_update(void)
{
    link_lobby_exchange();
    if (gLinkLobby->started == 0)
        link_lobby_check_players();
    link_lobby_check_start();
    link_lobby_text_update();
    link_lobby_draw();
    if (gLinkLobby->started)
        return gLinkLobby->playerCount;
    return 0;
}

void link_lobby_close(void)
{
    sprite_destroy(gLinkLobby->icons[0]);
    sprite_destroy(gLinkLobby->icons[1]);
    sprite_destroy(gLinkLobby->icons[2]);
    sprite_destroy(gLinkLobby->icons[3]);
    sprite_destroy(gLinkLobby->numbers[0]);
    sprite_destroy(gLinkLobby->numbers[1]);
    sprite_destroy(gLinkLobby->numbers[2]);
    sprite_destroy(gLinkLobby->numbers[3]);
    sprite_gfx_unload(0x3E);
    win_erase(gLinkLobby->window);
    win_close();
    heap_free(gLinkLobby);
    gLinkLobby = NULL;
}

void link_error_box_open(void)
{
    gLinkLobby = heap_alloc(sizeof(struct LinkLobby), 8);
    win_open();
    gLinkLobby->left = 8;
    gLinkLobby->right = 232;
    gLinkLobby->top = 64;
    gLinkLobby->bottom = 112;
    gLinkLobby->window = win_draw_frame(gLinkLobby->left, gLinkLobby->top, gLinkLobby->right, gLinkLobby->bottom);
    gLinkLobby->timer = 0;
}

/* -> 1 when a button is pressed */
s32 link_error_box_update(void)
{
    link_error_box_text_update();
    if (gLinkKeys.pressed & (KEY_A | KEY_B | KEY_START))
        return 1;
    return 0;
}

void link_error_box_close(void)
{
    win_erase(gLinkLobby->window);
    win_close();
    heap_free(gLinkLobby);
    gLinkLobby = NULL;
}

void link_error_box_text_update(void)
{
    s32 keys = 0;
    s32 x, y;

    if (gLinkLobby->timer > 239) {
        keys = 1;
        gLinkLobby->timer = 0;
    } else {
        gLinkLobby->timer++;
    }
    if (!gLinkLobby->text) {
        gLinkLobby->text = textobj_create(0xEF, 0, 0, 2);
        CENTER_TEXT(x, y);
    }
    if (textobj_update(gLinkLobby->text, keys)) {
        gLinkLobby->text = NULL;
    } else if (!gLinkLobby->text->spr) {
        CENTER_TEXT(x, y);
    }
}

void link_lobby_text_update(void)
{
    s32 keys = 0;
    s32 x, y;

    if (gLinkLobby->timer > 239) {
        keys = 1;
        gLinkLobby->timer = 0;
    } else {
        gLinkLobby->timer++;
    }
    if (!gLinkLobby->text) {
        u32 id = link_my_id();

        if (gLinkLobby->badVersion) {
            if ((s32)id < gLinkLobby->maxPlayers)
                gLinkLobby->text = textobj_create(0xF0, 0, 0, 2);
            else
                gLinkLobby->text = textobj_create(0xF0, 0, 0, 2);
        } else if (gLinkLobby->playerCount <= 1) {
            gLinkLobby->text = textobj_create(0xF0, 0, 0, 2);
        } else if (id == 0) {
            gLinkLobby->text = textobj_create(0xF1, 0, 0, 2);
        } else if ((s32)id >= gLinkLobby->playerCount) {
            gLinkLobby->text = textobj_create(0xF0, 0, 0, 2);
        } else {
            gLinkLobby->text = textobj_create(0xF2, 0, 0, 2);
        }
        CENTER_TEXT(x, y);
    }
    if (textobj_update(gLinkLobby->text, keys)) {
        gLinkLobby->text = NULL;
    } else if (!gLinkLobby->text->spr) {
        CENTER_TEXT(x, y);
    }
}

/* Which players are there, and do they have the same game? */
void link_lobby_check_players(void)
{
    s32 joined = 0;
    s32 badVersion = 0;
    s32 badGame = 0;
    s32 count = link_poll_players();

    if (count > 1) {
        s32 i;

        count = 0;
        for (i = 0; i < LINK_PLAYERS && link_player_present(i); i++) {
            gLinkLobby->in[i].name[8] = 0;
            switch (link_compare_signature(gLinkLobby->name, gLinkLobby->in[i].name)) {
            case 1:
                goto checked;
            case 2:
                badGame = 1;
                goto checked;
            case 3:
                badVersion = 1;
                goto checked;
            case 0:
                joined |= 1 << i;
                count++;
                break;
            }
        }
    }
checked:
    if (count == 1 || (joined & 0xF) == 1 || badVersion) {
        count = 0;
        joined = 0;
    }
    if (badVersion) {
        if (++gLinkLobby->badVersionTime >= 60)
            gLinkLobby->badVersion = 1;
    } else {
        gLinkLobby->badVersionTime = 0;
        gLinkLobby->badVersion = 0;
    }
    if (badGame) {
        if (++gLinkLobby->badGameTime >= 60)
            gLinkLobby->badGame = 1;
    } else {
        gLinkLobby->badGameTime = 0;
        gLinkLobby->badGame = 0;
    }
    gLinkLobby->joined = joined;
    gLinkLobby->playerCount = count;
    if (count != 0 || gLinkLobby->lastCount != -1)
        gLinkLobby->lastCount = count;
}

s32 link_lobby_is_full_enough(void)
{
    s32 enough = 0;

    if (gLinkLobby->playerCount >= gLinkLobby->minPlayers)
        enough = 1;
    return enough;
}

void link_lobby_check_start(void)
{
    if (gLinkLobby->started == 0 && link_lobby_is_full_enough() && link_lobby_player_joined(link_my_id())
     && (gLinkKeys.playerPressed[0] & (KEY_A | KEY_START))) {
        link_lock_players(gLinkLobby->playerCount);
        gLinkLobby->started = 1;
    }
}

/* Sends the own keys and name, stores those of the others */
void link_lobby_exchange(void)
{
    s32 any, i;

    strcpy_w(gLinkLobby->own.name, 0, gLinkLobby->name, 0);
    gLinkLobby->own.keys = gLinkKeys.held;
    link_send(&gLinkLobby->own);
    any = 0;
    for (i = 0; i < gLinkLobby->maxPlayers; i++) {
        s32 keys;

        link_recv(&gLinkLobby->in[i], sizeof(struct LobbyPacket), i);
        keys = gLinkLobby->in[i].keys;
        gLinkKeys.playerPressed[i] = keys & ~gLinkKeys.playerHeld[i];
        gLinkKeys.playerHeld[i] = keys;
        any |= keys;
    }
    gLinkKeys.anyPressed = any & ~gLinkKeys.anyHeld;
    gLinkKeys.anyHeld = any;
}

void link_xfer_init(struct LinkXfer *xfer, s32 size, u8 *src, u8 *dst0, u8 *dst1, u8 *dst2, u8 *dst3, const u8 *name)
{
    xfer->size = size;
    xfer->src = src;
    xfer->pos = -1;
    xfer->dst[0] = dst0;
    xfer->dst[1] = dst1;
    xfer->dst[2] = dst2;
    xfer->dst[3] = dst3;
    strcpy_w(xfer->name, 0, name, 0);
}

/* Sends the own keys, stores those of all players */
void link_keys_exchange(s32 count)
{
    s16 got;
    s32 any, i;

    link_send(&gLinkKeys);
    any = 0;
    for (i = 0; i < count; i++) {
        link_recv(&got, 2, i);
        gLinkKeys.playerPressed[i] = (got ^ gLinkKeys.playerHeld[i]) & got;
        gLinkKeys.playerHeld[i] = got;
        any |= got;
    }
    gLinkKeys.anyPressed = any & ~gLinkKeys.anyHeld;
    gLinkKeys.anyHeld = any;
}

/* START by any player (who: 0, the player is stored) or by one player (who: 1) */
s32 link_start_pressed_by(s32 *player, s32 who)
{
    s32 i;

    if (gLinkKeys.anyHeld & KEY_START) {
        if (who == 1) {
            if (gLinkKeys.playerPressed[*player] & KEY_START)
                return 1;
        } else {
            *player = -1;
            for (i = 0; i < LINK_PLAYERS; i++) {
                if (gLinkKeys.playerPressed[i] & KEY_START) {
                    *player = i;
                    break;
                }
            }
            if (*player != -1)
                return 1;
        }
    }
    return 0;
}

s32 link_select_pressed_by(s32 *player)
{
    s32 i;

    if (gLinkKeys.anyHeld & KEY_SELECT) {
        for (i = 0; i < LINK_PLAYERS; i++) {
            if ((gLinkKeys.playerPressed[i] & KEY_SELECT) && *player == i)
                return 1;
        }
    }
    return 0;
}

void link_lobby_draw(void)
{
    s32 i;

    if (!link_lobby_player_joined(link_my_id())) {
        s32 y, iconY;

        /* only the own icon, swaying in the middle */
        gLinkLobby->unk46 = -1;
        if (gLinkLobby->scale[0] <= 0xFF) {
            gLinkLobby->scale[0] += 0x10;
            if (gLinkLobby->scale[0] > 0x100)
                gLinkLobby->scale[0] = 0x100;
        }
        y = (gSinTable256[(u8)(gVblankCount * 4 + 0x40)] * 3 >> 7);
        iconY = y + 65;
        sprite_set_scale(gLinkLobby->icons[0], gLinkLobby->scale[0], gLinkLobby->scale[0], 0);
        sprite_set_scale(gLinkLobby->numbers[0], gLinkLobby->scale[0], gLinkLobby->scale[0], 0);
        sprite_draw_at(gLinkLobby->icons[0], 120, iconY, 0);
        sprite_draw_at(gLinkLobby->numbers[0], 120, y + 63, 0);
        sprite_draw_at(gLinkLobby->icons[1], 120, iconY, 0x40);
        sprite_draw_at(gLinkLobby->numbers[1], 120, y + 63, 0x40);
        sprite_draw_at(gLinkLobby->icons[2], 120, iconY, 0x40);
        sprite_draw_at(gLinkLobby->numbers[2], 120, y + 63, 0x40);
        sprite_draw_at(gLinkLobby->icons[3], 120, iconY, 0x40);
        sprite_draw_at(gLinkLobby->numbers[3], 120, y + 63, 0x40);
        sprite_draw_at(gLinkLobby->dots[0], 0, 0, 0x40);
        sprite_draw_at(gLinkLobby->dots[1], 0, 0, 0x40);
        sprite_draw_at(gLinkLobby->dots[2], 0, 0, 0x40);
        return;
    }
    for (i = 0; i < LINK_PLAYERS; i++) {
        s32 flags = 0;
        s32 x = gLinkLobby->iconX[i];
        s32 y = gLinkLobby->iconY[i];

        link_my_id();
        if (link_lobby_player_joined(i)) {
            if (gLinkLobby->scale[i] <= 0xFF) {
                gLinkLobby->scale[i] += 0x10;
                if (gLinkLobby->scale[i] > 0x100)
                    gLinkLobby->scale[i] = 0x100;
            }
        } else {
            if (gLinkLobby->scale[i] > 0x10)
                gLinkLobby->scale[i] -= 0x10;
            if (gLinkLobby->scale[i] <= 0x10) {
                gLinkLobby->scale[i] = 0x10;
                flags = 0x40;
            }
        }
        sprite_set_scale(gLinkLobby->icons[i], gLinkLobby->scale[i], gLinkLobby->scale[i], 0);
        sprite_set_scale(gLinkLobby->numbers[i], gLinkLobby->scale[i], gLinkLobby->scale[i], 0);
        sprite_draw_at(gLinkLobby->icons[i], x, y, flags);
        sprite_draw_at(gLinkLobby->numbers[i], x, y - 2, flags);
        switch (gLinkLobby->playerCount) {
        case 1:
            break;
        case 2:
            sprite_draw_at(gLinkLobby->dots[0], gLinkLobby->dotsX, 32, 0);
            sprite_draw_at(gLinkLobby->dots[1], gLinkLobby->dotsX, 32, 0x40);
            sprite_draw_at(gLinkLobby->dots[2], gLinkLobby->dotsX, 32, 0x40);
            break;
        case 3:
            sprite_draw_at(gLinkLobby->dots[0], gLinkLobby->dotsX, 32, 0);
            sprite_draw_at(gLinkLobby->dots[1], gLinkLobby->dotsX, 32, 0);
            sprite_draw_at(gLinkLobby->dots[2], gLinkLobby->dotsX, 32, 0x40);
            break;
        case 4:
            sprite_draw_at(gLinkLobby->dots[0], gLinkLobby->dotsX, 32, 0);
            sprite_draw_at(gLinkLobby->dots[1], gLinkLobby->dotsX, 32, 0);
            sprite_draw_at(gLinkLobby->dots[2], gLinkLobby->dotsX, 32, 0);
            break;
        }
    }
}
u16 link_keys_new_get(s32 *player)
{
    return gLinkKeys.playerPressed[*player];
}

u16 link_keys_get(s32 *player)
{
    return gLinkKeys.playerHeld[*player];
}

#endif
