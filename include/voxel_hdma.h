#ifndef VOXEL_HDMA_H
#define VOXEL_HDMA_H

#include "types.h"

/* A register block that H-blank DMA rewrites on every line, from one of two buffers */
struct VoxelHdmaSlot {
    u16 *buffers[2];
    u16 *display;
    u16 *draw;
    vu16 *reg;
    s32 width;                  /* halfwords per line */
    struct Dma *dma;
    u8 lock;
    u8 stopped;
    u8 noBuffers;
};

#define HDMA_SLOTS 2

extern struct VoxelHdmaSlot gHdmaSlots[HDMA_SLOTS];

void hdma_reset(void);
void hdma_open(s32 idx, s32 width, vu16 *reg, s32 memFlags, s32 twoBuffers);
void hdma_close(s32 idx);
void hdma_swap(struct VoxelHdmaSlot *slot);
void hdma_stop(s32 idx);
s32 hdma_active(s32 idx);
void hdma_lock(s32 idx);
void hdma_unlock(s32 idx);

#endif
