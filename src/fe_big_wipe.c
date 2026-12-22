/* Draws the shape of a wipe into the window table, from the middle of the screen up, then down */
#include "gba.h"
#include "hdma.h"
#include "wipe.h"

#define CENTRE_X 120
#define SCREEN_W 240

extern s32 div(s32 denom, s32 num);

void wipe_draw(struct Wipe *w)
{
    s32 scale = w->scale;
    s32 step = div(scale, 0x1000000);
    s32 start = w->edges[0];
    s32 rows = w->rows;
    const s16 *edges;
    u16 *p;
    s32 first, pos, row, y;
    s32 x0, x1, x2, x3;         /* left and right end of each window */

    if (w->twoWindows) {
        edges = w->edges + 4;
        first = start << 8;
        pos = first;
        p = gHdmaSlots[1].draw + 79 * 2;
        for (y = 79; y >= 0; y--) {
            row = pos >> 8;
            if (row < 0) {
                while (y-- >= 0) {
                    p[0] = CLOSED;
                    p[1] = CLOSED;
                    p -= 2;
                }
                break;
            }
            if (w->interlaced && ((w->frames ^ y) & 1) == 0) {
                p[0] = CLOSED;
                p[1] = CLOSED;
            } else {
                x0 = edges[row * 4 + 0];
                x1 = edges[row * 4 + 1];
                x2 = edges[row * 4 + 2];
                x3 = edges[row * 4 + 3];
                x0 = (x0 * scale >> 16) + CENTRE_X;
                x1 = (x1 * scale >> 16) + CENTRE_X;
                x2 = (x2 * scale >> 16) + CENTRE_X;
                x3 = (x3 * scale >> 16) + CENTRE_X;
                if (x0 < 0) {
                    x0 = 0;
                    if (x1 < 0)
                        x1 = 0;
                    if (x2 < 0) {
                        x2 = 0;
                        if (x3 < 0)
                            x3 = 0;
                    }
                }
                if (x3 > SCREEN_W) {
                    x3 = SCREEN_W;
                    if (x2 > SCREEN_W)
                        x2 = SCREEN_W;
                    if (x1 > SCREEN_W) {
                        x1 = SCREEN_W;
                        if (x0 > SCREEN_W)
                            x0 = SCREEN_W;
                    }
                }
                p[0] = x0 << 8 | x1;
                p[1] = x2 << 8 | x3;
            }
            pos -= step;
            p -= 2;
        }
        pos = first;
        p = gHdmaSlots[1].draw + 80 * 2;
        for (y = 80; y < 160; y++) {
            row = pos >> 8;
            if (row >= rows) {
                while (y++ < 160) {
                    p[0] = CLOSED;
                    p[1] = CLOSED;
                    p += 2;
                }
                break;
            }
            if (w->interlaced && ((w->frames ^ y) & 1) == 0) {
                p[0] = CLOSED;
                p[1] = CLOSED;
            } else {
                x0 = edges[row * 4 + 0];
                x1 = edges[row * 4 + 1];
                x2 = edges[row * 4 + 2];
                x3 = edges[row * 4 + 3];
                x0 = (x0 * scale >> 16) + CENTRE_X;
                x1 = (x1 * scale >> 16) + CENTRE_X;
                x2 = (x2 * scale >> 16) + CENTRE_X;
                x3 = (x3 * scale >> 16) + CENTRE_X;
                if (x0 < 0) {
                    x0 = 0;
                    if (x1 < 0)
                        x1 = 0;
                    if (x2 < 0) {
                        x2 = 0;
                        if (x3 < 0)
                            x3 = 0;
                    }
                }
                if (x3 > SCREEN_W) {
                    x3 = SCREEN_W;
                    if (x2 > SCREEN_W)
                        x2 = SCREEN_W;
                    if (x1 > SCREEN_W) {
                        x1 = SCREEN_W;
                        if (x0 > SCREEN_W)
                            x0 = SCREEN_W;
                    }
                }
                p[0] = x0 << 8 | x1;
                p[1] = x2 << 8 | x3;
            }
            pos += step;
            p += 2;
        }
    } else {
        edges = w->edges + 2;
        first = start << 8;
        pos = first;
        p = gHdmaSlots[1].draw + 79 * 2;
        for (y = 79; y >= 0; y--) {
            row = pos >> 8;
            if (row < 0) {
                while (y-- >= 0) {
                    p[0] = CLOSED;
                    p -= 2;
                }
                break;
            }
            if (w->interlaced && ((w->frames ^ y) & 1) == 0) {
                p[0] = CLOSED;
            } else {
                x0 = edges[row * 2];
                x1 = edges[row * 2 + 1];
                x0 = (x0 * scale >> 16) + CENTRE_X;
                x1 = (x1 * scale >> 16) + CENTRE_X;
                if (x0 < 0)
                    x0 = 0;
                if (x1 > SCREEN_W)
                    x1 = SCREEN_W;
                p[0] = x0 << 8 | x1;
            }
            pos -= step;
            p -= 2;
        }
        pos = first;
        p = gHdmaSlots[1].draw + 80 * 2;
        for (y = 80; y < 160; y++) {
            row = pos >> 8;
            if (row >= rows) {
                while (y++ < 160) {
                    p[0] = CLOSED;
                    p += 2;
                }
                break;
            }
            if (w->interlaced && ((w->frames ^ y) & 1) == 0) {
                p[0] = CLOSED;
            } else {
                x0 = edges[row * 2];
                x1 = edges[row * 2 + 1];
                x0 = (x0 * scale >> 16) + CENTRE_X;
                x1 = (x1 * scale >> 16) + CENTRE_X;
                if (x0 < 0)
                    x0 = 0;
                if (x1 > SCREEN_W)
                    x1 = SCREEN_W;
                p[0] = x0 << 8 | x1;
            }
            pos += step;
            p += 2;
        }
    }
}
