/* Link cable: players, packets, comparing words and strings */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"
#include "voxel_util.h"
#include "voxel_link.h"

#define REG_SIOCNT REG16(0x04000128)
#define REG_SIOCNT32 REG32(0x04000128)
#define REG_RCNT REG16(0x04000134)
#define REG_TM3CNT REG16(0x0400010E)
#define REG_TM3 REG32(0x0400010C)
#define REG_SIOMLT_SEND REG16(0x0400012A)
#define REG_IE REG16(0x04000200)
#define REG_IF REG16(0x04000202)
#define INTR_VECTOR REG32(0x03007FFC)

#define IE_TIMER3 0x40
#define IE_SERIAL 0x80

/* SIOCNT in the multiplayer mode */
struct SioMulti {
    u16 baud : 2;
    u16 slave : 1;
    u16 ready : 1;
    u16 id : 2;
    u16 error : 1;
    u16 busy : 1;
    u16 data : 4;
    u16 mode : 2;
    u16 irq : 2;
    u16 rest : 16;
};

#define REG_SIOMULTI (*(volatile struct SioMulti *)0x04000128)

#define CpuFill16(value, dst, size)                          \
    {                                                        \
        vu16 fill = value;                                   \
        CpuSet((void *)&fill, dst, CPU_FILL | (size) / 2);   \
    }

extern const u32 gLinkPlayerLostBits[LINK_PLAYERS];     /* in Link.present */
extern const u32 gLinkPlayerSeenBits[LINK_PLAYERS];     /* in Link.status */
extern const s8 gLinkIrqSlots[];
extern void (*gLinkIrqHandlers[13])(void);
extern void (*gIrqHandlers[13])(void);

extern const u8 gLinkIntrCode[];
extern const u8 gLinkIntrCodeEnd[];
extern const u8 gLinkTransferCode[];
extern const u8 gLinkTransferCodeEnd[];
extern void link_transfer_intr(void);
extern void link_intr(void);

extern void mem_unlock(void *p);
extern int strcmp(const char *a, const char *b);
extern void frame_wait(void);
extern void int_to_string(u8 *dst, s32 n);

void link_start(void)
{
    u32 i;

    CpuFill16(0, gLink->buffer, 16);
    REG_IME = 0;
    gLink->magic = LINK_MAGIC;
    gLink->playerCount = LINK_PLAYERS;
    gLink->locked = 0;
    gLink->sendPacket = gLink->sendQueue;
    for (i = 0; i < gLink->playerCount; i++)
        gLink->recvPackets[i] = &gLink->recvQueue[i * LINK_QUEUE];
    gLink->recvPos = 10;
    gLink->sendPos = 10;
    gLink->savedIntrVector = INTR_VECTOR;
    gLink->savedIE = REG_IE;
    gLinkIrqHandlers[0] = (void (*)(void))(gLink->intrTransfer + 1);
    gLinkIrqHandlers[1] = gIrqHandlers[0];
    gLinkIrqHandlers[2] = gIrqHandlers[2];
    gLinkIrqHandlers[3] = gIrqHandlers[1];
    gLinkIrqHandlers[4] = gIrqHandlers[8];
    gLinkIrqHandlers[5] = gIrqHandlers[9];
    gLinkIrqHandlers[6] = gIrqHandlers[10];
    gLinkIrqHandlers[7] = gIrqHandlers[11];
    gLinkIrqHandlers[8] = gIrqHandlers[12];
    gLinkIrqHandlers[9] = gIrqHandlers[3];
    gLinkIrqHandlers[10] = gIrqHandlers[4];
    gLinkIrqHandlers[11] = gIrqHandlers[5];
    gLinkIrqHandlers[12] = gIrqHandlers[6];
    REG_RCNT = 0;
    REG_SIOCNT32 = 0x2000;
    REG_SIOCNT |= 0x4003;
    INTR_VECTOR = (u32)gLink->intrMain;
    REG_IE |= IE_SERIAL;
    REG_IME = 1;
}

void link_free(void)
{
    if (gLink == NULL)
        return;
    mem_unlock(gLink->intrMain);
    heap_free(gLink->intrMain);
    mem_unlock(gLink->intrTransfer);
    heap_free(gLink->intrTransfer);
    mem_unlock(gLink->sendQueue);
    heap_free(gLink->sendQueue);
    mem_unlock(gLink->recvPackets);
    heap_free(gLink->recvPackets);
    mem_unlock(gLink->buffer);
    heap_free(gLink->buffer);
    mem_unlock(gLink->recvQueue);
    heap_free(gLink->recvQueue);
    mem_unlock(gLink);
    heap_free(gLink);
    gLink = NULL;
}

void link_lock_players(s32 count)
{
    gLink->present &= ((1 << count) - 1) << 4;
    gLink->playerCount = count;
    gLink->status = 0;
    gLink->errors = 0;
    gLink->locked = 1;
}

s32 link_player_present(s32 player)
{
    if (gLink->present & (0x10 << player))
        return 1;
    return 0;
}

/* Every vblank: takes one frame of every player from the queues and puts ours into the
   send queue. -> bits: 1 only some players sent a frame, 2 nobody did, 0 a frame is there */
s32 link_vblank(void)
{
    u32 read[LINK_PLAYERS];
    s32 result, i;
    u32 mine, missing;

    if (!gLink->doneBefore)
        result = gLink->result;
    else
        result = 0;
    gLink->done = 0;
    if (!gLink->haveFrame)
        gLink->result = 0;
    if (!gLink->connected) {
        if (gLink->transfers != 0) {
            gLink->connected = 1;
        } else {
            gLink->result = 0;
            return 0;
        }
    }
    gLink->errors |= gLink->status;
    REG_IME = 0;
    if (gLink->transfers != 0) {
        if (!(gLink->present & 0x10) || gLink->isMaster) {
            if (gLink->lastTransfers == gLink->transfers)
                gLink->status |= 0x10;
            else
                gLink->status &= ~0x10;
        } else {
            if (gLink->gotTransfer == 0)
                gLink->status |= 0x10;
            else
                gLink->status &= ~0x10;
        }
        gLink->gotTransfer = 0;
        gLink->lastTransfers = gLink->transfers;
        if (!gLink->haveFrame) {
            missing = 0xF;
            mine = 1 << gLink->myId;
            for (i = 0; i < gLink->playerCount; i++) {
                read[i] = gLink->read[i];
                if (read[i] < gLink->received[i])
                    read[i]++;
                else if (gLink->present & (0x10 << i))
                    missing ^= 1 << i;
                else
                    gLink->read[i] = gLink->received[i];
            }
            if (!(missing & mine)) {
                gLink->result |= 2;
                gLink->done = 1;
            } else if (missing == 0xF) {
                for (i = 0; i < gLink->playerCount; i++) {
                    gLink->read[i] = read[i];
                    gLink->in[i] = gLink->recvQueue[i * LINK_QUEUE + (read[i] & (LINK_QUEUE - 1))];
                }
            } else {
                gLink->result |= 1;
            }
        }
        if (gLink->done == 0) {
            if (gLink->haveFrame || result)
                gLink->out.flags |= 8;
            else
                gLink->out.flags &= ~8;
            if (!(gLink->status & 0x10))
                gLink->queued++;
            gLink->sendQueue[gLink->queued & (LINK_QUEUE - 1)] = gLink->out;
        }
    }
    REG_IME = 1;
    if (gLink->isMaster) {
        REG_TM3CNT = 0;
        REG_TM3 = 0xC0A4FB;
        gLink->sendPos = 0;
        if (gLink->sent < gLink->queued)
            gLink->sent++;
        else if (gLink->done == 0)
            gLink->sendPacket->flags |= 8;
        gLink->sendPacket = &gLink->sendQueue[gLink->sent & (LINK_QUEUE - 1)];
        REG_SIOMLT_SEND = 0xF001;
        REG_SIOCNT |= 0x80;
    }
    if (gLink->holdFrames)
        gLink->haveFrame = 1;
    gLink->doneBefore = gLink->done;
    return gLink->result;
}

void link_recv(void *buf, u32 size, s32 player)
{
    CpuSet(&gLink->in[player], buf, size / 2 & 0x1FFFFF);
    if (!link_checksum_ok(&gLink->in[player], 16, gLink->in[player].checksum)
     && (gLink->present & (0x10 << player)))
        gLink->status |= 8;
}

u32 link_player_count(void)
{
    if (gLink->locked)
        return gLink->playerCount;
    return 0;
}

/* -> 1 when every player sent the same string; counts the mismatches at our own turn */
s32 link_exchange_string(const u8 *str)
{
    s32 same;
    s32 i;
    u8 got[20];
    u8 *buf;
    u8 *end;
    end = &gLink->buffer[strlen_w(str, 0)];     /* not used */
    strlen_w(str, 0);
    buf = gLink->buffer;
    strcpy_w(buf, 0, str, 0);
    link_send(buf);
    same = 0;
    for (i = 0; i < gLink->playerCount; i++) {
        link_recv(buf, 16, i);
        strcpy_w(got, 0, buf, 0);
        if (strcmp(got, str) == 0)
            same++;
    }
    if (same == gLink->playerCount)
        return 1;
    return 0;
}

s32 link_sync_name_strict(const u8 *name)
{
    s32 failed = 0;
    s32 i = 8;

    if (link_get_errors()) {
        failed = 1;
    } else {
        link_reset_sync();
        while (!link_exchange_string(name)) {
            frame_wait();
            if (link_get_errors() || --i == 0) {
                failed = 1;
                break;
            }
        }
    }
    return failed;
}

/* A string and a word of every player; the words are 0 unless all strings are the same */
s32 link_exchange_word(const u8 *str, u32 word, u32 *words)
{
    u8 got[20];
    u32 gotWords[LINK_PLAYERS];
    s32 same, i;
    u8 *buf;

    strlen_w(str, 0);
    buf = gLink->buffer;
    strcpy_w(buf, 0, str, 0);
    *(u32 *)(buf + 12) = word;
    link_send(buf);
    same = 0;
    for (i = 0; i < gLink->playerCount; i++) {
        link_recv(buf, 16, i);
        strcpy_w(got, 0, buf, 0);
        if (strcmp(got, str) == 0)
            same++;
        gotWords[i] = *(u32 *)(buf + 12);
    }
    if (same == gLink->playerCount) {
        words[0] = gotWords[0];
        words[1] = gotWords[1];
        words[2] = gotWords[2];
        words[3] = gotWords[3];
        return 1;
    }
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
    return 0;
}

/* A new player counts after five answers in a row -> 1 if the player is there */
s32 link_player_check(s32 player)
{
    s32 there = 0;
    u32 present = gLinkPlayerLostBits[player];
    u32 silent = gLinkPlayerSeenBits[player];

    if (!(gLink->present & present)) {
        if (!(gLink->status & silent)) {
            gLink->steady[player]++;
            if (gLink->steady[player] > 4) {
                there = 1;
                gLink->present |= present;
            }
        } else {
            gLink->steady[player] = 0;
        }
    } else {
        if (gLink->status & silent) {
            gLink->present &= ~present;
            gLink->steady[player] = 0;
        } else {
            there = 1;
        }
    }
    return there;
}

/* Counts the players that are there */
#define LINK_CHECK_ALL(count) \
    if (gLink->status & 0x11) { \
        gLink->present = 0; \
        gLink->steady[0] = 0; \
        gLink->steady[1] = 0; \
        gLink->steady[2] = 0; \
        gLink->steady[3] = 0; \
        gLink->status |= 0xE0; \
    } else { \
        gLink->present |= 0x10; \
        count = link_player_check(1) + 1; \
        count += link_player_check(2); \
        count += link_player_check(3); \
    }

s32 link_poll_players(void)
{
    struct SioMulti sio;
    s32 count;

    link_detect_role();
    if (!gLink->connected)
        return 0;
    sio = REG_SIOMULTI;
    gLink->myId = sio.id;
    if (sio.slave == 0 && !gLink->isMaster && gLink->transfers == 0) {
        gLink->isMaster = 1;
        link_master_timer_start();
    } else if (gLink->isMaster && sio.id != 0) {
        REG_IME = 0;
        REG_IE &= ~IE_TIMER3;
        REG_IE |= IE_SERIAL;
        REG_SIOCNT |= 0x4000;
        gLink->isMaster = 0;
        REG_IME = 1;
    }
    if (gLink->isMaster)
    {
        count = 0;
        if (gLink->transfers != 0) {
            LINK_CHECK_ALL(count);
        }
    } else {
        count = 0;
        if (gLink->transfers > 4) {
            LINK_CHECK_ALL(count);
        }
    }
    return count;
}

/* SIOCNT ready and no error: master or slave */
s32 link_detect_role(void)
{
    if (!gLink->connected) {
        struct SioMulti sio = REG_SIOMULTI;

        if (!sio.ready || sio.busy)
            return 0;
        gLink->connected = 1;
        if (!sio.slave) {
            gLink->isMaster = 1;
            link_master_timer_start();
        } else {
            gLink->isMaster = 0;
            link_slave_start();
        }
        gLink->myId = sio.id;
    }
    return 1;
}

/* Returns the handler that was there */
void (*link_irq_set_handler(s32 idx, void (*handler)(void)))(void)
{
    s32 slot = gLinkIrqSlots[idx];
    void (*old)(void) = gLinkIrqHandlers[slot];

    gLinkIrqHandlers[slot] = handler;
    return old;
}

s32 link_is_open(void)
{
    if (gLink)
        return 1;
    return 0;
}

void link_init(void)
{
    u32 size;
    u32 size2;

    if (gLink)
        return;
    gLink = heap_alloc(sizeof(struct Link), MEM_CLEAR | MEM_IWRAM | MEM_LOCKED);
    gLink->magic = LINK_MAGIC;
    gLink->recvPackets = heap_alloc(LINK_PLAYERS * sizeof(struct LinkPacket *), MEM_CLEAR | MEM_IWRAM | MEM_LOCKED);
    gLink->buffer = heap_alloc(16, MEM_CLEAR | MEM_LOCKED);
    gLink->sendQueue = heap_alloc(LINK_QUEUE * sizeof(struct LinkPacket), MEM_CLEAR | MEM_IWRAM | MEM_LOCKED);
    gLink->recvQueue = heap_alloc(LINK_PLAYERS * (LINK_QUEUE + 1) * sizeof(struct LinkPacket), MEM_CLEAR | MEM_LOCKED);
    size = (u32)gLinkTransferCodeEnd - (u32)link_transfer_intr;
    gLink->intrTransfer = heap_alloc(size, MEM_IWRAM | MEM_LOCKED);
    size2 = (u32)gLinkIntrCodeEnd - (u32)gLinkIntrCode;
    gLink->intrMain = heap_alloc(size2, MEM_IWRAM | MEM_LOCKED);
    CpuSet(link_intr, gLink->intrMain, (size2 / 4 & 0x1FFFFF) | CPU_32BIT);
    CpuSet(gLinkTransferCode, gLink->intrTransfer, (size / 4 & 0x1FFFFF) | CPU_32BIT);
}

void link_slave_start(void)
{
}

s32 link_checksum_ok(const void *data, s32 size, u8 sum)
{
    if (sum == link_checksum(data, size))
        return 1;
    return 0;
}

/* 0 equal, 1 no "RSV", 2 another game, 3 another version */
s32 link_compare_signature(const u8 *own, const u8 *other)
{
    if (own[0] != 'R' || own[1] != 'S' || own[2] != 'V' || other[0] != 'R' || other[1] != 'S' || other[2] != 'V')
        return 1;
    if (own[3] != other[3] || own[4] != other[4] || own[5] != other[5] || own[6] != other[6])
        return 2;
    if (own[7] != other[7])
        return 3;
    return 0;
}

struct LinkXfer {
    s32 size;
    s32 pos;                    /* -1 until everybody sent the name */
    u8 *src;
    u8 *dst[4];
    u8 name[1];
};

/* Sends the next word -> 1 when done */
s32 link_xfer_update(struct LinkXfer *xfer)
{
    u8 name[6];
    u32 words[LINK_PLAYERS];
    s32 i, n, left;
    u32 count;
    u8 *src, *dst;

    name[0] = 'B';
    name[1] = 'T';
    name[2] = '0';
    name[3] = '0';
    name[4] = '0';
    name[5] = 0;
    if (xfer->pos == -1) {
        if (link_exchange_string(xfer->name))
            xfer->pos = 0;
        return 0;
    }
    n = xfer->pos;
    int_to_string(&name[2], n);
    if (link_exchange_word(name, *(u32 *)(xfer->src + xfer->pos), words)) {
        for (i = 0; i < LINK_PLAYERS; i++) {
            if (xfer->dst[i]) {
                src = (u8 *)&words[i];
                dst = xfer->dst[i] + xfer->pos;
                left = xfer->size - xfer->pos;
                count = 4;
                if (left > 4)       /* should be < */
                    count = left;
                while (count-- != 0)
                    *dst++ = *src++;
            }
        }
        xfer->pos += 4;
    }
    if (xfer->pos < xfer->size)
        return 0;
    return 1;
}

s32 link_is_my_id(s32 *id)
{
    return *id == link_my_id();
}

#endif
