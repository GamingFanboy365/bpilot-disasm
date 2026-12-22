/* Interrupt table, memory clearing, keys */
#include "gba.h"

#define INTR_COUNT 14

typedef void (*IntrFunc)(void);

struct Keys {
    vu16 held;
    vu16 pressed;
    u8 noReset;
    u8 noLinkReset;
    u16 linkHeld[5];
    u16 linkPressed[5];
    u16 unk1A;
    u16 unk1C;
};

extern IntrFunc gIntrHandlers[INTR_COUNT];
extern vu16 gVblankFlag;
extern struct Keys gKeysHeld;
extern u8 gHeap[0x23000];

void clear_obj_vram(void);
void clear_bg_vram(void);
void clear_vram(void);
void clear_ewram(void);
void clear_oam(void);
void clear_palette(void);
void clear_video(void);

void intr_set_handler(s32 idx, IntrFunc fn)
{
    REG_IME = 0;
    gIntrHandlers[idx] = fn;
    REG_IME = 1;
}

IntrFunc intr_get_handler(s32 idx)
{
    return gIntrHandlers[idx];
}

void intr_save_handlers(IntrFunc *dst)
{
    s32 i;

    for (i = 0; i < INTR_COUNT; i++)
        dst[i] = intr_get_handler(i);
}

void intr_restore_handlers(IntrFunc *src)
{
    s32 i;

    for (i = 0; i < INTR_COUNT; i++)
        intr_set_handler(i, src[i]);
}


void vblank_signal(void)
{
    *(vu16 *)0x04000202 |= 1;       /* acknowledge the interrupt */
    gVblankFlag = 1;
}

void vblank_wait(void)
{
    gVblankFlag = 0;
    while (!gVblankFlag)
        ;
}

void intr_null_gamepak(void)
{
}

void intr_null(void)
{
}

void clear_obj_vram(void)
{
    u32 zero = 0;

    CpuFastSet(&zero, (void *)OBJ_VRAM, CPU_FILL | 0x2000);
}

void clear_bg_vram(void)
{
    u32 zero = 0;

    CpuFastSet(&zero, (void *)VRAM, CPU_FILL | 0x4000);
}

void clear_vram(void)
{
    clear_bg_vram();
    clear_obj_vram();
}

/* Two DMA fills from the same stack slot: the heap and all of EWRAM */
void clear_ewram(void)
{
    vu32 zero;

    zero = 0;
    REG_DMA3->src = (void *)&zero;
    REG_DMA3->dst = gHeap;
    REG_DMA3->cnt = DMA_FILL32 | 0x23000 / 4;
    REG_DMA3->cnt;
    zero = 0;
    REG_DMA3->src = (void *)&zero;
    REG_DMA3->dst = (void *)EWRAM;
    REG_DMA3->cnt = DMA_FILL32 | 0x40000 / 4;
    REG_DMA3->cnt;
}

/* 32 x 4 hidden sprites, with an identity matrix in the fourth words */
void clear_oam(void)
{
    u16 *p = (u16 *)OAM;
    s32 i;

    for (i = 0; i < 32; i++) {
        *p++ = 0x200;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x100;
        *p++ = 0x200;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x200;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x200;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x100;
    }
}

void clear_palette(void)
{
    u32 zero = 0;

    CpuFastSet(&zero, (void *)PLTT, CPU_FILL | 0x100);
}

void clear_video(void)
{
    clear_vram();
    clear_oam();
    clear_palette();
}

void clear_memory(void)
{
    clear_ewram();
    clear_video();
}

/* num / denom; the denominator comes first, as in the BIOS call */
s32 div(s32 denom, s32 num)
{
    return DivArm(denom, num);
}

void soft_reset_lock_set(void)
{
    gKeysHeld.noLinkReset = 1;
}

void vblank_intr_null(void)
{
}

/* A+B+SELECT+START resets, but only when one of them was just pressed */
void keys_read(void)
{
    u16 keys = ~REG_KEYINPUT;

    gKeysHeld.pressed = keys & ~gKeysHeld.held;
    gKeysHeld.held = keys;
    if (!gKeysHeld.noReset && (gKeysHeld.held & 0xF) == 0xF && (gKeysHeld.pressed & 0xF))
        SoftReset(0xFF);
}
