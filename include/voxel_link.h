#ifndef VOXEL_LINK_H
#define VOXEL_LINK_H

#include "types.h"

#define LINK_PLAYERS 4
#define LINK_QUEUE 8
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
    /* 54 */ u32 lastFlags[LINK_PLAYERS];
    /* 64 */ s32 gotTransfer;
    /* 68 */ u8 isMaster;
    /* 6C */ struct LinkPacket out;
    /* 80 */ struct LinkPacket in[LINK_PLAYERS];
    /* D0 */ u8 *buffer;
    /* D4 */ u32 errors;          /* status bits since link_get_errors */
    /* D8 */ u32 savedIntrVector;
    /* DC */ u16 savedIE;
    /* E0 */ s32 holdFrames;    /* a received frame stays until link_ack_frame */
    /* E4 */ u8 result;
    /* E5 */ volatile u8 haveFrame;
    /* E6 */ u8 connected;
    /* E7 */ u8 myId;
    /* E8 */ void (*intrMain)(void);        /* copies in RAM */
    /* EC */ u8 *intrTransfer;
    /* F0 */ u32 present;       /* 0x10 << player */
    /* F4 */ u32 lastTransfers;
    /* F8 */ u8 doneBefore;     /* .done of the last vblank */
    /* F9 */ u8 steady[LINK_PLAYERS];   /* transfers in a row that a new player answered */
    /* FD */ u8 locked;         /* the number of players is final */
};

extern struct Link *gLink;

void link_reset_sync(void);
void link_free(void);
void link_lock_players(s32 count);
s32 link_first_two_ok(void);
s32 link_player_present(s32 player);
s32 link_player_check(s32 player);
s32 link_poll_players(void);
s32 link_detect_role(void);
void link_master_timer_start(void);
void link_slave_start(void);
s32 link_vblank(void);
void link_recv(void *buf, u32 size, s32 player);
void link_send(const void *buf);
u8 link_checksum(const void *data, s32 size);
s32 link_checksum_ok(const void *data, s32 size, u8 sum);
u32 link_my_id(void);
u32 link_player_count(void);
u32 link_get_errors(void);
void link_ack_frame(void);
void link_frame_hold_on(void);
void link_frame_hold_off(void);
s32 link_exchange_string(const u8 *str);
s32 link_sync_name_strict(const u8 *name);
s32 link_exchange_word(const u8 *str, u32 word, u32 *words);
s32 link_compare_signature(const u8 *own, const u8 *other);

#endif
