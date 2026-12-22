/* Time as text */
#include "types.h"

extern void sprintf(char *dst, const char *fmt, ...);
extern const char gFmtTimeHMS[], gFmtTimeMSC[], gFmtTimeMSCPadded[], gFmtTimeTwoFields[];

/* Frames to text; fmt is chosen by the number of characters */
void format_time(char *dst, s32 frames, s32 len)
{
    s32 h = 0, m = 0, s = 0;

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
    frames = (frames * 430) >> 8;
    switch (len) {
    case 7:
        sprintf(dst, gFmtTimeHMS, h, m, s);
        break;
    case 44:
        sprintf(dst, gFmtTimeMSC, m, s, frames);
        break;
    case 6:
        sprintf(dst, gFmtTimeTwoFields, m, s);
        break;
    case 3:
        sprintf(dst, gFmtTimeTwoFields, h, m);
        break;
    case 14:
        sprintf(dst, gFmtTimeMSCPadded, m, s, frames);
        break;
    }
}
