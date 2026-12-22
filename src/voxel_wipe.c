/* Screen wipes: a shape drawn into the window registers, line by line */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_hdma.h"
#include "wipe.h"

extern const s16 gWipeShape1[];
extern const s16 gWipeShape2[];
extern const s16 gWipeShape3[];
extern const s16 gWipeShape4[];
extern const s16 gWipeShape5[];
extern const s16 gWipeShape6[];
extern const s16 gWipeShape7[];
extern const s16 gWipeShape8[];
extern const s16 gWipeShape9[];
extern const s16 gWipeShapePulse[];
extern const s16 gWipeShapeHold[];
extern const s16 gWipeShapeLines[];
extern const s16 gWipeShapeFlare[];
extern const s16 gWipeShape14[];

extern s32 wipe_lines_update();     /* wipe_lines_start leaves the parameter out */
extern void wipe_draw_at(struct Wipe *w, s32 x, s32 y, s32 scale, s32 window, s32 unk5);

struct LensFlare {
    s32 x[3];
    s32 y[3];
    s32 size[3];
};

/* Starts a wipe, or turns the same one round */
s32 wipe_start(s32 shape, s32 opening)
{
    s32 other;

    other = gWipe.shape != shape;
    gWipe.shape = shape;
    gWipe.frames = 0;
    gWipe.interlaced = 0;
    switch (shape) {
    case 1:
        gWipe.edges = gWipeShape1;
        gWipe.rows = 480;
        gWipe.twoWindows = 1;
        break;
    case 2:
        gWipe.edges = gWipeShape2;
        gWipe.rows = 366;
        gWipe.twoWindows = 1;
        break;
    case 3:
        gWipe.edges = gWipeShape3;
        gWipe.rows = 482;
        gWipe.twoWindows = 1;
        break;
    case 4:
        gWipe.edges = gWipeShape4;
        gWipe.rows = 491;
        gWipe.twoWindows = 1;
        break;
    case 5:
        gWipe.edges = gWipeShape5;
        gWipe.rows = 393;
        gWipe.twoWindows = 1;
        break;
    case 8:
        gWipe.edges = gWipeShape8;
        gWipe.rows = 466;
        gWipe.twoWindows = 1;
        break;
    case 10:
        gWipe.edges = gWipeShapePulse;
        gWipe.rows = 575;
        gWipe.twoWindows = 1;
        break;
    case 7:
        gWipe.edges = gWipeShape7;
        gWipe.rows = 459;
        gWipe.twoWindows = 1;
        break;
    case 6:
        gWipe.edges = gWipeShape6;
        gWipe.rows = 296;
        gWipe.twoWindows = 1;
        break;
    case 9:
        gWipe.edges = gWipeShape9;
        gWipe.rows = 400;
        gWipe.twoWindows = 1;
        break;
    case 11:
        gWipe.edges = gWipeShapeHold;
        gWipe.rows = 206;
        gWipe.twoWindows = 1;
        break;
    case 12:
        gWipe.edges = gWipeShapeLines;
        gWipe.rows = 360;
        gWipe.twoWindows = 1;
        break;
    case 14:
        gWipe.edges = gWipeShape14;
        gWipe.rows = 159;
        gWipe.twoWindows = 0;
        break;
    }
    if (opening) {
        if (other)
            gWipe.scale = 0x400;
        else if (gWipe.opening == 0)
            gWipe.scale += 0x400;
        gWipe.opening = 1;
    } else {
        if (other)
            gWipe.scale = 0x10000;
        else if (gWipe.opening == 1)
            gWipe.scale -= 0x400;
        gWipe.opening = 0;
    }
    wipe_update();
    if (gWipe.twoWindows) {
        REG_WININ = 0x3F3F;
        REG_WINOUT = 0;
        REG_WIN0V = 0xA0;
        REG_WIN1V = 0xA0;
        if (opening) {
            REG_WIN0H = CLOSED;
            REG_WIN1H = CLOSED;
        } else {
            REG_WIN0H = 0xF0;
            REG_WIN1H = 0xF0;
        }
        REG_DISPCNT |= WINDOWS_ON;
    } else {
        REG_WININ = 0x3F;
        REG_WINOUT = 0;
        REG_WIN0V = 0xA0;
        if (opening)
            REG_WIN0H = CLOSED;
        else
            REG_WIN0H = 0xF0;
        REG_DISPCNT |= 0x2000;
    }
    hdma_unlock(1);
    return 1;
}

s32 wipe_pulse_start(void)
{
    u32 colour;

    colour = 0x001F001F;
    pal_bg_save(&gWipe.savedColour, 0, 1);
    pal_bg_restore((u16 *)&colour, 0, 1);
    gPalBgDirty |= 1;
    gWipe.shape = -1;
    gWipe.frames = 0;
    gWipe.interlaced = 1;
    gWipe.edges = gWipeShapePulse;
    gWipe.rows = 575;
    gWipe.twoWindows = 1;
    gWipe.phase = 1;
    gWipe.timer = 0;
    wipe_pulse_update();
    if (gWipe.twoWindows) {
        REG_WININ = 0;
        REG_WINOUT = 0x3F3F;
        REG_WIN0H = CLOSED;
        REG_WIN1H = CLOSED;
        REG_WIN0V = 160;
        REG_WIN1V = 160;
        REG_DISPCNT |= WINDOWS_ON;
    } else {
        REG_WININ = 0;
        REG_WINOUT = 0x3F;
        REG_WIN0V = 160;
        REG_DISPCNT |= 0x2000;
    }
    hdma_unlock(1);
    return 1;
}

/* Opens, grows and shrinks for 240 frames, closes; 1 when finished */
s32 wipe_pulse_update(void)
{
    s32 done = 0;

    switch (gWipe.phase) {
    case 1:
        if (gWipe.timer == 0) {
            gWipe.scale = 0x400;
            gWipe.timer = 1;
        } else {
            gWipe.scale += 0x300;
            if (gWipe.scale >= 0x6000) {
                gWipe.phase = 2;
                gWipe.timer = 0;
            }
        }
        break;
    case 2:
        if (gWipe.timer == 0) {
            gWipe.growing = 1;
            gWipe.timer = 1;
        }
        if (gWipe.growing) {
            gWipe.scale += 0x200;
            if (gWipe.scale > 0x8000)
                gWipe.growing = 0;
        } else {
            gWipe.scale -= 0x200;
            if (gWipe.scale < 0x4000)
                gWipe.growing = 1;
        }
        if (++gWipe.timer > 240) {
            gWipe.phase = 3;
            gWipe.timer = 0;
        }
        break;
    case 3:
        gWipe.scale -= 0x300;
        if (gWipe.scale < 0x400) {
            gWipe.scale = 0x400;
            done = 1;
        }
        break;
    }
    wipe_draw(&gWipe);
    gWipe.frames++;
    if (done) {
        hdma_lock(1);
        REG_DISPCNT &= ~WINDOWS_ON;
        pal_bg_restore(&gWipe.savedColour, 0, 1);
        gPalBgDirty |= 1;
        gWipe.shape = -1;
    }
    return done;
}

s32 wipe_hold_start(void)
{
    u32 colour;

    if (!wipe_start(11, 0))
        return 0;
    colour = 0x1A371A37;
    pal_bg_save(&gWipe.savedColour, 0, 1);
    pal_bg_restore((u16 *)&colour, 0, 1);
    gPalBgDirty |= 1;
    gWipe.phase = 1;
    gWipe.timer = 0;
    wipe_hold_update();
    return 1;
}

s32 wipe_lines_start(void)
{
    if (!wipe_start(12, 0))
        return 0;
    if (gWipe.twoWindows) {
        REG_WININ = 0;
        REG_WINOUT = 0x3F3F;
        REG_WIN0H = CLOSED;
        REG_WIN1H = CLOSED;
        REG_WIN0V = 160;
        REG_WIN1V = 160;
        REG_DISPCNT |= WINDOWS_ON;
    } else {
        REG_WININ = 0;
        REG_WINOUT = 0x3F;
        REG_WIN0V = 160;
        REG_DISPCNT |= 0x2000;
    }
    gWipe.interlaced = 1;
    gWipe.request = 0;
    wipe_lines_update();
    return 1;
}

/* The same with the phases chosen by the caller: 1 close, 2 end */
s32 wipe_lines_update(s32 request)
{
    s32 done = 0;

    if (request != gWipe.request) {
        switch (request) {
        case 0:
            break;
        case 1:
            gWipe.phase = 1;
            gWipe.timer = 0;
            break;
        case 2:
            gWipe.phase = 3;
            gWipe.timer = 0;
            break;
        }
        gWipe.request = request;
    }
    switch (gWipe.phase) {
    case 1:
        if (!gWipe.timer) {
            gWipe.scale = 0x10000;
            gWipe.timer = 1;
        }
        gWipe.scale -= 0x600;
        if (gWipe.scale < 0x4000) {
            gWipe.phase = 2;
            gWipe.timer = 0;
        }
        break;
    case 2:
        break;
    case 3:
        done = 1;
        break;
    }
    wipe_draw(&gWipe);
    gWipe.frames++;
    if (done) {
        hdma_lock(1);
        REG_DISPCNT &= ~WINDOWS_ON;
        gWipe.shape = -1;
    }
    return done;
}

/* Closes to a quarter, stays 480 frames and opens again; 1 when finished */
s32 wipe_hold_update(void)
{
    s32 done = 0;

    switch (gWipe.phase) {
    case 1:
        if (gWipe.timer == 0) {
            gWipe.scale = 0x12000;
            gWipe.timer = 1;
        } else {
            gWipe.scale -= 0x400;
            if (gWipe.scale <= 0x4000) {
                gWipe.scale = 0x4000;
                gWipe.phase = 2;
                gWipe.timer = 0;
            }
        }
        break;
    case 2:
        if (++gWipe.timer > 480) {
            gWipe.phase = 3;
            gWipe.timer = 0;
        }
        break;
    case 3:
        gWipe.scale += 0x400;
        if (gWipe.scale >= 0x12000) {
            gWipe.scale = 0x12000;
            done = 1;
        }
        break;
    }
    wipe_draw(&gWipe);
    gWipe.frames++;
    if (done) {
        hdma_lock(1);
        REG_DISPCNT &= ~WINDOWS_ON;
        pal_bg_restore(&gWipe.savedColour, 0, 1);
        gPalBgDirty |= 1;
        gWipe.shape = -1;
    }
    return done;
}

s32 lens_flare_start(void)
{
    u32 colour;

    colour = 0x03FF03FF;
    pal_bg_save(&gWipe.savedColour, 0, 1);
    pal_bg_restore((u16 *)&colour, 0, 1);
    gPalBgDirty |= 1;
    gWipe.shape = 13;
    gWipe.frames = 0;
    gWipe.edges = gWipeShapeFlare;
    gWipe.rows = 82;
    gWipe.interlaced = 1;
    REG_WININ = 0;
    REG_WINOUT = 0x3F3F;
    REG_WIN0H = CLOSED;
    REG_WIN1H = CLOSED;
    REG_WIN0V = 160;
    REG_WIN1V = 160;
    REG_DISPCNT |= WINDOWS_ON;
    hdma_unlock(1);
    return 1;
}

/* The same shape at two places, one in each window */
void wipe_draw_two(s32 x0, s32 y0, s32 scale0, s32 x1, s32 y1, s32 scale1)
{
    wipe_draw_at(&gWipe, x0, y0, scale0, 0, 1);
    wipe_draw_at(&gWipe, x1, y1, scale1, 1, 1);
    gWipe.frames++;
}

/* Three discs of the lens flare */
void lens_flare_draw(struct LensFlare *flare)
{
    wipe_draw_at(&gWipe, flare->x[0], flare->y[0], flare->size[0] << 8, 0, 1);
    wipe_draw_at(&gWipe, flare->x[1], flare->y[1], flare->size[1] << 8, 1, 1);
    wipe_draw_at(&gWipe, flare->x[2], flare->y[2], flare->size[2] << 8, 0, 0);
    gWipe.frames++;
}

/* 1 when finished */
s32 wipe_update(void)
{
    s32 done = 0;

    if (gWipe.opening == 1) {
        wipe_draw(&gWipe);
        gWipe.scale += 0x400;
        if (gWipe.scale > 0x10000)
            done = 1;
    } else {
        wipe_draw(&gWipe);
        gWipe.scale -= 0x400;
        if (gWipe.scale < 0x400)
            done = 1;
    }
    gWipe.frames++;
    if (done) {
            hdma_lock(1);
        if (gWipe.opening) {
            REG_DISPCNT &= ~WINDOWS_ON;
        } else {
            REG_WIN0H = CLOSED;
            REG_WIN0V = 0xA0A0;
            if (gWipe.twoWindows) {
                REG_WIN1H = CLOSED;
                REG_WIN1V = 0xA0A0;
            }
        }
        gWipe.shape = -1;
        return 1;
    }
    return 0;
}

/* The lines of an interlaced wipe that this frame leaves out */
static __inline__ s32 wipe_skips(struct Wipe *w, s32 y)
{
    if (w->interlaced)
        return !((w->frames ^ y) & 1);
    return 0;
}

/* The shape scaled around a free centre; clear: also the lines above and below it */
void wipe_draw_at(struct Wipe *w, s32 x, s32 y, s32 scale, s32 window, s32 clear)
{
    s32 step, first, rows;
    const s16 *edges;
    s32 pos, line, row, row2, left, right;
    s16 *p;

    step = div(scale, 0x1000000);
    first = w->edges[0];
    edges = w->edges + 2;
    rows = w->rows;
    pos = first << 8;
    p = (s16 *)&gHdmaSlots[1].draw[(y - 1) * 2 + window];
    line = y - 1;
    while (line >= 0) {
        row = pos >> 8;
        if (row < 0) {
            if (clear) {
                while (line-- >= 0) {
                    *p = CLOSED;
                    p -= 2;
                }
            }
            break;
        }
        if (wipe_skips(w, line)) {
            *p = CLOSED;
        } else {
            left = edges[row * 2];
            right = edges[row * 2 + 1];
            left = x + (scale * left >> 16);
            right = x + (scale * right >> 16);
            if (left < 0)
                left = 0;
            if (right > 240)
                right = 240;
            *p = left << 8 | right;
        }
        p -= 2;
        pos -= step;
        line--;
    }
    pos = first << 8;
    p = (s16 *)&gHdmaSlots[1].draw[y * 2 + window];
    line = y;
    while (line < 160) {
        row2 = pos >> 8;
        if (row2 >= rows) {
            if (clear) {
                while (line++ < 160) {
                    *p = CLOSED;
                    p += 2;
                }
            }
            break;
        }
        if (wipe_skips(w, line)) {
            *p = CLOSED;
        } else {
            left = edges[row2 * 2];
            right = edges[row2 * 2 + 1];
            left = x + (scale * left >> 16);
            right = x + (scale * right >> 16);
            if (left < 0)
                left = 0;
            if (right > 240)
                right = 240;
            *p = left << 8 | right;
        }
        p += 2;
        pos += step;
        line++;
    }
}

/* One line of the HDMA table (two window registers) up or down */
#define LINE_PREV(p) do { (p) -= 2; } while (0)
#define LINE_NEXT(p) do { (p) += 2; } while (0)

/* The shape scaled around the middle of the screen */
void wipe_draw(struct Wipe *w)
{
    s32 scale, step, first, rows;
    const s16 *edges;
    s32 pos, line, row, row2, left, right, left2, right2;
    s16 *p;

    scale = w->scale;
    step = div(scale, 0x1000000);
    first = w->edges[0];
    rows = w->rows;
    if (w->twoWindows) {
        edges = w->edges + 4;
        pos = first << 8;
        p = (s16 *)&gHdmaSlots[1].draw[79 * 2];
        line = 79;
        while (line >= 0) {
            row = pos >> 8;
            if (row < 0) {
                while (line-- >= 0) {
                    *p = CLOSED;
                    p[1] = CLOSED;
                    LINE_PREV(p);
                }
                break;
            }
            if (wipe_skips(w, line)) {
                *p = CLOSED;
                p[1] = CLOSED;
            } else {
                left = edges[row * 4];
                right = edges[row * 4 + 1];
                left2 = edges[row * 4 + 2];
                right2 = edges[row * 4 + 3];
                left = (scale * left >> 16) + 120;
                right = (scale * right >> 16) + 120;
                left2 = (scale * left2 >> 16) + 120;
                right2 = (scale * right2 >> 16) + 120;
                if (left < 0) {
                    left = 0;
                    if (right < 0)
                        right = 0;
                    if (left2 < 0) {
                        left2 = 0;
                        if (right2 < 0)
                            right2 = 0;
                    }
                }
                if (right2 > 240) {
                    right2 = 240;
                    if (left2 > 240)
                        left2 = 240;
                    if (right > 240) {
                        right = 240;
                        if (left > 240)
                            left = 240;
                    }
                }
                *p = left << 8 | right;
                p[1] = left2 << 8 | right2;
            }
            LINE_PREV(p);
            pos -= step;
            line--;
        }
        pos = first << 8;
        p = (s16 *)&gHdmaSlots[1].draw[80 * 2];
        line = 80;
        while (line < 160) {
            row2 = pos >> 8;
            if (row2 >= rows) {
                while (line++ < 160) {
                    *p = CLOSED;
                    p[1] = CLOSED;
                    LINE_NEXT(p);
                }
                break;
            }
            if (wipe_skips(w, line)) {
                *p = CLOSED;
                p[1] = CLOSED;
            } else {
                left = edges[row2 * 4];
                right = edges[row2 * 4 + 1];
                left2 = edges[row2 * 4 + 2];
                right2 = edges[row2 * 4 + 3];
                left = (scale * left >> 16) + 120;
                right = (scale * right >> 16) + 120;
                left2 = (scale * left2 >> 16) + 120;
                right2 = (scale * right2 >> 16) + 120;
                if (left < 0) {
                    left = 0;
                    if (right < 0)
                        right = 0;
                    if (left2 < 0) {
                        left2 = 0;
                        if (right2 < 0)
                            right2 = 0;
                    }
                }
                if (right2 > 240) {
                    right2 = 240;
                    if (left2 > 240)
                        left2 = 240;
                    if (right > 240) {
                        right = 240;
                        if (left > 240)
                            left = 240;
                    }
                }
                *p = left << 8 | right;
                p[1] = left2 << 8 | right2;
            }
            LINE_NEXT(p);
            pos += step;
            line++;
        }
    } else {
        edges = w->edges + 2;
        pos = first << 8;
        p = (s16 *)&gHdmaSlots[1].draw[79 * 2];
        line = 79;
        while (line >= 0) {
            row = pos >> 8;
            if (row < 0) {
                while (line-- >= 0) {
                    *p = CLOSED;
                    LINE_PREV(p);
                }
                break;
            }
            if (wipe_skips(w, line)) {
                *p = CLOSED;
            } else {
                left = edges[row * 2];
                right = edges[row * 2 + 1];
                left = (scale * left >> 16) + 120;
                right = (scale * right >> 16) + 120;
                if (left < 0)
                    left = 0;
                if (right > 240)
                    right = 240;
                *p = left << 8 | right;
            }
            LINE_PREV(p);
            pos -= step;
            line--;
        }
        pos = first << 8;
        p = (s16 *)&gHdmaSlots[1].draw[80 * 2];
        line = 80;
        while (line < 160) {
            row2 = pos >> 8;
            if (row2 >= rows) {
                while (line++ < 160) {
                    *p = CLOSED;
                    LINE_NEXT(p);
                }
                break;
            }
            if (wipe_skips(w, line)) {
                *p = CLOSED;
            } else {
                left = edges[row2 * 2];
                right = edges[row2 * 2 + 1];
                left = (scale * left >> 16) + 120;
                right = (scale * right >> 16) + 120;
                if (left < 0)
                    left = 0;
                if (right > 240)
                    right = 240;
                *p = left << 8 | right;
            }
            LINE_NEXT(p);
            pos += step;
            line++;
        }
    }
}

#endif
