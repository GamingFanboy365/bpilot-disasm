/* Strings: the functions carry flags for 16-bit characters that nothing uses any more */
#include "heap.h"

#define WIDE_CHARS(flags) ((flags) >> 13 & 1)

extern const s32 gPowersOfTen[5];   /* 100000 to 10 */

extern s32 div(s32 denom, s32 num);

s32 strlen_w(const s8 *s, u32 flags)
{
    s32 n = 0;

    while (*s++)
        n++;
    return n;
}

u8 *strcpy_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags)
{
    u8 *p = dst;

    while (*src)
        *p++ = *src++;
    *p = 0;
    return dst;
}

void strcat_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags)
{
    s32 n;

    if (WIDE_CHARS(dstFlags) && srcFlags) {
        n = strlen_w((s8 *)dst, dstFlags) * 2;
        strlen_w((s8 *)src, srcFlags);
        strcpy_w(dst + n, dstFlags, src, srcFlags);
    } else if (!WIDE_CHARS(dstFlags) && !srcFlags) {
        n = strlen_w((s8 *)dst, dstFlags);
        strlen_w((s8 *)src, 0);
        strcpy_w(dst + n, dstFlags, src, 0);
    } else if (WIDE_CHARS(dstFlags) && !srcFlags) {
        n = strlen_w((s8 *)dst, dstFlags) * 2;
        strlen_w((s8 *)src, 0);
        strcpy_w(dst + n, dstFlags, src, 0);
    }
}

s32 strcmp(const u8 *a, const u8 *b)
{
    s32 i = 0;

    while (a[i] && b[i]) {
        if (a[i] != b[i])
            break;
        i++;
    }
    if (a[i] == 0 && b[i] == 0)
        return 0;
    if (a[i] == 0 || a[i] < b[i])
        return -1;
    if (b[i] == 0 || a[i] > b[i])
        return 1;
    return 0;
}

u8 *fmt_put_string(u8 *out, const u8 *fmt, const u8 *s, s32 room)
{
    const u8 *src;
    u8 *dst;
    s32 i;

    strlen_w((s8 *)fmt, 0);
    strlen_w((s8 *)s, 0);
    src = s;
    dst = out;
    for (i = 0; i < strlen_w((s8 *)s, 0); i++)
        *dst++ = *src++;
    return dst;
}

/* At least digits digits, filled up with pad */
u8 *fmt_put_int(u8 *out, const u8 *fmt, s32 n, s32 room, u32 digits, s32 pad)
{
    u8 buf[32];
    u8 *dst = out;
    const s32 *power = gPowersOfTen;
    s32 started = 0;
    s32 len = 0;
    s32 digit, i;

    for (i = 0; i < sizeof(gPowersOfTen) / 4; i++, power++) {
        if (*power <= n || started) {
            digit = div(*power, n);
            started = 1;
            n -= digit * *power;
            buf[len++] = digit + '0';
        } else if (5 - i < digits) {
            buf[len++] = pad;
        }
    }
    buf[len++] = n + '0';
    buf[len] = 0;
    for (i = 0; i < len; i++)
        *dst++ = buf[i];
    return dst;
}

#ifndef VERSION_VOXEL
/* %s and %d, with one digit before d for the width and a point to fill up with 0 instead of blanks;
   "\%" writes a % sign. The room is taken from the heap block, so out must be one */
void sprintf(char *out, const char *fmt, ...)
{
    __builtin_va_list ap;
    u8 spec[12];
    u8 *p = (u8 *)out;
    const u8 *f;
    s32 pad = ' ';
    s32 digits = 0;
    s32 room = ((struct HeapBlock *)out - 1)->size * 4 - sizeof(struct HeapBlock);
    s32 i;

    __builtin_va_start(ap, fmt);
    f = (const u8 *)fmt;
    while (*f) {
        if (*f != '%') {
            *p++ = *f++;
            continue;
        }
        if (f != (const u8 *)fmt && f[-1] == '\\') {
            p--;
            *p++ = *f++;
            continue;
        }
        i = 0;
        while (*f) {
            spec[i++] = *f;
            switch (*f) {
            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
                digits = *f - '0';
                break;
            case '.':
                pad = '0';
                break;
            case 0:
                goto end;
            case 'd':
            case 's':
                goto done;
            }
            f++;
        }
done:
        switch (*f) {
        case 'd':
            f++;
            p = fmt_put_int(p, f, __builtin_va_arg(ap, s32), room - (p - (u8 *)out), digits, pad);
            break;
        case 's':
            f++;
            p = fmt_put_string(p, f, __builtin_va_arg(ap, const u8 *), room - (p - (u8 *)out));
            break;
        }
    }
end:
    *p = 0;
}
#endif
