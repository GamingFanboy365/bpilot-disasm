#ifndef WIPE_H
#define WIPE_H

#include "gba.h"

#define REG_DISPCNT REG16(0x04000000)
#define REG_WIN0H REG16(0x04000040)
#define REG_WIN1H REG16(0x04000042)
#define REG_WIN0V REG16(0x04000044)
#define REG_WIN1V REG16(0x04000046)
#define REG_WININ REG16(0x04000048)
#define REG_WINOUT REG16(0x0400004A)

#define WINDOWS_ON 0x6000
#define CLOSED 0xF0F0           /* a window from 240 to 240 */

struct Wipe {
    s16 opening;
    s16 shape;                  /* -1 none */
    s16 twoWindows;
    s16 rows;
    s32 scale;                  /* 0x10000 = 1 */
    const s16 *edges;           /* the middle row, then the edges of each row */
    s32 frames;
    u8 interlaced;              /* closes every other line, in turn */
    u8 phase;
    u8 growing;
    u8 request;
    s32 timer;
    u16 savedColour;            /* BG colour 0 */
};

extern struct Wipe gWipe;
extern u16 gPalBgDirty;

s32 wipe_start(s32 shape, s32 opening);
s32 wipe_hold_update(void);
s32 wipe_hold_update_to(s32 request);
s32 wipe_pulse_update(void);
extern void wipe_draw(struct Wipe *w);
extern void pal_bg_save(u16 *dst, s32 first, s32 count);
extern void pal_bg_restore(const u16 *src, s32 first, s32 count);

#endif
