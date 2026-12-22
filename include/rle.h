#ifndef RLE_H
#define RLE_H

#include "types.h"

/* Run-length coders of rle.c: pairs of {count, value} */
struct Rle8 {
    u8 *data;
    s32 size;
    s32 writePos;
    s32 readPos;
    s32 readCount;              /* how often the current value was read */
};

struct Rle16 {
    u16 *data;
    s32 size;
    s32 writePos;
    s32 readPos;
    s32 readCount;
};

extern void rle8_init(struct Rle8 *rle, u8 *data, s32 size);
extern void rle8_clear(struct Rle8 *rle);
extern void rle8_put(struct Rle8 *rle, s32 value);
extern void rle16_init(struct Rle16 *rle, u16 *data, s32 size);
extern void rle16_clear(struct Rle16 *rle);
extern void rle16_put(struct Rle16 *rle, s32 value);

#ifdef VERSION_PROTO
/* The recorder of the players' keys (linkgame.c); its buffers hold one pair each */
extern struct Rle8 gLinkRecordSkips;
extern u8 gLinkRecordSkipData[2];
extern struct Rle16 gLinkRecordKeys1[4];
extern struct Rle16 gLinkRecordKeys2[4];
extern u16 *const gLinkRecordKeys1Data[4];
extern u16 *const gLinkRecordKeys2Data[4];
#endif

#endif
