/* Colours of a race frame, ARM code in IWRAM */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"

/* half of each channel, for two colours at a time */
#define HALF(c) (((c) >> 1) & ~0x0210C210)

#define WHITE 0x7FFF
#define WHITE2 0x7FFF7FFF

struct PalSlots {
    s32 count;
    s32 unk4;
    const u16 *palettes[16];    /* of the OBJ palettes in use */
    const u16 *last;            /* what pal_slot_get found last */
    s32 lastSlot;
};

extern struct PalSlots gPalSlots[3];
extern u8 gPalSlotCache1[16];
extern u8 gPalSlotCache2[16];
extern s32 gFadeBrightness;
#ifdef VERSION_PROTO
extern s32 gObjPalFade;
#define OBJ_BRIGHTNESS gObjPalFade
#else
#define OBJ_BRIGHTNESS gFadeBrightness
#endif
extern u32 gPalDirty;           /* a bit for each 16 colours */
extern u16 gPalBuffer[];

/* level: 0 black, 16 the colour, 32 white */
u32 color_fade(u32 color, s32 level)
{
    u32 r;

    if (level == 0)
        return 0;
    if (level == 16)
        return color;
    if (level == 32)
        return WHITE;
    if (level < 16) {
        r = 0;
        color = HALF(color);
        if (level & 8)
            r = color;
        color = HALF(color);
        if (level & 4)
            r += color;
        color = HALF(color);
        if (level & 2)
            r += color;
        if (level & 1)
            r += HALF(color);
        return r;
    }
    level = 32 - level;
    r = 0;
    color = HALF(color ^ WHITE2);
    if (level & 8)
        r = color;
    color = HALF(color);
    if (level & 4)
        r += color;
    color = HALF(color);
    if (level & 2)
        r += color;
    if (level & 1)
        r += HALF(color);
    return r ^ WHITE2;
}

void pal_copy_inverted(const u32 *src, u32 *dst)
{
    s32 i;

    for (i = 7; i >= 0; i--)
        *dst++ = ~*src++;
}


void pal_copy_bright(const u32 *src, u32 *dst, s32 count, s32 level)
{
    u32 color, r;
    s32 i;

    if (level == 0) {
        iwram_fill16(0, dst, count * 2);
        return;
    }
    if (level == 16) {
        mem_copy32(src, dst, count * 2);
        return;
    }
    if (level == 32) {
        iwram_fill16(WHITE, dst, count * 2);
        return;
    }
    if (level < 16) {
        count >>= 1;
        for (i = 0; i < count; i++) {
            color = HALF(*src++);
            r = 0;
            if (level & 8)
                r = color;
            color = HALF(color);
            if (level & 4)
                r += color;
            color = HALF(color);
            if (level & 2)
                r += color;
            if (level & 1)
                r += HALF(color);
            *dst++ = r;
        }
    } else {
        level = 32 - level;
        count >>= 1;
        for (i = 0; i < count; i++) {
            color = HALF(*src++ ^ WHITE2);
            r = 0;
            if (level & 8)
                r = color;
            color = HALF(color);
            if (level & 4)
                r += color;
            color = HALF(color);
            if (level & 2)
                r += color;
            if (level & 1)
                r += HALF(color);
            *dst++ = r ^ WHITE2;
        }
    }
}

/* the palettes of the frame to be shown */
#ifdef VERSION_PROTO
#define OBJ_FADE gObjPalFade    /* sprites fade on their own */
#else
#define OBJ_FADE gFadeBrightness
#endif

void pal_flush(void)
{
    struct PalSlots *slots = &gPalSlots[gShowBuffer];
    u32 *dst;
    const u32 *src;
    s32 i;

#ifdef VERSION_PROTO
    if (!race_flag_get(RACE_FADING))
        gObjPalFade = gFadeBrightness;
#endif
    if (gPalDirty) {
        src = (const u32 *)gPalBuffer;
        dst = (u32 *)PLTT;
        if ((gRaceFlags >> 12) & 1) {
            for (i = 0; i < 16; i++) {
                if (gPalDirty & (1 << i))
                    pal_copy_inverted(src, dst);
                src += 8;
                dst += 8;
            }
        } else {
            for (i = 0; i < 16; i++) {
                if (gPalDirty & (1 << i))
                    pal_copy_bright(src, dst, 16, gFadeBrightness);
                src += 8;
                dst += 8;
            }
        }
    }
    gPalDirty = 0;
    for (i = 0; i < slots->count; i++)
        pal_copy_bright((const u32 *)slots->palettes[i], (u32 *)(PLTT + 0x200 + i * 32), 16, OBJ_FADE);
}

/* OBJ palette number for a palette, entered into a binary tree by address */
s32 pal_slot_get(const u16 *palette)
{
    struct PalSlots *slots = &gPalSlots[gDrawBuffer];
    const u16 *entry;
    s32 i, parent, slot;

    if (slots->last == palette)
        return slots->lastSlot;
    slots->last = palette;
    if (slots->count > 0) {
        i = 0;
        do {
            entry = slots->palettes[i];
            parent = i;
            if (entry == palette) {
                slots->lastSlot = i;
                return i;
            }
            if (entry < palette)
                i = gPalSlotCache1[i];
            else
                i = gPalSlotCache2[i];
        } while (i != 0);
        if (entry < palette)
            gPalSlotCache1[parent] = slots->count;
        else
            gPalSlotCache2[parent] = slots->count;
    }
    if (slots->count > 15)
        return 0;
    slot = slots->count++;
    slots->palettes[slot] = palette;
    gPalSlotCache1[slot] = 0;
    gPalSlotCache2[slot] = 0;
    slots->lastSlot = slot;
    return slot;
}
