#ifndef IWRAM_H
#define IWRAM_H

/* ARM code that runs from IWRAM. Include this before the other headers:
   between these functions calls are near. */
#define IWRAM_CODE
#define MATH_CODE __attribute__((const))

#include "types.h"

/* hand-written */
extern u32 ram_divide(u32 num, u32 denom) MATH_CODE;
extern u32 grid_span_mask(s32 lo, s32 hi, s32 start, s32 size);
extern void iwram_copy16(const void *src, void *dst, s32 size);
extern void iwram_fill16(u32 value, void *dst, s32 size);
extern void mem_copy32(const void *src, void *dst, s32 size);

/* the high word of a 64-bit product. This must have been inline assembly in the
   original as well: its high and low words are in registers that are not neighbours, which the
   compiler never does for a long long product. */
static inline s32 mul_high(s32 a, s32 b)
{
    s32 lo, hi;

    __asm__("smull %0, %1, %2, %3" : "=&r" (lo), "=&r" (hi) : "r" (a), "r" (b));
    return hi;
}

/* signed division, rounded towards zero */
static inline s32 divide(s32 a, s32 b)
{
    s32 q = ram_divide(a < 0 ? -a : a, b < 0 ? -b : b);

    if ((a ^ b) < 0)
        q = -q;
    return q;
}

/* iwram_sprite.c */
s32 rspr_unpack_frame_vram(const u16 *frame, s32 tile);
void rspr_upload_frames(void);
s32 rspr_queue_frame(const u8 *file, s32 frame);
const u16 *rspr_frame_info(const u8 *file, s32 frame);

/* iwram_palette.c */
u32 color_fade(u32 color, s32 level);
void pal_copy_bright(const u32 *src, u32 *dst, s32 count, s32 level);
void pal_copy_inverted(const u32 *src, u32 *dst);
void pal_flush(void);
s32 pal_slot_get(const u16 *palette);

#endif
