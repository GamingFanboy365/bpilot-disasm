/* H-blank DMA slots */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"
#include "voxel_hdma.h"

#define LINES 160

extern vu16 gHdmaNullReg[];
extern s32 gHdmaUnused;

extern void hdma_slot_start(struct VoxelHdmaSlot *slot);
extern void dma_channel_abort(struct Dma *dma);

void hdma_init(void)
{
    gHdmaSlots[0].dma = (struct Dma *)0x040000B0;
    gHdmaSlots[1].dma = (struct Dma *)0x040000C8;
    gHdmaSlots[0].stopped = 1;
    gHdmaSlots[1].stopped = 1;
    hdma_reset();
}

void hdma_reset(void)
{
    s32 i;

    for (i = 0; i < HDMA_SLOTS; i++) {
        hdma_stop(i);
        gHdmaSlots[i].draw = NULL;
        gHdmaSlots[i].display = NULL;
        gHdmaSlots[i].buffers[0] = NULL;
        gHdmaSlots[i].buffers[1] = NULL;
        gHdmaSlots[i].reg = gHdmaNullReg;
        gHdmaSlots[i].width = 10;
        gHdmaSlots[i].stopped = 1;
    }
    gHdmaUnused = 0;
}

/* memFlags -1: no buffers, the caller sets display and draw */
void hdma_open(s32 idx, s32 width, vu16 *reg, s32 memFlags, s32 twoBuffers)
{
    struct VoxelHdmaSlot *slot = &gHdmaSlots[idx];

    if (memFlags == -1) {
        slot->noBuffers = 1;
    } else {
        slot->noBuffers = 0;
        slot->buffers[0] = heap_alloc(width * LINES * 2, memFlags);
        if (twoBuffers)
            slot->buffers[1] = heap_alloc(width * LINES * 2, memFlags);
        else
            slot->buffers[1] = slot->buffers[0];
        slot->display = slot->buffers[0];
        slot->draw = slot->buffers[1];
    }
    slot->width = width;
    slot->reg = reg;
    slot->stopped = 0;
    slot->lock = 0;
}

void hdma_close(s32 idx)
{
    struct VoxelHdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->buffers[1] != slot->buffers[0])
        mem_free_checked(slot->buffers[1]);
    mem_free_checked(slot->buffers[0]);
    slot->draw = NULL;
    slot->buffers[0] = NULL;
    slot->buffers[1] = NULL;
}

void hdma_swap(struct VoxelHdmaSlot *slot)
{
    if (slot->draw == slot->buffers[0]) {
        slot->display = slot->buffers[0];
        slot->draw = slot->buffers[1];
    } else {
        slot->display = slot->buffers[1];
        slot->draw = slot->buffers[0];
    }
}

void hdma_vblank(void)
{
    s32 i;

    for (i = 0; i < HDMA_SLOTS; i++) {
        struct VoxelHdmaSlot *slot = &gHdmaSlots[i];

        if (slot->draw) {
            hdma_swap(slot);
            hdma_slot_start(slot);
        }
    }
}

void hdma_stop(s32 idx)
{
    struct VoxelHdmaSlot *slot = &gHdmaSlots[idx];

    if (!slot->stopped)
        dma_channel_abort(slot->dma);
    slot->stopped = 1;
}

s32 hdma_active(s32 idx)
{
    struct VoxelHdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->draw)
        return 1;
    return 0;
}

void hdma_lock(s32 idx)
{
    struct VoxelHdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->lock != 0xFF)
        slot->lock++;
}

void hdma_unlock(s32 idx)
{
    struct VoxelHdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->lock)
        slot->lock--;
}

/* The same two values on every line, for a window column */
void hdma_fill_column(struct VoxelHdmaSlot *slot, s32 column, s32 a, s32 b)
{
    u16 *p = &slot->draw[column * 2];
    s32 width = slot->width;
    s32 i;

    for (i = 0; i < LINES; i++) {
        p[0] = a;
        p[1] = b;
        p += width;
    }
}
#endif
