/* qsort for cc1 that orders equal elements as the C runtime of Windows does (it reverses two
   equal ones). GCC 3.4 sorts the operands of an addition with qsort (simplify_plus_minus in
   simplify-rtx.c), so its output depends on the machine it runs on, and the ROMs show this
   order: `ldrb r3, [index, base]` for `base[index]`. Linked in by setup_compiler.sh. */
#include <stddef.h>
typedef int (*cmp_t)(const void *, const void *);
static void swap(char *a, char *b, size_t w){ if (a != b) while (w--) { char t = *a; *a++ = *b; *b++ = t; } }
static void shortsort(char *lo, char *hi, size_t w, cmp_t cmp)
{
    char *p, *max;
    while (hi > lo) {
        max = lo;
        for (p = lo + w; p <= hi; p += w)
            if (cmp(p, max) > 0) max = p;
        swap(max, hi, w);
        hi -= w;
    }
}
void qsort(void *base, size_t num, size_t w, cmp_t cmp)
{
    char *lo, *hi, *mid, *l, *h, *lost[30], *hist[30];
    size_t size; int sp = 0;
    if (num < 2 || w == 0) return;
    lo = base; hi = (char *)base + w * (num - 1);
recurse:
    size = (hi - lo) / w + 1;
    if (size <= 8) shortsort(lo, hi, w, cmp);
    else {
        mid = lo + size / 2 * w;
        swap(mid, lo, w);
        l = lo; h = hi + w;
        for (;;) {
            do l += w; while (l <= hi && cmp(l, lo) <= 0);
            do h -= w; while (h > lo && cmp(h, lo) >= 0);
            if (h < l) break;
            swap(l, h, w);
        }
        swap(lo, h, w);
        if (h - 1 - lo >= hi - l) {
            if (lo + w < h) { lost[sp] = lo; hist[sp] = h - w; ++sp; }
            if (l < hi) { lo = l; goto recurse; }
        } else {
            if (l < hi) { lost[sp] = l; hist[sp] = hi; ++sp; }
            if (lo + w < h) { hi = h - w; goto recurse; }
        }
    }
    if (--sp >= 0) { lo = lost[sp]; hi = hist[sp]; goto recurse; }
}
