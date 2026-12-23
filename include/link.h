#ifndef LINK_H
#define LINK_H

#include "types.h"

#define LINK_PLAYERS 4
#ifdef VERSION_PROTO
#define LINK_QUEUE 8
#else
#define LINK_QUEUE 16
#endif
#define LINK_MAGIC 0xC0DEF00D

struct LinkPacket {
    u8 data[16];
    u8 checksum;
    u8 flags;                   /* 1: flips with every transfer, 8: nothing new */
    u16 unk12;
};

struct Link {
    /* 00 */ u32 magic;
    /* 04 */ u32 queued;        /* frames put into the send queue */
    /* 08 */ u32 sent;
    /* 0C */ u32 received[LINK_PLAYERS];
    /* 1C */ u32 read[LINK_PLAYERS];
    /* 2C */ u32 playerCount;
    /* 30 */ struct LinkPacket *sendQueue;
    /* 34 */ struct LinkPacket *recvQueue;      /* LINK_QUEUE for each player */
    /* 38 */ struct LinkPacket *sendPacket;
    /* 3C */ s32 sendPos;
    /* 40 */ struct LinkPacket **recvPackets;
    /* 44 */ s32 recvPos;
    /* 48 */ u32 transfers;
    /* 4C */ s32 done;
    /* 50 */ u32 status;        /* 8 checksum, 0x10 send queue late, 0x20 << n player n + 1 silent */
    /* 54 */ u32 lastFlags[LINK_PLAYERS]; /* LinkPacket.flags of the last packets, not kept for player 1 */
    /* 64 */ s32 gotTransfer;    /* slaves: set by link_transfer_intr, cleared once a frame */
    /* 68 */ u8 isMaster;
    /* 6C */ struct LinkPacket out;
    /* 80 */ struct LinkPacket in[LINK_PLAYERS];
    /* D0 */ u8 *buffer;
    /* D4 */ u32 errors;          /* status bits since link_get_errors */
    /* D8 */ u32 savedIntrVector;
    /* DC */ u16 savedIE;
    /* E0 */ s32 holdFrames;    /* a received frame stays until link_ack_frame */
    /* E4 */ u8 result;
    /* E5 */ volatile s8 haveFrame;
    /* E6 */ u8 connected;
    /* E7 */ u8 myId;
    /* E8 */ u32 present;       /* 0x10 << player */
    /* EC */ u32 lastTransfers;
    /* F0 */ u8 doneBefore;     /* .done of the last vblank */
    /* F1 */ u8 steady[LINK_PLAYERS];   /* transfers in a row that a new player answered */
    /* F5 */ u8 locked;         /* the number of players is final */
};

/* Keys of the console and of every linked player */
struct LinkKeys {
    vu16 held;
    vu16 pressed;
    u8 noReset;
    u8 noLinkReset;
    vu16 unk6[10];             /* 0xFFFF; like the next two only set, by link_keys_clear */
    u16 unk1A;
    u16 unk1C;
    u16 playerHeld[4];
    u16 playerPressed[4];
    u16 anyHeld;
    u16 anyPressed;
};

extern struct Link *gLink;
extern struct LinkKeys gKeysHeld;

void link_start(void);
void link_stop(void);
void link_frame_hold_on(void);
void link_frame_hold_off(void);
s32 link_sync_name(const u8 *name);
void link_reset_sync(void);
void link_reset(void);
void link_player_reset(s32 player);
void link_master_timer_start(void);
s32 link_player_check(s32 player);
s32 link_vblank(void);
void link_recv(void *buf, u32 size, s32 player);
void link_send(const void *buf);
u32 link_my_id(void);
u32 link_player_count(void);
u32 link_get_errors(void);
void link_ack_frame(void);
#ifdef VERSION_PROTO
s32 link_exchange_string(const u8 *str);
#else
s32 link_exchange_string(const u8 *str, s32 *mismatches);
#endif
s32 link_exchange_word(const u8 *str, u32 word, u32 *words);

#endif
