#ifndef GBA_H
#define GBA_H

#include "types.h"

#define EWRAM 0x02000000
#define IWRAM 0x03000000
#define PLTT 0x05000000
#define VRAM 0x06000000
#define OBJ_VRAM 0x06010000
#define OAM 0x07000000

#define REG_BLDCNT REG16(0x04000050)
#define REG_BLDALPHA REG16(0x04000052)
#define REG_BLDY REG16(0x04000054)
#define REG_KEYINPUT REG16(0x04000130)
#define REG_IME REG16(0x04000208)

struct Dma {
    const void *volatile src;
    void *volatile dst;
    vu32 cnt;
};
#define REG_DMA3 ((struct Dma *)0x040000D4)
#define DMA_FILL32 0x85000000

/* CpuSet / CpuFastSet control: count in words */
#define CPU_FILL 0x01000000
#define CPU_32BIT 0x04000000

/* BIOS calls */
extern s32 DivArm(s32 denom, s32 num);     /* num / denom */
extern void SoftReset(u32 flags);
extern void CpuSet(const void *src, void *dst, u32 control);
extern void CpuFastSet(const void *src, void *dst, u32 control);

#endif
