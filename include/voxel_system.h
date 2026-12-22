#ifndef VOXEL_SYSTEM_H
#define VOXEL_SYSTEM_H

#include "gba.h"

typedef void (*IntrFunc)(void);

struct VoxelKeys {
    vu16 held;
    vu16 pressed;
    u8 noReset;
    u8 bufferOn;
    vu16 buffer[10];            /* the keys of the last frames */
    vu16 readPos;
    vu16 writePos;
};

extern struct VoxelKeys gJoyHeld;
extern u8 gLinkSafeCopy;        /* no DMA */
extern u8 gLinkActive;
extern u8 gWorldPaused;
extern s8 gLanguage;
extern s16 gMusicPauseCount;
extern u32 gVblankCount;
extern u32 gFrameCount;
extern s32 (*gIsqrtFunc)(s32 x);
extern s32 (*gAtan2Func)(s32 y, s32 x);
extern u32 (*gUdivFunc)(u32 num, u32 denom);
extern s32 (*gSdivFunc)(s32 num, s32 denom);
extern void (*gMemCopyFunc)(const void *src, void *dst, s32 size);
extern void (*gMemFillFunc)(u32 value, void *dst, s32 size);

extern void irq_set_handler(s32 idx, IntrFunc fn);
extern void vblank_ack(void);
extern void vblank_wait(void);
extern void vcount_intr(void);
extern void joypad_init(void);
extern void joypad_poll(void);
extern void joypad_buffer_reset(void);
extern s32 div(s32 denom, s32 num);
extern s32 mod(s32 denom, s32 num);
extern void mem_fill32(u32 value, void *dst, s32 size);

#endif
