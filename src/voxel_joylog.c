/* Log of the keys, one packed byte per frame; no caller */
#ifdef VERSION_VOXEL
#include "types.h"
#include "voxel_heap.h"

struct JoyLog {
    u16 tag;
    s32 count;
    s32 writePos;
    s32 readPos;
    s32 size;
    u8 *data;
    u8 first;                   /* nothing before the read position */
};

u8 joylog_pack(u16 keys);
s16 joylog_unpack(u8 packed);

void joylog_init(struct JoyLog *log, s32 size, s32 tag)
{
    log->tag = tag;
    log->size = size;
    log->data = heap_alloc(size, 0);
    log->writePos = 0;
    log->readPos = 0;
    log->count = 0;
    log->first = 0;
}

void joylog_write(struct JoyLog *log, u16 keys)
{
    log->data[log->writePos] = joylog_pack(keys);
    log->writePos++;
    log->count++;
    if (log->writePos >= log->size)
        log->writePos -= log->size;
}

void joylog_rewind(struct JoyLog *log, s32 frames)
{
    if (log->count < frames)
        log->readPos = log->writePos - log->count;
    else
        log->readPos = log->writePos - frames;
    if (log->readPos < 0)
        log->readPos += log->size;
    if (frames == log->size)
        log->first = 1;
    else
        log->first = 0;
}

s16 joylog_unpack(u8 packed)
{
    return ((packed & 3) | (packed << 2)) & ~0xC;
}

s32 joylog_stub_a(void)
{
    return -1;
}

s32 joylog_stub_b(void)
{
    return -1;
}

s32 joylog_stub_c(void)
{
    return -1;
}

void joylog_read(struct JoyLog *log, u16 *pressed, u16 *held)
{
    *pressed = 0;
    *held = 0;
    if (log->first == 1) {
        log->first = 0;
    } else {
        s32 pos = log->readPos - 1;
        s16 old;
        s16 keys;

        while (pos < 0)
            pos += log->size;
        old = joylog_unpack(log->data[pos]);
        keys = joylog_unpack(log->data[log->readPos]);
        *pressed = (keys ^ old) & keys;
        *held = keys;
    }
    log->readPos++;
    if (log->readPos >= log->size)
        log->readPos -= log->size;
}

/* Without SELECT and START */
u8 joylog_pack(u16 keys)
{
    u8 a = keys & 3;

    a |= (keys & 0xFFF3) >> 2;
    return a;
}
#endif
