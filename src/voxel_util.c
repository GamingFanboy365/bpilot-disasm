/* Strings, random numbers and geometry of the voxel prototype */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_util.h"

#define FLAG_WIDE 0x2000

extern s32 gFormatPowers[5];      /* 100000 to 10 */
extern u32 gRandSeed;
extern u32 gRandStateHigh;
extern const u8 gFmtTimeHMS[], gFmtTimeTwoFields[], gFmtTimeMSC[], gFmtTimeMSCPadded[];

extern u32 rng_core_veneer(u32 state, u32 *carry);
extern u8 *fmt_put_int(u8 *out, const u8 *fmt, s32 n, s32 room, u32 digits, s32 pad);
extern u8 *fmt_put_string(u8 *out, const u8 *fmt, const u8 *s, s32 room);

void strcat_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags)
{
    s32 n;

    if (dstFlags & FLAG_WIDE && srcFlags) {
        n = strlen_w(dst, dstFlags) * 2;
        strlen_w(src, srcFlags);
        strcpy_w(dst + n, dstFlags, src, srcFlags);
    } else if (!(dstFlags & FLAG_WIDE) && !srcFlags) {
        n = strlen_w(dst, dstFlags);
        strlen_w(src, 0);
        strcpy_w(dst + n, dstFlags, src, 0);
    } else if (dstFlags & FLAG_WIDE && !srcFlags) {
        n = strlen_w(dst, dstFlags) * 2;
        strlen_w(src, 0);
        strcpy_w(dst + n, dstFlags, src, 0);
    }
}

s32 strlen_w(const u8 *s, u32 flags)
{
    s32 n = 0;

    while (*s++)
        n++;
    return n;
}

/* a-z, and the accented small letters of the font */
s32 char_is_lower(u16 c)
{
    if (!(c >= 'a' && c <= 'z') && c <= 0xDC)
        return 0;
    return 1;
}

s32 char_is_upper(u16 c)
{
    if (!(c >= 'A' && c <= 'Z') && !(c >= 0xC0 && c <= 0xDC))
        return 0;
    return 1;
}

/* Frames to text; fmt is chosen by the number of characters */
void format_time(u8 *dst, s32 frames, s32 len)
{
    s32 h = 0, m = 0, s = 0;
    s32 hundredths;

    while (frames >= 216000) {
        h++;
        frames -= 216000;
    }
    while (frames >= 3600) {
        m++;
        frames -= 3600;
    }
    while (frames >= 60) {
        s++;
        frames -= 60;
    }
    hundredths = (frames * 430) >> 8;
    switch (len) {
    case 7:
        str_format(dst, gFmtTimeHMS, h, m, s);
        break;
    case 3:
        str_format(dst, gFmtTimeTwoFields, h, m);
        break;
    case 6:
        str_format(dst, gFmtTimeTwoFields, m, s);
        break;
    case 14:
        str_format(dst, gFmtTimeMSC, m, s, hundredths);
        break;
    case 44:
        str_format(dst, gFmtTimeMSCPadded, m, s, hundredths);
        break;
    }
}

u32 rand_sync_next(void)
{
    return gRandSeed = rng_core_veneer(gRandSeed, &gRandStateHigh);
}

void rand_seed(u32 seed)
{
    gRandSeed = seed;
    gRandStateHigh = 0;
}

/* 1: up, -1: down, 0: equal */
s32 angle_turn_dir(s32 from, s32 to)
{
    s32 d = to - from;
    s32 dir = 1;

    if (d <= 0) {
        dir = 0;
        if (d < 0) {
            dir--;
            d = -d;
        }
    }
    if (d > 0x8000)
        dir = -dir;
    return dir;
}

s32 angle8_is_nearer(s32 angle, s32 a, s32 b)
{
    s32 da = angle8_diff(a, angle);
    s32 db = angle8_diff(b, angle);

    if (da > 0x80)
        da = 0x100 - da;
    if (db > 0x80)
        db = 0x100 - db;
    if (da < db)
        return a;
    return b;
}

s32 angle8_diff(s32 a, s32 b)
{
    s32 d = b - a;

    if (d > 0x100)
        d -= 0x100;
    else if (d < 0)
        d += 0x100;
    return d & 0xFF;
}

s32 sqrt_abs(s32 x)
{
    return gIsqrtFunc(x < 0 ? -x : x);
}

u32 vec2_length_approx(s32 x, s32 y)
{
    u32 max, min, len;

    if (x < 0)
        x = -x;
    if (y < 0)
        y = -y;
    if (x < y) {
        min = x;
        max = y;
    } else {
        min = y;
        max = x;
    }
    len = max * 0x3EF + min * 0x1B9;
    if (max < min << 4)
        len -= max * 40;
    return (len + 0x200) >> 10;
}

/* %s and %d, with one digit before d for the width and a point to fill up with 0 instead of blanks;
   "\%" writes a % sign. The room is taken from the heap block, so out must be one */
void str_format(u8 *out, const u8 *fmt, ...)
{
    u8 spec[12];
    const u8 *f;
    s32 *args = (s32 *)&fmt;
    s32 arg = 0;
    s32 pad = ' ';
    s32 digits = 0;
    u8 *p = out;
    s32 room = ((struct VoxelHeapBlock *)p - 1)->size * 4 - sizeof(struct VoxelHeapBlock);
    s32 i;

    f = fmt;
    while (*f) {
        if (*f != '%') {
            *p++ = *f++;
            continue;
        }
        if (f != fmt && f[-1] == '\\') {
            p--;
            *p++ = *f++;
            continue;
        }
        i = 0;
        while (*f) {
            spec[i++] = *f;
            switch (*f) {
            case 'd':
            case 's':
                goto done;
            case '.':
                pad = '0';
                break;
            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
                digits = *f - '0';
                break;
            case 0:
                goto end;
            }
            f++;
        }
done:
        switch (*f) {
        case 'd':
            f++;
            p = fmt_put_int(p, f, args[++arg], room - (p - out), digits, pad);
            break;
        case 's':
            f++;
            p = fmt_put_string(p, f, (const u8 *)args[++arg], room - (p - out));
            break;
        }
    }
end:
    *p = 0;
}

/* At least digits digits, filled up with pad */
u8 *fmt_put_int(u8 *out, const u8 *fmt, s32 n, s32 room, u32 digits, s32 pad)
{
    u8 buf[32];
    s32 started = 0;
    s32 left = n;
    u8 *dst = out;
    s32 len = 0;
    s32 digit;
    s32 i;

    for (i = 0; i < sizeof(gFormatPowers) / 4; i++) {
        if (left >= gFormatPowers[i] || started) {
            digit = div(gFormatPowers[i], left);
            left -= digit * gFormatPowers[i];
            started = 1;
            buf[len++] = digit + '0';
        } else if (5 - i < digits) {
            buf[len++] = pad;
        }
    }
    buf[len++] = left + '0';
    buf[len] = 0;
    for (i = 0; i < len; i++)
        *dst++ = buf[i];
    return dst;
}
#endif
