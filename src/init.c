/* Start of the program, interrupt handlers, small helpers around the main loop */
#include "gba.h"
#include "heap.h"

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

struct AudioVoice {
    u8 state;
    u8 unk1[0x27];
};

extern s8 gLanguage;
extern s16 gMusicPauseCount;
extern s32 gCurrentSong;
extern u32 gIntrUnk7C;
extern u8 gVoicePeaks[5];
extern s32 gVoicePeakCount;
extern struct AudioVoice gAudioVoices[][5];
extern struct Keys gKeysHeld;
extern u8 gLinkMode;
extern u8 gLinkVblankResult;
extern u32 gVblankCounter;
extern u16 gVblanksSinceFrame;
extern u32 gFrameCounter;
extern u8 gWorldPaused;
extern u8 gLinkSafeDma;
extern s8 gNibbleTable[16];
extern u8 IntrMain[];           /* in IWRAM */
extern u8 __irq_lma[];
extern u8 huff_adaptive_decode8[];      /* the code after IntrMain */

extern void clear_memory(void);
extern void nibble_table_init(void);
extern void heap_init(void);
extern void audio_init_veneer(void);
extern void keys_init(void);
extern void keys_read(void);
extern void intr_init(void);
extern void intr_set_handler(s32 idx, IntrFunc fn);
extern void rand_sync_seed(u32 seed);
extern void pal_shadow_init(void);
extern void save_buf_alloc(void);
extern void game_state_reset(s32 all);
extern void game_main_loop(void);
extern void intr_null(void);
extern void intr_null_gamepak(void);
extern void vblank_signal(void);
extern void vblank_intr(void);
extern void vcount_intr(void);
extern void vblank_wait(void);
extern void vblank_intr_null(void);
extern u8 link_vblank(void);
extern void audio_vsync_veneer(void);
extern void audio_process_veneer(void);
extern s32 music_current(void);
extern s32 div(s32 denom, s32 num);
extern s32 DivRem(s32 denom, s32 num);

void main_init(void)
{
    REG16(0x04000204) = 0x4014;         /* WAITCNT */
    REG16(0x04000000) = 0;
    clear_memory();
    nibble_table_init();
    heap_init();
    audio_init_veneer();
    keys_init();
    intr_init();
    rand_sync_seed(0x3407C7A5);
    pal_shadow_init();
    save_buf_alloc();
    game_state_reset(1);
    gLanguage = 0;
    game_main_loop();
}

void AgbMain(void)
{
    main_init();
}

void intr_init(void)
{
    s32 i, size;

    for (i = 0; i < 14; i++)
        intr_set_handler(i, intr_null);
    intr_set_handler(0, vblank_intr);
    intr_set_handler(2, vcount_intr);
    intr_set_handler(9, intr_null_gamepak);
    size = huff_adaptive_decode8 - __irq_lma;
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
    gIntrUnk7C = 0;
}

void vblank_intr(void)
{
    gVblankCounter++;
    if (gLinkMode)
        gLinkVblankResult = link_vblank();
    if (gMusicPauseCount == 0)
        audio_vsync_veneer();
    vblank_signal();
    gVblanksSinceFrame++;
    vblank_intr_null();
}

void vcount_intr(void)
{
    if (gMusicPauseCount <= 1) {
        gCurrentSong = music_current();
        audio_process_veneer();
        if (music_current() == -1 && gCurrentSong >= 0)
            audio_process_veneer();
    }
    if (gMusicPauseCount > 0)
        gMusicPauseCount--;
}

void mem_fill32(u32 value, void *dst, s32 size)
{
    vu32 fill;

    if (gLinkSafeDma) {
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

s32 mod(s32 denom, s32 num)
{
    return DivRem(denom, num);
}

/* 0x10000 / a */
s16 fix_div16(s16 a)
{
    return div(a, 0x10000);
}

void keys_init(void)
{
    gKeysHeld.held = 0;
    gKeysHeld.noReset = 1;
    gKeysHeld.pressed = 0;
    keys_read();
    gKeysHeld.noReset = 0;
}

s32 audio_voice_peak_stats(s32 bank)
{
    s32 i, n;

    if (!gVoicePeaks[0]) {
        for (i = 0; i < 5; i++)
            gVoicePeaks[i] = 0x10;
        gVoicePeakCount = 0;
    }
    n = 0;
    for (i = 0; i < 5; i++) {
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

/* Every nibble twice in a byte */
void nibble_table_init(void)
{
    s8 *p = gNibbleTable;

    *p++ = 0x11;
    *p++ = 0x22;
    *p++ = 0x33;
    *p++ = 0x44;
    *p++ = 0x55;
    *p++ = 0x66;
    *p++ = 0x77;
    *p++ = 0x88;
    *p++ = 0x99;
    *p++ = 0xAA;
    *p++ = 0xBB;
    *p++ = 0xCC;
    *p++ = 0xDD;
    *p++ = 0xEE;
    *p++ = 0xFF;
    *p++ = 0xFF;
}

void mode_end_null(void)
{
}

void frame_wait(void)
{
    if (!gWorldPaused)
        gFrameCounter++;
    vblank_wait();
}
