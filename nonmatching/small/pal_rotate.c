#include "types.h"
void pal_rotate(u16 *a, u16 *b, s32 first, s32 last, s32 dir)
{
    u16 *p, *q;
    u16 c1, c2;
    s32 t;
    s32 i;

    if (dir == 1) {
        p = a + last;
        q = b + last;
        c1 = *p;
        t = *q;
        c2 = t;
        for (i = 0; i < last - first; i++) {
            *p = p[-1];
            *q = q[-1];
            p--;
            q--;
        }
        a[first] = c1;
        b[first] = c2;
    } else {
        p = a + first;
        q = b + first;
        c1 = *p;
        c2 = *q;
        for (i = 0; i < last - first; i++) {
            *p = p[1];
            *q = q[1];
            p++;
            q++;
        }
        a[last] = c1;
        b[last] = c2;
    }
}
