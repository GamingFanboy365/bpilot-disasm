/* Run-length coder for halfwords: adds a value (src/rle.c has the rest) */
#include "types.h"

struct Rle16 {
    u16 *data;
    s32 size;
    s32 writePos;
    s32 readPos;
    s32 readCount;              /* how often the current value was read */
};

void rle16_put(struct Rle16 *rle, s32 value)
{
    s32 pos = rle->writePos;
    s32 last = pos + 1;
    u16 *data = rle->data;
    u16 *p = &data[last];

    if (*p == value && data[pos] != 0xFFFF) {
        data[pos]++;
    } else if (rle->writePos < rle->size - 1) {
        rle->writePos = pos + 2;
        data[pos + 2] = 1;
        p[2] = value;
    }
}
