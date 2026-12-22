/* Angles and vectors in 24.8 */
#include "types.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))

extern u16 Sqrt(u32 x);
extern s32 angle_diff(s32 a, s32 b);

s32 rot16_direction(s32 a, s32 b)
{
    s32 dir;

    b -= a;
    if (b > 0)
        dir = 1;
    else if (b < 0)
        dir = -1;
    else
        dir = 0;
    if (b < 0)
        b = -b;
    if (b > 0x8000)
        dir = -dir;
    return dir;
}

s32 angle_diff(s32 a, s32 b)
{
    s32 d = b - a;

    if (d > 0x100)
        d -= 0x100;
    else if (d < 0)
        d += 0x100;
    return d & 0xFF;
}

s32 angle_nearest(s32 angle, s32 a, s32 b)
{
    s32 da = angle_diff(a, angle);
    s32 db = angle_diff(b, angle);

    if (da > 0x80)
        da = 0x100 - da;
    if (db > 0x80)
        db = 0x100 - db;
    if (da < db)
        return a;
    return b;
}

u16 sqrt_abs(s32 x)
{
    if (x < 0)
        x = -x;
    return Sqrt(x);
}

s32 vec3_dot(const s32 *a, const s32 *b)
{
    s32 x = a[0] * b[0];
    s32 y = a[1] * b[1];
    s32 z = a[2] * b[2];

    return (x + y + z) >> 8;
}

s32 vec2_cross(const s32 *a, const s32 *b)
{
    return (a[0] * b[1] - a[1] * b[0]) >> 8;
}

void vec3_cross(const s32 *a, const s32 *b, s32 *out)
{
    s32 x = (a[1] * b[2] - a[2] * b[1]) >> 8;
    s32 y = (a[2] * b[0] - a[0] * b[2]) >> 8;
    s32 z = (a[0] * b[1] - a[1] * b[0]) >> 8;

    out[0] = x;
    out[1] = -y;            /* (y is already right without the minus) */
    out[2] = z;
}

void vec3_scale(const s32 *v, s32 *out, s32 f)
{
    s32 x = v[0] * f;
    s32 y = v[1] * f;
    s32 z = v[2] * f;

    out[0] = x;
    out[1] = y;
    out[2] = z;
}

/* 0x3EF and 0x1B9 / 1024: at most a few percent off */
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
    if (min << 4 > max)
        len -= max * 40;
    return (len + 0x200) >> 10;
}
