/* Screen wipes: a shape drawn into the window registers, line by line */
#include "gba.h"
#include "hdma.h"
#include "wipe.h"

extern const s16 gWipeShape0[];
extern const s16 gWipeShape1[];
extern const s16 gWipeShape2[];
extern const s16 gWipeShape3[];
extern const s16 gWipeShape4[];
extern const s16 gWipeShape5[];
extern const s16 gWipeShape6[];
extern const s16 gWipeShape7[];
extern const s16 gWipeShape8[];
extern const s16 gWipeShapePulse[];
extern const s16 gWipeShape10[];
#ifdef VERSION_PROTO
extern const s16 gWipeShapeHoldClose[];
extern const s16 gWipeShapeHoldTo[];
/* 0 and 13 set no shape there */
#define WIPE_ID(n) ((n) == 10 ? 14 : (n) + 1)
#else
#define WIPE_ID(n) (n)
#endif

extern s32 snd_play(s32 sound, s32 volume, s32 pitch);

void wipe_init(void)
{
    gWipe.shape = -1;
    hdma_open(1, 2, &REG_WIN0H, 0, 1);
    hdma_lock(1);
}

#ifdef VERSION_PROTO
static inline
#endif
void wipe_finish(void)
{
#ifndef VERSION_PROTO
    if (!hdma_is_locked(1))
#endif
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
        wipe_finish();
        return 1;
    }
    hdma_request_swap(1);
    return 0;
}

/* Starts a wipe, or turns the same one round */
s32 wipe_start(s32 shape, s32 opening)
{
    s32 other;

#ifndef VERSION_PROTO                   /* wipes are silent there */
    if (shape == 0) {
        if (opening)
            snd_play(0x134, 0xC0, 0x10000);
        else
            snd_play(0x133, 0xC0, 0x10000);
    } else {
        snd_play(0xFA, 0xC0, 0x10000);
    }
#endif
    other = gWipe.shape != shape;
    gWipe.shape = shape;
    gWipe.frames = 0;
    gWipe.interlaced = 0;
    switch (shape) {
    case WIPE_ID(0):
        gWipe.edges = gWipeShape0;
        gWipe.rows = 480;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(1):
        gWipe.edges = gWipeShape1;
        gWipe.rows = 366;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(2):
        gWipe.edges = gWipeShape2;
        gWipe.rows = 482;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(3):
        gWipe.edges = gWipeShape3;
        gWipe.rows = 491;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(4):
        gWipe.edges = gWipeShape4;
        gWipe.rows = 393;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(5):
        gWipe.edges = gWipeShape5;
        gWipe.rows = 296;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(7):
        gWipe.edges = gWipeShape7;
        gWipe.rows = 466;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(8):
        gWipe.edges = gWipeShape8;
        gWipe.rows = 400;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(9):
        gWipe.edges = gWipeShapePulse;
        gWipe.rows = 575;
        gWipe.twoWindows = 1;
        break;
    case WIPE_ID(6):
        gWipe.edges = gWipeShape6;
        gWipe.rows = 459;
        gWipe.twoWindows = 1;
        break;
#ifdef VERSION_PROTO
    case 11:
        gWipe.edges = gWipeShapeHoldClose;
        gWipe.rows = 206;
        gWipe.twoWindows = 1;
        break;
    case 12:
        gWipe.edges = gWipeShapeHoldTo;
        gWipe.rows = 360;
        gWipe.twoWindows = 1;
        break;
#endif
    case WIPE_ID(10):
        gWipe.edges = gWipeShape10;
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

/* Closes to a quarter, stays 480 frames and opens again; 1 when finished */
s32 wipe_hold_update(void)
{
    s32 done = 0;
    s32 scale;

    switch (gWipe.phase) {
    case 1:
        if (gWipe.timer == 0) {
            gWipe.scale = 0x12000;
            gWipe.timer = 1;
        } else {
            scale = gWipe.scale - 0x400;
            if (scale <= 0x4000) {
                gWipe.scale = 0x4000;
                gWipe.phase = 2;
                gWipe.timer = 0;
            } else {
                gWipe.scale = scale;
            }
        }
        break;
    case 2:
        if (gWipe.timer + 1 > 480) {
            gWipe.phase = 3;
            gWipe.timer = 0;
        } else {
            gWipe.timer++;
        }
        break;
    case 3:
        scale = gWipe.scale + 0x400;
        if (scale >= 0x12000) {
            gWipe.scale = 0x12000;
            done = 1;
        } else {
            gWipe.scale = scale;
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

/* The same with the phases chosen by the caller: 1 close, 2 end */
s32 wipe_hold_update_to(s32 request)
{
    s32 done = 0;
    s32 scale;

    if (gWipe.request != request) {
        if (request == 1) {
            gWipe.phase = 1;
            gWipe.timer = 0;
        } else if (request == 2) {
            gWipe.phase = 3;
            gWipe.timer = 0;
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
        scale = gWipe.scale;    /* not used */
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

/* Opens, grows and shrinks for 240 frames, closes; 1 when finished */
s32 wipe_pulse_update(void)
{
    s32 done = 0;
    s32 scale;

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
        scale = gWipe.scale - 0x300;
        if (scale < 0x400) {
            gWipe.scale = 0x400;
            done = 1;
        } else {
            gWipe.scale = scale;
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

s32 wipe_pulse_start(void)
{
    u16 colour[2];

    colour[0] = 0x1F;
    colour[1] = 0x1F;
    pal_bg_save(&gWipe.savedColour, 0, 1);
    pal_bg_restore(colour, 0, 1);
    gPalBgDirty |= 1;
    gWipe.shape = -1;
    gWipe.edges = gWipeShapePulse;
    gWipe.rows = 575;
    gWipe.frames = 0;
    gWipe.interlaced = 1;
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
