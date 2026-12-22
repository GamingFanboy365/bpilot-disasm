/* The compiler's own helper: 64-bit multiplication. It comes with the old compiler's library in every build that has
 * it, although the game's code was built with GCC 3.4. */
#include "types.h"

typedef long long s64;

struct Halves {
    s32 low;
    s32 high;
};

union Wide {
    struct Halves s;
    s64 ll;
};

#define LOW(x) ((u32)(x) % 0x10000)
#define HIGH(x) ((u32)(x) / 0x10000)

s64 __muldi3(s64 a, s64 b)
{
    union Wide result, x, y;

    x.ll = a;
    y.ll = b;
    result.ll = ({
        union Wide w;
        u32 p0, p1, p2, p3, xl, yl, xh, yh;

        do {
            xl = LOW(x.s.low);
            xh = HIGH(x.s.low);
            yl = LOW(y.s.low);
            yh = HIGH(y.s.low);
            p0 = xl * yl;
            p1 = xl * yh;
            p2 = xh * yl;
            p3 = xh * yh;
            p1 += HIGH(p0);
            p1 += p2;
            if (p1 < p2)
                p3 += 0x10000;
            w.s.high = p3 + HIGH(p1);
            w.s.low = LOW(p1) * 0x10000 + LOW(p0);
        } while (0);
        w.ll;
    });
    result.s.high += (u32)x.s.low * (u32)y.s.high + (u32)x.s.high * (u32)y.s.low;
    return result.ll;
}
