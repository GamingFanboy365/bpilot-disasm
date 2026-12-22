/* "Waiting for players" box: joining, the text and the icons */
#include "types.h"
#include "link.h"
#include "textbox.h"

struct LobbyPacket {
    s16 keys;
#ifdef VERSION_PROTO
    u8 name[10];
#else
    u8 name[9];
    u8 playerCount;
    u8 frame;
    u8 unkD[3];
#endif
};

struct LinkLobby {
    /* 00 */ s32 unk0;
    /* 04 */ s32 maxPlayers;
    /* 08 */ s32 minPlayers;
    /* 0C */ s32 unkC;
    /* 10 */ s32 unk10;
    /* 14 */ s16 icons[4];      /* sprites */
    /* 1C */ s16 numbers[4];    /* sprites */
    /* 24 */ s16 iconX[4];
    /* 2C */ s16 iconY[4];
    /* 34 */ s16 scale[4];
    /* 3C */ s16 dotsX;
    /* 3E */ s16 dots[3];       /* sprites */
    /* 44 */ s16 unk44;
    /* 46 */ s16 unk46;
    /* 48 */ s16 unk48;
    /* 4A */ s16 playerCount;
    /* 4C */ s16 joined;        /* one bit per player */
#ifndef VERSION_PROTO
    /* 4E */ s16 unk4E;
#endif
    /* 50 */ s16 started;
    /* 54 */ struct TextObj *text;
    /* 58 */ struct WinFrame *window;
    /* 5C */ s32 timer;
    /* 60 */ s32 left;
    /* 64 */ s32 right;
    /* 68 */ s32 top;
    /* 6C */ s32 bottom;
    /* 70 */ s32 badVersionTime;
    /* 74 */ s32 badVersion;
    /* 78 */ s32 badGameTime;
    /* 7C */ s32 badGame;
    /* 80 */ s16 sprite;
    /* 82 */ u8 name[10];
    /* 8C */ struct LobbyPacket in[LINK_PLAYERS];
    /* CC */ struct LobbyPacket own;
};

#ifdef VERSION_EUR
#define TEXT_WAITING 0x149
#else
#define TEXT_WAITING 0x124
#endif
#define TEXT_START 0x125
#define TEXT_WAIT_START 0x126

#define KEY_A 1
#define KEY_START 8

extern struct LinkLobby *gLinkLobby;
extern u32 gFrameCounter;
extern u32 gVblankCounter;
extern const s16 gSinTable256[256];

extern void spr_set_scale(s16 sprite, s32 sx, s32 sy, s32 angle);
extern s32 link_lobby_player_joined(s32 player);
extern s32 link_player_present(s32 player);
extern void link_lock_players(s32 count);
extern s32 link_poll_players(void);

#define CENTER_TEXT(x, y) \
    text_center_in_box(gLinkLobby->text->pos, gLinkLobby->text->font, gLinkLobby->left, \
        gLinkLobby->top, gLinkLobby->right, gLinkLobby->bottom, &x, &y); \
    gLinkLobby->text->x = x; \
    gLinkLobby->text->y = y;

/* Sends the own keys and name, stores those of the others */
static inline void link_lobby_exchange(void)
{
    s32 any, i;

    strcpy_w(gLinkLobby->own.name, 0, gLinkLobby->name, 0);
    gLinkLobby->own.keys = gKeysHeld.held;
#ifndef VERSION_PROTO
    gLinkLobby->own.playerCount = gLinkLobby->playerCount;
    gLinkLobby->own.frame = gFrameCounter;
#endif
    link_send(&gLinkLobby->own);
    any = 0;
    for (i = 0; i < gLinkLobby->maxPlayers; i++) {
        s32 keys;

        link_recv(&gLinkLobby->in[i], sizeof(struct LobbyPacket), i);
        keys = gLinkLobby->in[i].keys;
        gKeysHeld.playerPressed[i] = keys & ~gKeysHeld.playerHeld[i];
        gKeysHeld.playerHeld[i] = keys;
        any |= keys;
    }
    gKeysHeld.anyPressed = any & ~gKeysHeld.anyHeld;
    gKeysHeld.anyHeld = any;
}

static inline s32 link_compare_signature(const u8 *own, const u8 *other)
{
    if (own[0] != 'R' || own[1] != 'S' || own[2] != 'V' || other[0] != 'R' || other[1] != 'S' || other[2] != 'V')
        return 1;
    if (own[3] != other[3] || own[4] != other[4] || own[5] != other[5] || own[6] != other[6])
        return 2;
    if (own[7] != other[7])
        return 3;
    return 0;
}

/* Which players are there, and do they have the same game? */
static inline void link_lobby_check_players(void)
{
    s32 joined = 0;
    s32 badVersion = 0;
    s32 badGame = 0;
    s32 count = link_poll_players();

    if (count > 1) {
        s32 i;

        count = 0;
        for (i = 0; i < LINK_PLAYERS; i++) {
            if (!link_player_present(i))
                break;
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
#ifdef VERSION_PROTO
    if (count != 0 || gLinkLobby->unk48 != -1)
        gLinkLobby->unk48 = count;
#endif
}

static inline s32 link_lobby_is_full_enough(void)
{
    s32 enough = 0;

    if (gLinkLobby->playerCount >= gLinkLobby->minPlayers)
        enough = 1;
    return enough;
}

#ifdef VERSION_PROTO
static inline void link_lobby_check_start(void)
{
    if (gLinkLobby->started == 0 && link_lobby_is_full_enough()
     && link_lobby_player_joined(link_my_id()) && (gKeysHeld.playerPressed[0] & (KEY_A | KEY_START))) {
        link_lock_players(gLinkLobby->playerCount);
        gLinkLobby->started = 1;
    }
}
#else
/* Starts when all have counted the same players */
static inline void link_lobby_check_start(void)
{
    s32 i, ready = 1;

    if (gLinkLobby->started == 0 && link_lobby_is_full_enough()
     && link_lobby_player_joined(link_my_id())) {
        for (i = 0; i < LINK_PLAYERS; i++) {
            if (link_player_present(i) && gLinkLobby->in[i].playerCount != gLinkLobby->playerCount) {
                ready = 0;
                break;
            }
        }
        if (ready && gKeysHeld.playerPressed[0] & (KEY_A | KEY_START)) {
            link_lock_players(gLinkLobby->playerCount);
            gLinkLobby->started = 1;
        }
    }
}
#endif

static inline void link_lobby_text_update(void)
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
            /* the same text for a player too many */
            if ((s32)id < gLinkLobby->maxPlayers)
                gLinkLobby->text = textobj_create(TEXT_WAITING, 0, 0, 1);
            else
                gLinkLobby->text = textobj_create(TEXT_WAITING, 0, 0, 1);
        } else if (gLinkLobby->playerCount <= 1) {
            gLinkLobby->text = textobj_create(TEXT_WAITING, 0, 0, 1);
        } else if (id == 0) {
            gLinkLobby->text = textobj_create(TEXT_START, 0, 0, 1);
        } else if (gLinkLobby->playerCount <= (s32)id) {
            gLinkLobby->text = textobj_create(TEXT_WAITING, 0, 0, 1);
        } else {
            gLinkLobby->text = textobj_create(TEXT_WAIT_START, 0, 0, 1);
        }
        CENTER_TEXT(x, y);
    }
    if (TEXTOBJ_UPDATE(gLinkLobby->text, keys, 1)) {
        gLinkLobby->text = NULL;
    } else if (!gLinkLobby->text->spr) {
        CENTER_TEXT(x, y);
    }
}

static inline void link_lobby_draw(void)
{
    s32 i, x, y;
    u8 flags;

#ifdef VERSION_PROTO
    if (link_lobby_player_joined(link_my_id()) == 0) {
#else
    if (link_lobby_player_joined(link_my_id()) == 0 || gLinkLobby->playerCount == 0) {
#endif
        s32 dy;

        gLinkLobby->unk46 = -1;
        if (gLinkLobby->scale[0] < 0x100) {
            gLinkLobby->scale[0] += 0x10;
            if (gLinkLobby->scale[0] > 0x100)
                gLinkLobby->scale[0] = 0x100;
        }
        dy = gSinTable256[(u8)(gVblankCounter * 4 + 64)] * 6 >> 8;
        spr_set_scale(gLinkLobby->icons[0], gLinkLobby->scale[0], gLinkLobby->scale[0], 0);
        spr_set_scale(gLinkLobby->numbers[0], gLinkLobby->scale[0], gLinkLobby->scale[0], 0);
        spr_set_pos(gLinkLobby->icons[0], 120, dy + 65, 0);
        spr_set_pos(gLinkLobby->numbers[0], 120, dy + 63, 0);
        spr_set_pos(gLinkLobby->icons[1], 120, dy + 65, 0x40);
        spr_set_pos(gLinkLobby->numbers[1], 120, dy + 63, 0x40);
        spr_set_pos(gLinkLobby->icons[2], 120, dy + 65, 0x40);
        spr_set_pos(gLinkLobby->numbers[2], 120, dy + 63, 0x40);
        spr_set_pos(gLinkLobby->icons[3], 120, dy + 65, 0x40);
        spr_set_pos(gLinkLobby->numbers[3], 120, dy + 63, 0x40);
        spr_set_pos(gLinkLobby->dots[0], 0, 0, 0x40);
        spr_set_pos(gLinkLobby->dots[1], 0, 0, 0x40);
        spr_set_pos(gLinkLobby->dots[2], 0, 0, 0x40);
    } else {
        for (i = 0; i < LINK_PLAYERS; i++) {
            flags = 0;
            x = gLinkLobby->iconX[i];
            y = gLinkLobby->iconY[i];

            link_my_id();
            if (link_lobby_player_joined(i)) {
                if (gLinkLobby->scale[i] < 0x100) {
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
            spr_set_scale(gLinkLobby->icons[i], gLinkLobby->scale[i], gLinkLobby->scale[i], 0);
            spr_set_scale(gLinkLobby->numbers[i], gLinkLobby->scale[i], gLinkLobby->scale[i], 0);
            spr_set_pos(gLinkLobby->icons[i], x, y, flags);
            spr_set_pos(gLinkLobby->numbers[i], x, y - 2, flags);
            switch (gLinkLobby->playerCount) {
            case 1:             /* the flags are not used any more */
                flags = 0;
                break;
            case 2:
                spr_set_pos(gLinkLobby->dots[0], gLinkLobby->dotsX, 32, 0);
                spr_set_pos(gLinkLobby->dots[1], gLinkLobby->dotsX, 32, 0x40);
                spr_set_pos(gLinkLobby->dots[2], gLinkLobby->dotsX, 32, 0x40);
                break;
            case 3:
                spr_set_pos(gLinkLobby->dots[0], gLinkLobby->dotsX, 32, 0);
                spr_set_pos(gLinkLobby->dots[1], gLinkLobby->dotsX, 32, 0);
                spr_set_pos(gLinkLobby->dots[2], gLinkLobby->dotsX, 32, 0x40);
                break;
            case 4:
                spr_set_pos(gLinkLobby->dots[0], gLinkLobby->dotsX, 32, 0);
                spr_set_pos(gLinkLobby->dots[1], gLinkLobby->dotsX, 32, 0);
                spr_set_pos(gLinkLobby->dots[2], gLinkLobby->dotsX, 32, 0);
                break;
            }
        }
    }
}

/* -> number of players when they have started, or 0 */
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
