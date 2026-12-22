/* Link cable: memory and the interrupt code in RAM */
#include "gba.h"
#include "link.h"

/* The size of link_transfer_intr; the difference of its labels is only stored */
#ifdef VERSION_PROTO
#define LINK_INTR_SIZE 0x1E8
#else
#define LINK_INTR_SIZE 0x1F0
#endif

extern u8 gLinkIntrCode[];
extern const u8 link_transfer_intr[];
extern const u8 link_transfer_intr_end[];
extern void *mem_alloc(s32 size, u8 flags);

void link_alloc(void)
{
    volatile s32 size;

    if (!gLink) {
        struct Link *link = mem_alloc(sizeof(struct Link), 0xE);

        link->magic = LINK_MAGIC;
        gLink = link;
        gLink->recvPackets = mem_alloc(sizeof(struct LinkPacket *) * LINK_PLAYERS, 0xE);
        gLink->buffer = mem_alloc(16, 0xA);
        gLink->sendQueue = mem_alloc(sizeof(struct LinkPacket) * LINK_QUEUE, 0xE);
        gLink->recvQueue = mem_alloc(sizeof(struct LinkPacket) * (LINK_QUEUE * LINK_PLAYERS + 4), 0xA);
        size = (u32)link_transfer_intr_end - (u32)link_transfer_intr;
        CpuSet((void *)((u32)link_transfer_intr & ~1), gLinkIntrCode, CPU_32BIT | LINK_INTR_SIZE / 4);
        size;
#ifndef VERSION_PROTO
        link_reset();
#endif
    }
}
