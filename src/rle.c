/* Run-length coders: pairs of {count, value}, bytes for the ghosts and halfwords */
#include "types.h"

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

void rle8_init(struct Rle8 *rle, u8 *data, s32 size)
{
    s32 i;

    rle->data = data;
    rle->size = size;
    rle->readPos = 0;
    rle->writePos = 0;
    rle->readCount = 0;
    for (i = 0; i < size; i++)
        rle->data[i] = 0;
}

void rle8_rewind(struct Rle8 *rle)
{
    rle->readPos = 0;
    rle->readCount = 0;
}

void rle8_clear(struct Rle8 *rle)
{
    s32 i;

    rle->writePos = 0;
    for (i = 0; i < rle->size; i++)
        rle->data[i] = 0;
}

s32 rle8_read_left(struct Rle8 *rle)
{
    return rle->size - rle->readPos;
}

s32 rle8_write_left(struct Rle8 *rle)
{
    return rle->size - rle->writePos;
}

void rle8_put(struct Rle8 *rle, s32 value)
{
    s32 pos = rle->writePos;
    s32 last = pos + 1;

    if (rle->data[last] == value && rle->data[pos] != 0xFF) {
        rle->data[pos]++;
    } else if (rle->writePos < rle->size - 1) {
        rle->writePos = pos + 2;
        rle->data[pos + 2] = 1;
        rle->data[last + 2] = value;
    }
}

u8 rle8_get(struct Rle8 *rle)
{
    if (rle->readCount < rle->data[rle->readPos]) {
        rle->readCount++;
    } else {
        rle->readCount = 1;
        if (rle->readPos < rle->size - 1)
            rle->readPos += 2;
    }
    return rle->data[rle->readPos + 1];
}

void rle8_load(struct Rle8 *rle, const u8 *src, s32 size)
{
    s32 i;

    for (i = 0; i < size; i++)
        rle->data[i] = src[i];
}

void rle16_init(struct Rle16 *rle, u16 *data, s32 size)
{
    s32 i;

    rle->data = data;
    rle->size = size;
    rle->readPos = 0;
    rle->writePos = 0;
    rle->readCount = 0;
    for (i = 0; i < size; i++)
        *data++ = 0;
}

void rle16_rewind(struct Rle16 *rle)
{
    rle->readPos = 0;
    rle->readCount = 0;
}

void rle16_clear(struct Rle16 *rle)
{
    s32 i;

    rle->writePos = 0;
    for (i = 0; i < rle->size; i++)
        rle->data[i] = 0;
}

s32 rle16_read_left(struct Rle16 *rle)
{
    return rle->size - rle->readPos;
}

s32 rle16_write_left(struct Rle16 *rle)
{
    return rle->size - rle->writePos;
}

u16 rle16_get(struct Rle16 *rle)
{
    if (rle->readCount < rle->data[rle->readPos]) {
        rle->readCount++;
        return rle->data[rle->readPos + 1];
    }
    rle->readCount = 1;
    if (rle->readPos < rle->size - 1)
        rle->readPos += 2;
    return rle->data[rle->readPos + 1];
}

s32 rle8_full(struct Rle8 *rle)
{
    return rle->writePos >= rle->size;
}

s32 rle16_full(struct Rle16 *rle)
{
    return rle->writePos >= rle->size;
}
