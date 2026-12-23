#ifndef HDMA_H
#define HDMA_H

#include "types.h"

/* A register block that H-blank DMA rewrites on every line, from one of two buffers */
struct HdmaSlot {
    u16 *display;
    u16 *draw;
    vu16 *reg;
    s32 width;          /* halfwords per line */
    struct Dma *dma;
    u8 lock;
    u8 stopped;
    u8 unk16;           /* only set to 0 */
    u16 *buffers[2];
    u8 noBuffers;
    u8 swapDelay;       /* vblanks until the buffers are exchanged, 0 = no request */
};

extern struct HdmaSlot gHdmaSlots[3];

void hdma_swap_buffers(struct HdmaSlot *slot);
void hdma_open(s32 idx, s32 width, vu16 *reg, s32 memFlags, s32 twoBuffers);
void hdma_close(s32 idx);
void hdma_request_swap(s32 idx);
void hdma_stop(s32 idx);
void hdma_reset(void);
void hdma_lock(s32 idx);
void hdma_unlock(s32 idx);
s32 hdma_is_locked(s32 idx);

#endif
