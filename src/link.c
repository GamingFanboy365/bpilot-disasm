/* Link cable: set-up, players, packets, comparing words and strings */
#include "gba.h"
#include "link.h"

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

#define CpuFill16(value, dst, size) \
{ \
    vu16 fill = value; \
    CpuSet((void *)&fill, dst, CPU_FILL | (size) / 2); \
}

extern const u32 gLinkPlayerLostBits[LINK_PLAYERS];     /* in Link.present */
extern const u32 gLinkPlayerSeenBits[LINK_PLAYERS];     /* in Link.status */
extern u8 gLinkIntrCode[];
extern void link_transfer_intr(void);

extern void *mem_alloc(s32 size, u8 flags);
extern void mem_unlock(void *p);
extern void mem_free(void *p);
extern void intr_set_handler(s32 idx, void (*fn)(void));
extern u8 link_checksum(const void *data, s32 size);
extern s32 strlen_w(const u8 *str, s32 start);
extern s32 strcpy_w(u8 *dst, s32 dstStart, const u8 *src, s32 srcStart);
extern int strcmp(const char *a, const char *b);
extern void frame_wait(void);
extern void int_to_string(u8 *dst, s32 n);

void link_start(void)
{
    void (*handler)(void);
#ifdef VERSION_PROTO
    u32 i;
#endif

    CpuFill16(0, gLink->buffer, 16);
    REG_IME = 0;
    gLink->magic = LINK_MAGIC;
    gLink->playerCount = LINK_PLAYERS;
    gLink->locked = 0;
#ifdef VERSION_PROTO
    gLink->present = 0;
    gLink->queued = 0;
    gLink->sent = 0;
    for (i = 0; i < LINK_PLAYERS; i++) {
        gLink->received[i] = 0;
        gLink->read[i] = 0;
    }
    gLink->lastTransfers = 0;
    gLink->errors = 0;
    gLink->transfers = 0;
    gLink->done = 0;
    gLink->doneBefore = 0;
    gLink->status = 0;
    for (i = 0; i < LINK_PLAYERS; i++)
        gLink->lastFlags[i] = 0;
    gLink->gotTransfer = 0;
    gLink->isMaster = 0;
    gLink->holdFrames = 0;
    gLink->result = 0;
    gLink->haveFrame = 0;
    gLink->connected = 0;
    gLink->myId = 0;
    for (i = 0; i < LINK_PLAYERS; i++)
        gLink->steady[i] = 0;
    gLink->sendPacket = gLink->sendQueue;
    for (i = 0; i < gLink->playerCount; i++)
        gLink->recvPackets[i] = &gLink->recvQueue[i * LINK_QUEUE];
    gLink->recvPos = 10;
    gLink->sendPos = 10;
#else
    gLink->transfers = 0;
    gLink->done = 0;
    gLink->present = 0;
    gLink->lastTransfers = 0;
    gLink->errors = 0;
    gLink->doneBefore = 0;
    gLink->status = 0;
    gLink->gotTransfer = 0;
    gLink->isMaster = 0;
    gLink->holdFrames = 0;
    gLink->result = 0;
    gLink->haveFrame = 0;
    gLink->connected = 0;
    gLink->myId = 0;
#endif
    gLink->savedIntrVector = INTR_VECTOR;
    gLink->savedIE = REG_IE;
    handler = (void (*)(void))((u32)gLinkIntrCode | 1);
    intr_set_handler(7, handler);
    intr_set_handler(6, handler);
    REG_RCNT = 0;
    REG_SIOCNT32 = 0x2000;
    REG_SIOCNT |= 0x4003;
    REG_IE |= IE_SERIAL;
    REG_IME = 1;
}

void link_reset_sync(void)
{
    gLink->holdFrames = 0;
    gLink->status = 0;
    gLink->errors = 0;
    gLink->haveFrame = 0;
    gLink->result = 0;
}

void link_reset(void)
{
    s32 i;

    link_reset_sync();
    gLink->queued = 0;
    gLink->sent = 0;
    for (i = 0; i < LINK_PLAYERS; i++) {
        gLink->received[i] = 0;
        gLink->read[i] = 0;
    }
    for (i = 0; i < LINK_PLAYERS; i++)
        gLink->lastFlags[i] = 0;
    for (i = 0; i < LINK_PLAYERS; i++)
        gLink->steady[i] = 0;
    gLink->sendPacket = gLink->sendQueue;
    for (i = 0; i < gLink->playerCount; i++)
        gLink->recvPackets[i] = &gLink->recvQueue[i * LINK_QUEUE];
    gLink->recvPos = 10;
    gLink->sendPos = 10;
}

void link_player_reset(s32 player)
{
    gLink->received[player] = 0;
    gLink->read[player] = 0;
    gLink->lastFlags[player] = 0;
    gLink->steady[player] = 0;
    gLink->recvPackets[player] = &gLink->recvQueue[player * LINK_QUEUE];
    CpuFill16(0, &gLink->in[player], sizeof(struct LinkPacket));
    CpuFill16(0, &gLink->recvQueue[player * LINK_QUEUE], sizeof(struct LinkPacket) * LINK_QUEUE);
}

void link_free(void)
{
    if (!gLink)
        return;
    mem_unlock(gLink->sendQueue);
    mem_free(gLink->sendQueue);
    mem_unlock(gLink->recvPackets);
    mem_free(gLink->recvPackets);
    mem_unlock(gLink->buffer);
    mem_free(gLink->buffer);
    mem_unlock(gLink->recvQueue);
    mem_free(gLink->recvQueue);
    mem_unlock(gLink);
    mem_free(gLink);
    gLink = NULL;
}

s32 link_is_allocated(void)
{
    if (gLink)
        return 1;
    return 0;
}

/* The master starts the transfers from timer 3 */
void link_master_timer_start(void)
{
    REG_IME = 0;
    REG_IE &= ~IE_SERIAL;
    REG_IE |= IE_TIMER3;
    REG_IME = 1;
    REG_SIOCNT &= ~0x4000;
    REG_TM3CNT = 0;
    REG_IF = IE_SERIAL | IE_TIMER3;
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
#ifndef VERSION_PROTO
            link_player_reset(player);
#endif
        } else {
            there = 1;
        }
    }
    return there;
}

void link_lock_players(s32 count)
{
    gLink->present &= ((1 << count) - 1) << 4;
    gLink->playerCount = count;
    gLink->status = 0;
    gLink->errors = 0;
    gLink->locked = 1;
}

s32 link_first_two_ok(void)
{
    if (gLink->errors & 0x30)
        return 0;
    return 1;
}

s32 link_player_present(s32 player)
{
    if (gLink->present & (0x10 << player))
        return 1;
    return 0;
}

void link_stop(void)
{
    REG_IME = 0;
    INTR_VECTOR = gLink->savedIntrVector;
    REG_IE = gLink->savedIE;
    REG_IME = 1;
}

/* Every vblank: takes one frame of every player from the queues and puts ours into the
   send queue. -> bits: 1 only some players sent a frame, 2 nobody did, 0 a frame is there */
s32 link_vblank(void)
{
    u32 read[LINK_PLAYERS];
    s32 result, i;
    u32 mine, missing;

    result = gLink->doneBefore ? 0 : gLink->result;
    gLink->done = 0;
    if (!gLink->haveFrame || gLink->doneBefore)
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
            } else if (missing != 0xF) {
                gLink->result |= 1;
            } else {
                for (i = 0; i < gLink->playerCount; i++) {
                    gLink->read[i] = read[i];
                    gLink->in[i] = gLink->recvQueue[i * LINK_QUEUE + (read[i] & (LINK_QUEUE - 1))];
                }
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
    u8 checksum;
    u8 sum;

    CpuSet(&gLink->in[player], buf, size / 2 & 0x1FFFFF);
    checksum = gLink->in[player].checksum;
    sum = link_checksum(&gLink->in[player], 16);
    if (checksum != sum
     && (gLink->present & (0x10 << player)))
        gLink->status |= 8;
}

void link_send(const void *buf)
{
    CpuSet(buf, &gLink->out, 16 / 2);
    gLink->out.checksum = link_checksum(buf, 16);
    gLink->out.flags = 0;
}

s32 link_is_master(void)
{
    return gLink->isMaster;
}

u32 link_my_id(void)
{
    return gLink->myId;
}

u32 link_player_count(void)
{
    if (gLink->locked)
        return gLink->playerCount;
    return 0;
}

u32 link_get_errors(void)
{
    u32 errors = gLink->errors;

    gLink->errors = 0;
    return errors;
}

void link_ack_frame(void)
{
    gLink->haveFrame = 0;
}

void link_frame_hold_on(void)
{
    if (!gLink->holdFrames)
        link_ack_frame();
    gLink->holdFrames = 1;
}

void link_frame_hold_off(void)
{
    if (gLink->holdFrames)
        link_ack_frame();
    gLink->holdFrames = 0;
}

s32 link_frame_hold_get(void)
{
    return gLink->holdFrames;
}

/* Sends a word and tests that players 0 and 1 sent the same */
s32 link_word_equal(u32 word)
{
    u32 *buf = (u32 *)gLink->buffer;
    u32 a, b;

    *buf = word;
    link_send(buf);
    link_recv(buf, 16, 0);
    a = *buf;
    link_recv(buf, 16, 1);
    b = *buf;
    if (a == word && b == a)
        return 1;
    return 0;
}

/* -> 1 when every player sent the same string; counts the mismatches at our own turn */
#ifdef VERSION_PROTO
s32 link_exchange_string(const u8 *str)
#else
s32 link_exchange_string(const u8 *str, s32 *mismatches)
#endif
{
    u8 got[20];
    s32 len, same, i;
    u8 *buf;

    strlen_w(str, 0);
    len = strlen_w(str, 0);
    buf = gLink->buffer;
    strcpy_w(buf, 0, str, 0);
    link_send(buf);
    same = 0;
    for (i = 0; i < gLink->playerCount; i++) {
        link_recv(buf, 16, i);
        buf[len] = 0;
        strcpy_w(got, 0, buf, 0);
        if (strcmp(got, str) == 0)
            same++;
#ifndef VERSION_PROTO
        else if (mismatches && gLink->myId == i)
            (*mismatches)++;
#endif
    }
    if (same == gLink->playerCount)
        return 1;
    return 0;
}

#ifdef VERSION_PROTO
#define LINK_SAME_STRING(str) link_exchange_string(str)
#else
#define LINK_SAME_STRING(str) link_exchange_string(str, NULL)
#endif

/* -> 1 on a link error or when the strings still differ after 8 frames */
s32 link_sync_name(const u8 *name)
{
    s32 failed = 0;
#ifdef VERSION_PROTO
    s32 i = 8;
#else
    s32 i;
#endif

    if (link_get_errors()) {
        failed = 1;
    } else {
        link_reset_sync();
#ifndef VERSION_PROTO
        i = 8;
#endif
        for (; i != 0; i--) {
            if (LINK_SAME_STRING(name))
                return failed;
            frame_wait();
            if (link_get_errors())
                break;
        }
        failed = 1;
    }
    return failed;
}

s32 link_sync_name_strict(const u8 *name)
{
    s32 failed = 0;
    s32 i = 8;

    if (link_get_errors()) {
        failed = 1;
    } else {
        for (; i != 0; i--) {
            if (LINK_SAME_STRING(name))
                return failed;
            frame_wait();
            if (link_get_errors())
                break;
        }
        failed = 1;
    }
    return failed;
}

/* A string and a word of every player; the words are 0 unless all strings are the same */
s32 link_exchange_word(const u8 *str, u32 word, u32 *words)
{
    u8 got[20];
    u32 gotWords[LINK_PLAYERS];
    s32 len, same, i;
    u8 *buf;

    len = strlen_w(str, 0);
    buf = gLink->buffer;
    strcpy_w(buf, 0, str, 0);
    *(u32 *)(buf + 12) = word;
    link_send(buf);
    same = 0;
    for (i = 0; i < gLink->playerCount; i++) {
        link_recv(buf, 16, i);
        buf[len] = 0;
        strcpy_w(got, 0, buf, 0);
        if (strcmp(got, str) == 0)
            same++;
        gotWords[i] = *(u32 *)(buf + 12);
    }
    if (same != gLink->playerCount) {
        words[0] = 0;
        words[1] = 0;
        words[2] = 0;
        words[3] = 0;
        return 0;
    }
    words[0] = gotWords[0];
    words[1] = gotWords[1];
    words[2] = gotWords[2];
    words[3] = gotWords[3];
    return 1;
}

s32 link_player_queue_length(s32 player)
{
    return gLink->received[player] - gLink->read[player];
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
        if (LINK_SAME_STRING(xfer->name))
            xfer->pos = 0;
        return 0;
    }
    n = xfer->pos;
#ifndef VERSION_PROTO                   /* there the end of the text is past the buffer from 1000 on */
    while (n > 999)
        n -= 1000;
#endif
    int_to_string(&name[2], n);
    if (link_exchange_word(name, *(u32 *)(xfer->src + xfer->pos), words)) {
        for (i = 0; i < LINK_PLAYERS; i++) {
            if (xfer->dst[i]) {
                src = (u8 *)&words[i];
                dst = xfer->dst[i] + xfer->pos;
                left = xfer->size - xfer->pos;
                if (left <= 4)      /* should be > */
                    left = 4;
                count = left;
                while (count-- != 0)
                    *dst++ = *src++;
            }
        }
        xfer->pos += 4;
    }
    if (xfer->pos >= xfer->size)
        return 1;
    return 0;
}
