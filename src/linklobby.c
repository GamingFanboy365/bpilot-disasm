/* "Waiting for players" box and link error box */
#include "types.h"
#include "link.h"
#include "textbox.h"

struct LinkLobby {
    /* 00 */ s32 unk0;
    /* 04 */ s32 maxPlayers;
    /* 08 */ s32 unk8;
    /* 0C */ s32 unkC;
    /* 10 */ s32 unk10;
    /* 14 */ s16 icons[4];      /* sprites */
    /* 1C */ s16 numbers[4];    /* sprites */
    /* 24 */ s16 iconX[4];
    /* 2C */ s16 iconY[4];
    /* 34 */ s16 unk34[4];
    /* 3C */ s16 dotsX;
    /* 3E */ s16 dots[3];       /* sprites */
    /* 44 */ s16 unk44;
    /* 46 */ s16 unk46;
    /* 48 */ s16 unk48;
    /* 4A */ s16 playerCount;
    /* 4C */ s16 joined;        /* one bit per player */
    /* 4E */ s16 unk4E;
#ifndef VERSION_PROTO
    /* 50 */ s16 unk50;
#endif
    /* 54 */ struct TextObj *text;
    /* 58 */ struct WinFrame *window;
    /* 5C */ s32 timer;
    /* 60 */ s32 left;
    /* 64 */ s32 right;
    /* 68 */ s32 top;
    /* 6C */ s32 bottom;
    /* 70 */ s32 unk70[4];
    /* 80 */ s16 sprite;
#ifdef VERSION_PROTO
    u8 name[0x46];
#else
    /* 82 */ u8 name[0x5A];
#endif
};

#define KEY_A 1
#define KEY_B 2
#define KEY_START 8

extern struct LinkLobby *gLinkLobby;

extern void pal_nofade_set(s32 palette);
extern void spr_set_frame(s32 sprite, s32 frame);
extern void spr_res_load(s32 res);
extern void spr_res_free(s32 res);
extern void spr_res_set_shared(s32 res);
extern void win_open(void);
extern void win_close(void);

void link_lobby_open(s32 unk8, s32 maxPlayers, const u8 *name, s32 unk0)
{
    gLinkLobby = mem_alloc(sizeof(struct LinkLobby), 8);
    gLinkLobby->unk0 = unk0;
    gLinkLobby->unk8 = unk8;
    gLinkLobby->maxPlayers = maxPlayers;
    gLinkLobby->unkC = 1;
    gLinkLobby->unk46 = -1;
    gLinkLobby->unk48 = -1;
    strcpy_w(gLinkLobby->name, 0, name, 0);
    spr_res_load(0xA);
    spr_res_load(0xB);
    spr_res_load(0xC);
    spr_res_set_shared(0xA);
    pal_nofade_set(0x10);
    gLinkLobby->dots[0] = spr_create(0xC);
    gLinkLobby->dots[1] = spr_create(0xC);
    gLinkLobby->dots[2] = spr_create(0xC);
    spr_set_layer(gLinkLobby->dots[0], 3, 1);
    spr_set_layer(gLinkLobby->dots[1], 3, 1);
    spr_set_layer(gLinkLobby->dots[2], 3, 1);
    spr_set_frame(gLinkLobby->dots[0], 0);
    spr_set_frame(gLinkLobby->dots[1], 0x100);
    spr_set_frame(gLinkLobby->dots[2], 0x200);
    spr_set_pos(gLinkLobby->dots[0], 0, 0, 0x40);
    spr_set_pos(gLinkLobby->dots[1], 0, 0, 0x40);
    spr_set_pos(gLinkLobby->dots[2], 0, 0, 0x40);
    gLinkLobby->icons[0] = spr_create(0xA);
    gLinkLobby->icons[1] = spr_create(0xA);
    gLinkLobby->icons[2] = spr_create(0xA);
    gLinkLobby->icons[3] = spr_create(0xA);
    gLinkLobby->numbers[0] = spr_create(0xB);
    gLinkLobby->numbers[1] = spr_create(0xB);
    gLinkLobby->numbers[2] = spr_create(0xB);
    gLinkLobby->numbers[3] = spr_create(0xB);
    spr_set_layer(gLinkLobby->icons[0], 2, 1);
    spr_set_layer(gLinkLobby->icons[1], 2, 1);
    spr_set_layer(gLinkLobby->icons[2], 2, 1);
    spr_set_layer(gLinkLobby->icons[3], 2, 1);
    spr_set_layer(gLinkLobby->numbers[0], 1, 1);
    spr_set_layer(gLinkLobby->numbers[1], 1, 1);
    spr_set_layer(gLinkLobby->numbers[2], 1, 1);
    spr_set_layer(gLinkLobby->numbers[3], 1, 1);
    gLinkLobby->unk34[0] = 0x10;
    gLinkLobby->unk34[1] = 0x10;
    gLinkLobby->unk34[2] = 0x10;
    gLinkLobby->unk34[3] = 0x10;
    spr_set_pos(gLinkLobby->icons[0], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->icons[1], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->icons[2], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->icons[3], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->numbers[0], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->numbers[1], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->numbers[2], 120, 80, 0x40);
    spr_set_pos(gLinkLobby->numbers[3], 120, 80, 0x40);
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
    gLinkLobby->unk70[0] = 0;
    gLinkLobby->unk70[1] = 0;
    gLinkLobby->unk70[2] = 0;
    gLinkLobby->unk70[3] = 0;
#ifdef VERSION_PROTO
    gLinkLobby->unk4E = 0;
#else
    gLinkLobby->unk50 = 0;
#endif
}

s32 link_lobby_player_count(void)
{
    if (gLinkLobby)
        return gLinkLobby->playerCount;
    return 0;
}

void link_lobby_close(void)
{
    spr_free(gLinkLobby->icons[0]);
    spr_free(gLinkLobby->icons[1]);
    spr_free(gLinkLobby->icons[2]);
    spr_free(gLinkLobby->icons[3]);
    spr_free(gLinkLobby->numbers[0]);
    spr_free(gLinkLobby->numbers[1]);
    spr_free(gLinkLobby->numbers[2]);
    spr_free(gLinkLobby->numbers[3]);
    spr_res_free(0xA);
    win_erase(gLinkLobby->window);
    win_close();
    mem_free(gLinkLobby);
    gLinkLobby = NULL;
}

void link_error_box_open(void)
{
    gLinkLobby = mem_alloc(sizeof(struct LinkLobby), 8);
    win_open();
    gLinkLobby->left = 8;
    gLinkLobby->right = 232;
    gLinkLobby->top = 64;
    gLinkLobby->bottom = 112;
    gLinkLobby->window = win_draw_frame(gLinkLobby->left, gLinkLobby->top, gLinkLobby->right, gLinkLobby->bottom);
    gLinkLobby->timer = 0;
    gLinkLobby->sprite = -1;
}

void link_error_box_close(void)
{
    win_erase(gLinkLobby->window);
    win_close();
    mem_free(gLinkLobby);
    gLinkLobby = NULL;
}

/* -> 1 when a button is pressed */
s32 link_error_box_update(void)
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
#ifdef VERSION_EUR
        gLinkLobby->text = textobj_create(0x148, 0, 0, 1);
#else
        gLinkLobby->text = textobj_create(0x123, 0, 0, 1);
#endif
        text_center_in_box(gLinkLobby->text->pos, gLinkLobby->text->font, gLinkLobby->left, gLinkLobby->top,
            gLinkLobby->right, gLinkLobby->bottom, &x, &y);
        gLinkLobby->text->x = x;
        gLinkLobby->text->y = y;
    }
    if (TEXTOBJ_UPDATE(gLinkLobby->text, keys, 1)) {
        gLinkLobby->text = NULL;
    } else if (!gLinkLobby->text->spr) {
        text_center_in_box(gLinkLobby->text->pos, gLinkLobby->text->font, gLinkLobby->left, gLinkLobby->top,
            gLinkLobby->right, gLinkLobby->bottom, &x, &y);
        gLinkLobby->text->x = x;
        gLinkLobby->text->y = y;
    }
    if (gLinkLobby->sprite != -1)
        spr_set_pos(gLinkLobby->sprite, 16, 8, 0);
    if (gKeysHeld.pressed & (KEY_A | KEY_B | KEY_START))
        return 1;
    return 0;
}

s32 link_lobby_player_joined(s32 player)
{
    return gLinkLobby->joined & (1 << player);
}
