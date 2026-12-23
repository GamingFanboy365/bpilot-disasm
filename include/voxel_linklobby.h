#ifndef VOXEL_LINKLOBBY_H
#define VOXEL_LINKLOBBY_H

#include "types.h"
#include "voxel_text.h"
#include "voxel_link.h"

struct LobbyPacket {
    s16 keys;
    u8 name[10];
};

struct LinkLobby {
    /* 00 */ s32 unk0;          /* argument of link_lobby_open, always 0; nothing reads it */
    /* 04 */ s32 maxPlayers;
    /* 08 */ s32 minPlayers;
    /* 0C */ s32 unkC;          /* only set, to 1 */
    /* 10 */ s32 unk10;
    /* 14 */ s16 icons[4];      /* sprites */
    /* 1C */ s16 numbers[4];    /* sprites */
    /* 24 */ s16 iconX[4];
    /* 2C */ s16 iconY[4];
    /* 34 */ s16 scale[4];
    /* 3C */ s16 dotsX;
    /* 3E */ s16 dots[3];       /* sprites */
    /* 44 */ s16 unk44;
    /* 46 */ s16 unk46;         /* only set, to -1 */
    /* 48 */ s16 lastCount;     /* playerCount since somebody was there, -1 before; not used further */
    /* 4A */ s16 playerCount;
    /* 4C */ s16 joined;        /* one bit per player */
    /* 4E */ s16 started;
    /* 50 */ struct TextObj *text;
    /* 54 */ struct WinFrame *window;
    /* 58 */ s32 timer;
    /* 5C */ s32 left;
    /* 60 */ s32 right;
    /* 64 */ s32 top;
    /* 68 */ s32 bottom;
    /* 6C */ s32 badVersionTime;
    /* 70 */ s32 badVersion;
    /* 74 */ s32 badGameTime;
    /* 78 */ s32 badGame;
    /* 7C */ u8 name[12];
    /* 88 */ struct LobbyPacket in[4];
    /* B8 */ struct LobbyPacket own;
};

struct LinkXfer {
    s32 size;
    s32 pos;                    /* -1: the name is compared first */
    u8 *src;
    u8 *dst[LINK_PLAYERS];
    u8 name[12];
};

extern struct LinkLobby *gLinkLobby;

void link_lobby_exchange(void);
void link_lobby_check_players(void);
void link_lobby_check_start(void);
void link_lobby_text_update(void);
void link_lobby_draw(void);
s32 link_lobby_player_joined(s32 player);
s32 link_lobby_is_full_enough(void);
void link_error_box_text_update(void);

#endif
