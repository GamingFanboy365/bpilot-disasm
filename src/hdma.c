/* H-blank DMA slots */
#include "gba.h"
#include "hdma.h"

#define LINES 160

extern struct Dma *const gHdmaRegs[3];
extern u16 gHdmaNullReg[];

extern void *mem_alloc(s32 size, u8 flags);
extern s32 mem_free_checked(void *p);
extern void hdma_slot_start(struct HdmaSlot *slot);
extern void dma_channel_abort(struct Dma *dma);

/* n < 228 */
void wait_scanlines(s32 n)
{
    s32 start = REG8(0x04000006);
    s32 d;

    do {
        d = REG8(0x04000006) - start;
        if (d < 0)
            d += 228;
    } while (d < n);
}

void hdma_swap_buffers(struct HdmaSlot *slot)
{
    if (slot->draw == slot->buffers[0]) {
        slot->display = slot->buffers[0];
        slot->draw = slot->buffers[1];
    } else {
        slot->draw = slot->buffers[0];
        slot->display = slot->buffers[1];
    }
}

/* memFlags -1: no buffers, the caller sets display and draw */
void hdma_open(s32 idx, s32 width, vu16 *reg, s32 memFlags, s32 twoBuffers)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    if (memFlags != -1) {
        slot->noBuffers = 0;
        slot->buffers[0] = mem_alloc(width * LINES * 2, memFlags);
        if (twoBuffers)
            slot->buffers[1] = mem_alloc(width * LINES * 2, memFlags);
        else
            slot->buffers[1] = slot->buffers[0];
        hdma_swap_buffers(slot);
    } else {
        slot->noBuffers = 1;
    }
    slot->reg = reg;
    slot->width = width;
    slot->stopped = 0;
    slot->lock = 0;
}

void hdma_close(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->buffers[1] != slot->buffers[0])
        mem_free_checked(slot->buffers[1]);
    mem_free_checked(slot->buffers[0]);
    slot->draw = NULL;
    slot->buffers[0] = NULL;
    slot->buffers[1] = NULL;
}

void hdma_vblank(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        struct HdmaSlot *slot = &gHdmaSlots[i];

        if (slot->draw) {
            if (slot->swapDelay && --slot->swapDelay == 0)
                hdma_swap_buffers(slot);
            hdma_slot_start(slot);
        }
    }
}

void hdma_request_swap(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    slot->swapDelay = 1;
}

void hdma_request_swap_late(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    slot->swapDelay = 2;
}

void hdma_stop(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    if (!slot->stopped)
        dma_channel_abort(slot->dma);
    slot->stopped = 1;
}

void hdma_reset(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        hdma_stop(i);
        gHdmaSlots[i].reg = gHdmaNullReg;
        gHdmaSlots[i].width = 10;
        gHdmaSlots[i].draw = NULL;
        gHdmaSlots[i].display = NULL;
        gHdmaSlots[i].buffers[0] = NULL;
        gHdmaSlots[i].buffers[1] = NULL;
        gHdmaSlots[i].stopped = 1;
        gHdmaSlots[i].swapDelay = 0;
        gHdmaSlots[i].unk16 = 0;
    }
}

void hdma_init(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        gHdmaSlots[i].stopped = 1;
        gHdmaSlots[i].dma = gHdmaRegs[i];
    }
    hdma_reset();
}

s32 hdma_active(s32 idx)
{
    if (gHdmaSlots[idx].draw)
        return 1;
    return 0;
}

void hdma_lock(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->lock != 0xFF)
        slot->lock++;
}

void hdma_unlock(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    if (slot->lock != 0)
        slot->lock--;
}

s32 hdma_is_locked(s32 idx)
{
    struct HdmaSlot *slot = &gHdmaSlots[idx];

    return slot->lock != 0;
}

/* The same two values on every line, for a window column */
void hdma_fill_column(struct HdmaSlot *slot, s32 column, s32 a, s32 b)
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
