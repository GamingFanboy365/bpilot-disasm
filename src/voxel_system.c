/* Start of the program, interrupts, memory and keys of the voxel prototype */
#ifdef VERSION_VOXEL
#include "voxel_system.h"

struct AudioVoice {
    u8 state;
    u8 unk1[0x27];
};

extern IntrFunc gIrqHandlers[14];
extern u8 gLinkVblankResult;
extern vu16 gVblankFlag;
extern u16 gVblanksSinceFrame;
extern s32 gVcountPhase;
extern u8 gVoicePeaks[6];
extern s32 gVoicePeakCount;
extern struct AudioVoice gAudioVoices[][6];
extern u8 gNibbleTable[4];
extern u8 IntrMain[];           /* in IWRAM */
extern u8 __irq_lma[];
extern u8 __ram_a_lma[];
extern u8 __ram_b_lma[];
extern u8 __ram_c_lma[];
extern u8 __ram_d_lma[];
extern u8 __ram_d_lma_03000C30[];
extern u8 __ram_d_lma_03000E00[];
extern u8 mem_fill_arm[];
extern u8 mem_copy_arm[];
extern u8 isqrt_arm[];
extern u8 atan2_arm[];

extern void AgbMain(void);
extern void game_main(void);
extern void mem_clear_all(void);
extern void ram_clear_dma(void);
extern void clear_video(void);
extern void nibble_table_init(void);
extern void heap_init(void);
extern void iwram_code_load(void);
extern void debug_text_alloc(void);
extern void audio_init_veneer(void);
extern void irq_init(void);
extern void rand_seed(u32 seed);
extern void pal_shadow_init(void);
extern void save_buf_alloc(void);
extern void game_state_reset(s32 all);
extern void game_loop(void);
extern void link_irq_set_handler(s32 idx, IntrFunc fn);
extern s32 link_vblank(void);
extern void audio_vsync_veneer(void);
extern void hud_tile_queue_flush(s32 phase);
extern void irq_dummy(void);
extern void irq_dummy_default(void);
extern void vblank_handler(void);
extern void stub_joypad_update(void);
extern s32 DivArmMod(s32 denom, s32 num);

void AgbMain(void)
{
    game_main();
}

void game_main(void)
{
    REG16(0x04000204) = 0x4014;         /* WAITCNT */
    REG16(0x04000000) = 0;
    mem_clear_all();
    nibble_table_init();
    heap_init();
    iwram_code_load();
    debug_text_alloc();
    audio_init_veneer();
    joypad_init();
    irq_init();
    rand_seed(0x3407C7A5);
    pal_shadow_init();
    save_buf_alloc();
    game_state_reset(1);
    gLanguage = 0;
    game_loop();
}

void irq_set_handler(s32 idx, IntrFunc fn)
{
    if (gLinkActive) {
        link_irq_set_handler(idx, fn);
    } else {
        REG_IME = 0;
        gIrqHandlers[idx] = fn;
        REG_IME = 1;
    }
}

void irq_init(void)
{
    s32 i, size;

    for (i = 0; i < 14; i++)
        irq_set_handler(i, irq_dummy_default);
    irq_set_handler(0, vblank_handler);
    irq_set_handler(2, vcount_intr);
    irq_set_handler(9, irq_dummy);
    size = (u8 *)0x0800022C - __irq_lma;
    REG_DMA3->src = __irq_lma;
    REG_DMA3->dst = IntrMain;
    REG_DMA3->cnt = 0x80000000 | size / 2;
    REG_DMA3->cnt;
    REG32(0x03007FFC) = (u32)IntrMain;
    REG16(0x04000200) = 5;              /* IE: vblank, vcount */
    REG16(0x04000004) = 8;              /* DISPSTAT */
    REG_IME = 1;
    REG16(0x04000004) &= 0xFF;
    REG16(0x04000004) |= 0x1E20;
    gVcountPhase = 0;
}

void vblank_handler(void)
{
    gVblankCount++;
    if (gLinkActive)
        gLinkVblankResult = link_vblank();
    if (gMusicPauseCount == 0)
        audio_vsync_veneer();
    vblank_ack();
    gVblanksSinceFrame++;
    joypad_poll();
}

void vblank_ack(void)
{
    REG16(0x04000202) |= 1;
    gVblankFlag = 1;
}

/* Sends the tiles of the race display in four parts of the screen; nothing sets it as a handler */
void vcount_intr_4phase(void)
{
    switch (gVcountPhase) {
    case 0:
        hud_tile_queue_flush(0);
        REG16(0x04000004) &= 0xFF;
        REG16(0x04000004) |= 0x1E20;
        gVcountPhase = 1;
        break;
    case 1:
        hud_tile_queue_flush(1);
        vcount_intr();
        REG16(0x04000004) &= 0xFF;
        REG16(0x04000004) |= 0x5020;
        gVcountPhase = 2;
        break;
    case 2:
        hud_tile_queue_flush(2);
        REG16(0x04000004) &= 0xFF;
        REG16(0x04000004) |= 0x7F20;
        gVcountPhase = 3;
        break;
    case 3:
        hud_tile_queue_flush(3);
        REG16(0x04000004) &= 0xFF;
        REG16(0x04000004) |= 0x120;
        gVcountPhase = 0;
        break;
    }
}

void irq_dummy(void)
{
}

void irq_dummy_default(void)
{
}

void mem_fill32(u32 value, void *dst, s32 size)
{
    vu32 fill;

    if (gLinkSafeCopy) {
        fill = value;
        CpuSet((void *)&fill, dst, CPU_FILL | CPU_32BIT | (size / 4 & 0x1FFFFF));
    } else {
        fill = value;
        REG_DMA3->src = (void *)&fill;
        REG_DMA3->dst = dst;
        REG_DMA3->cnt = DMA_FILL32 | size / 4;
        REG_DMA3->cnt;
    }
}

void mem_clear_all(void)
{
    ram_clear_dma();
    clear_video();
}

/* Two DMA fills from the same stack slot: IWRAM without the stacks, and EWRAM */
void ram_clear_dma(void)
{
    vu32 zero;

    zero = 0;
    REG_DMA3->src = (void *)&zero;
    REG_DMA3->dst = (void *)IWRAM;
    REG_DMA3->cnt = DMA_FILL32 | 0x7E00 / 4;
    REG_DMA3->cnt;
    zero = 0;
    REG_DMA3->src = (void *)&zero;
    REG_DMA3->dst = (void *)EWRAM;
    REG_DMA3->cnt = DMA_FILL32 | 0x40000 / 4;
    REG_DMA3->cnt;
}

/* num / denom */
s32 div(s32 denom, s32 num)
{
    return gSdivFunc(num, denom);
}

s32 mod(s32 denom, s32 num)
{
    return DivArmMod(denom, num);
}

/* 0x10000 / a */
s16 fix_div16(s16 a)
{
    s32 x = 0x10000;

    x = div(a, x);

    return x;
}

void joypad_init(void)
{
    gJoyHeld.held = 0;
    gJoyHeld.pressed = 0;
    joypad_buffer_reset();
    gJoyHeld.noReset = 1;
    stub_joypad_update();
}

void joypad_buffer_enable(void)
{
    gJoyHeld.bufferOn = 1;
}

void joypad_buffer_reset(void)
{
    s32 i;

    gJoyHeld.bufferOn = 0;
    for (i = 0; i < 10; i++)
        gJoyHeld.buffer[i] = 0xFFFF;
    gJoyHeld.readPos = 0;
    gJoyHeld.writePos = 0;
}

/* A+B+SELECT+START resets, but only when one of them was just pressed */
void joypad_poll(void)
{
    u16 keys = ~REG_KEYINPUT;

    gJoyHeld.pressed = keys & ~gJoyHeld.held;
    gJoyHeld.held = keys;
    if (!gJoyHeld.noReset && (gJoyHeld.held & 0xF) == 0xF && (gJoyHeld.pressed & 0xF))
        SoftReset(0xFF);
    if (gJoyHeld.bufferOn) {
        gJoyHeld.buffer[gJoyHeld.writePos] = gJoyHeld.held;
        gJoyHeld.writePos++;
        if (gJoyHeld.writePos == 10)
            gJoyHeld.writePos = 0;
    }
}

void stub_joypad_update(void)
{
}

/* 1 when more voices started at once than in the last frame */
s32 audio_voice_peak_stats(s32 bank)
{
    s32 i, n;

    if (!gVoicePeaks[0]) {
        for (i = 0; i < 6; i++)
            gVoicePeaks[i] = 0x10;
        gVoicePeakCount = 0;
    }
    n = 0;
    for (i = 0; i < 6; i++) {
        if (gVoicePeaks[i] == 0x10 && gAudioVoices[bank][i].state == 0x11)
            n++;
        gVoicePeaks[i] = gAudioVoices[bank][i].state;
    }
    if (n > gVoicePeakCount) {
        gVoicePeakCount = n;
        return 1;
    }
    gVoicePeakCount = n;
    return 0;
}

/* Bytes of two equal nibbles */
void nibble_table_init(void)
{
    u8 *p = gNibbleTable;

    *p++ = 0x11;
    *p++ = 0x33;
    *p++ = 0x55;
    *p++ = 0x77;
}

void stub_0800189C(void)
{
}

void frame_wait(void)
{
    if (!gWorldPaused)
        gFrameCount++;
    vblank_wait();
}

/* Copies the ARM routines to IWRAM */
void iwram_code_load(void)
{
    CpuSet(__ram_b_lma, mem_fill_arm, CPU_32BIT | 0x58 / 4);
    gMemFillFunc = (void *)mem_fill_arm;
    CpuSet(__ram_a_lma, mem_copy_arm, CPU_32BIT | 0x50 / 4);
    gMemCopyFunc = (void *)mem_copy_arm;
    CpuSet(__ram_c_lma, isqrt_arm, CPU_32BIT | 0xD0 / 4);
    gIsqrtFunc = (void *)isqrt_arm;
    CpuSet(__ram_d_lma, atan2_arm, CPU_32BIT | 0x364 / 4);
    gAtan2Func = (void *)atan2_arm;
    gUdivFunc = (void *)((u32 *)atan2_arm + ((u32 *)__ram_d_lma_03000C30 - (u32 *)__ram_d_lma));
    gSdivFunc = (void *)((u32 *)atan2_arm + ((u32 *)__ram_d_lma_03000E00 - (u32 *)__ram_d_lma));
}
#endif
