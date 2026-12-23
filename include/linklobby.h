#ifndef LINKLOBBY_H
#define LINKLOBBY_H

/* "Waiting for players" box */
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

extern struct LinkLobby *gLinkLobby;

#endif
