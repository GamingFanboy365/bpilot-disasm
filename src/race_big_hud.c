/* Pieces of the race display: clocks, map */
#include "object.h"
#include "act_hud.h"

/* 1/60 s in 1/100 s, 24.8 */
#ifdef VERSION_PROTO
#define HUNDREDTHS 426
#define HUNDREDTHS_SIGN '.'
#else
#define HUNDREDTHS 430
#define HUNDREDTHS_SIGN ':'
#endif

extern const char gStrNewline[];
void hud_clock_hide(s32 sprite);

static inline void clock_put(char *dst, s32 i, u8 c)
{
    dst[i] = c;
    hud_char_width(FONT_BIG, c);
}

/* "m:ss:hh" below the text; no text if it is -1 */
void hud_clock_draw(s32 sprite, s32 text, s32 time)
{
    char clock[8];
    char buf[64];
    s32 minutes, seconds, n;

    hud_clock_hide(sprite);
#ifndef VERSION_PROTO
    if (time > 35940)
        time = 35940;
#endif
    seconds = 0;
    while (time >= 60) {
        seconds++;
        time -= 60;
    }
    minutes = 0;
    while (seconds >= 60) {
        minutes++;
        seconds -= 60;
    }
    time *= HUNDREDTHS;
    time >>= 8;
    clock_put(clock, 0, minutes + '0');
    clock_put(clock, 1, ':');
    n = 0;
    while (seconds >= 10) {
        n++;
        seconds -= 10;
    }
    clock_put(clock, 2, n + '0');
    clock_put(clock, 3, seconds + '0');
    clock_put(clock, 4, HUNDREDTHS_SIGN);
    n = 0;
    while (time >= 10) {
        n++;
        time -= 10;
    }
    clock_put(clock, 5, n + '0');
    clock_put(clock, 6, time + '0');
    clock[7] = 0;
    if (text != -1) {
        text_copy(buf, text);
#ifndef VERSION_PROTO
        strcat_w(buf, 0, gStrNewline, 0);
#endif
        strcat_w(buf, 0, clock, 0);
        hud_text_draw(buf, FONT_BIG, sprite, 0, 0);
    } else {
        hud_text_draw(clock, FONT_BIG, sprite, 0, 0);
    }
}
