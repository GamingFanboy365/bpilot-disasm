/* Renderer B, ARM code in the IWRAM overlay: two affine layers */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"
#include "game.h"
#include "hdma.h"

/* background registers from 0x0400000C on, one record per line */
struct LineB {
    /* 00 */ u16 bg2cnt;
    /* 02 */ u16 bg3cnt;
    /* 04 */ u16 scroll[8];
    /* 14 */ s16 bg2pa;
    /* 16 */ s16 bg2pb;
    /* 18 */ s16 bg2pc;
    /* 1A */ s16 bg2pd;
    /* 1C */ s32 bg2x;
    /* 20 */ s32 bg2y;
    /* 24 */ s16 bg3pa;
    /* 26 */ s16 bg3pb;
    /* 28 */ s16 bg3pc;
    /* 2A */ s16 bg3pd;
    /* 2C */ s32 bg3x;
    /* 30 */ s32 bg3y;
};

/* the line after this one; width counts halfwords */
#define NEXT_LINE(line, width) ((line) = (struct LineB *)((u16 *)(line) + (width)))
/* a reference point; volatile, so that x is written before y */
#define BG_REF(field) (*(volatile s32 *)&(field))

#define VIEWS 1                 /* pictures the screen is divided into */

extern const u32 gGroundBlocks[][4];
extern const s32 gReciprocalTable[];
extern s32 gFadeBrightness;
extern u16 gPalBuffer[256];
extern s32 gHdmaUnk0[VIEWS];    /* map columns of the horizon in the last frame */
extern s32 gHdmaUnk1[VIEWS];
extern s32 tan_fx(s32 angle) MATH_CODE;

/* 1 / x, interpolated between the entries of the table; x has two bits of fraction */
static inline s32 reciprocal(s32 x)
{
    s32 i = x >> 2;
    s32 f = x & 3;
    s32 g = 4 - f;

    return f * gReciprocalTable[i + 1] + g * gReciprocalTable[i];
}

/* the columns that scrolled into view when the map moved from old to new */
void horizon_columns_update(const struct BlockMap *map, s32 base, s32 new, s32 old)
{
    s32 width = map->width;
    const u16 *blocks;
    u16 *screen;
    const u16 *tiles, *src;
    u16 *dst;
    s32 count, x, column;
    s32 width2 = width * 2;

    count = new - old;
    if (-width2 > count)
        count += width * 4;
    if (width2 < count)
        count -= width * 4;
    blocks = map->blocks;
    screen = (u16 *)VRAM + base;
    if (count > 16)
        count = 16;
    else if (count < -16)
        count = -16;
    if (count >= 0) {
        x = new - count + 16;
    } else {
        count = -count;
        x = new;
    }
    while (count--) {
        column = x >> 1;
        while (column >= width)
            column -= width;
        tiles = &((const u16 (*)[8])gGroundBlocks)[0][x & 1];
        dst = screen + (x & 15);
        src = tiles + blocks[column] * 8;
        dst[0] = src[0];
        dst[16] = src[2];
        dst[32] = src[4];
        dst[48] = src[6];
        src = tiles + blocks[column + width] * 8;
        dst[64] = src[0];
        dst[80] = src[2];
        dst[96] = src[4];
        dst[112] = src[6];
        src = tiles + blocks[column + width2] * 8;
        dst[128] = src[0];
        dst[144] = src[2];
        x++;
    }
}

/* fills the line tables of the frame: sky, horizon and two layers of ground */
void race_draw_view_b(void)
{
    s32 stepX, stepY, dx, dy, fogStep, distStep;
    u32 scrollA, scrollB;
    s32 horizonA, horizonB;                 /* of the two layers of the horizon */
    s32 nearA, nearB, horizon;
    struct LineB *line;
    u16 *p, *colors;
    s32 i, above, on, below, first, width;
    s32 px, py, dist, fog;
    s32 sinP, cosP, sinH, cosH;
    s32 pitch;
    u16 heading, color;
    s32 r, t, u, v;
    s32 x, y, z;
    s32 oldA, oldB, newA, newB;

    x = gCamera->x;
    y = gCamera->y;
    z = gCamera->z;
    pitch = gCamera->yaw;
    heading = gCamera->pitch;
    sinP = (s16)sin_fx(pitch);
    cosP = (s16)cos_fx(pitch);
    sinH = (s16)sin_fx((s16)heading);
    cosH = (s16)cos_fx((s16)heading);
    if (pitch <= -0x4000) {
        horizon = -80;
        sinP = -0x1000;
        cosP = 0;
    } else if (pitch >= 0x4000) {
        horizon = 80;
        sinP = 0x1000;
        cosP = 0;
    } else {
        horizon = (s16)tan_fx(pitch) - 2;
    }
    scrollA = (u16)-heading >> 6;
    scrollB = scrollA * 3 >> 2;
    scrollA += gRaceRegsB.scroll;
    scrollB += gRaceRegsB.scroll2;
    horizonB = horizonA = horizon;
    horizonB += sinP >> 7;
    if (horizon < -80)
        horizon = -80;
    else if (horizon > 80)
        horizon = 80;

    p = gHdmaSlots[1].draw;
    for (i = 0; i < 160; i++) {
        *p++ = 0x2C40;
        *p++ = 0x0A0A;
    }

    if (horizon < 80) {
        /* colours of the sky */
        above = -48 - horizon;
        if (above > 160)
            above = 160;
        else if (above < 0)
            above = 0;
        on = 128;
        if (horizon > -48)
            on = 80 - horizon;
        if (above + on > 160)
            on = 160 - above;
        below = 160 - (above + on);
        colors = gHdmaSlots[2].draw;
        if (above > 0) {
            color = color_fade(((const u16 *)gRaceRegsB.sky)[0], gFadeBrightness);
            for (i = 0; i < above; i++)
                *colors++ = color;
        }
        if (on > 0) {
            first = horizon + 48;
            if (first < 0)
                first = 0;
            for (i = 0; i < on; i++)
                *colors++ = color_fade(((const u16 *)gRaceRegsB.sky)[first + i], gFadeBrightness);
        }
        if (below > 0) {
            color = color_fade(gRaceRegsB.palette[0], gFadeBrightness);
            for (i = 0; i < below; i++)
                *colors++ = color;
        }

        /* the two layers above the horizon */
        above = -horizon;
        above += 80;
        gPalBuffer[0] = gHdmaSlots[2].draw[0];
        if (above > 160)
            above = 160;
        line = (struct LineB *)gHdmaSlots[0].draw;
        width = gHdmaSlots[0].width;
        for (i = 0; i < above; i++) {
            line->bg2cnt = 0x7088;
            line->bg2pa = 0x100;
            line->bg2pc = 0;
            line->bg2x = scrollA << 8;
            line->bg3cnt = 0x7088;
            line->bg3pa = 0x100;
            line->bg3pc = 0;
            line->bg3x = scrollB << 8;
            NEXT_LINE(line, width);
        }

        above = -horizonA;
        if (above > 160)
            above = 160;
        on = 80;
        if (horizonA > 0)
            on = 80 - horizonA;
        below = horizonA - horizon;
        if (below < 0) {
            on += below;
            below = 0;
        }
        if (above + on + below > 160) {
            on = 160 - above;
            below = 0;
        }
        line = (struct LineB *)gHdmaSlots[0].draw;
        width = gHdmaSlots[0].width;
        first = horizonA;
        if (first < 0)
            first = 0;
        for (i = 0; i < above; i++) {
            line->bg2y = 0;
            NEXT_LINE(line, width);
        }
        for (i = 0; i < on; i++) {
            line->bg2y = (first + i) << 8;
            NEXT_LINE(line, width);
        }
        for (i = 0; i < below; i++) {
            line->bg2y = 79 << 8;
            NEXT_LINE(line, width);
        }

        above = -horizonB;
        if (above > 160)
            above = 160;
        on = 80;
        if (horizonB > 0)
            on = 80 - horizonB;
        below = horizonB - horizon;
        if (below < 0) {
            on += below;
            below = 0;
        }
        if (above + on + below > 160) {
            on = 160 - above;
            below = 0;
        }
        line = (struct LineB *)gHdmaSlots[0].draw;
        width = gHdmaSlots[0].width;
        first = horizonB;
        if (first < 0)
            first = 0;
        for (i = 0; i < above; i++) {
            line->bg3y = 0;
            NEXT_LINE(line, width);
        }
        for (i = 0; i < on; i++) {
            line->bg3y = (80 + first + i) << 8;
            NEXT_LINE(line, width);
        }
        for (i = 0; i < below; i++) {
            line->bg3y = 159 << 8;
            NEXT_LINE(line, width);
        }

        newA = scrollA >> 4;
        newB = scrollB >> 4;
        for (i = VIEWS - 1; i > 0; i--) {
            gHdmaUnk0[i] = gHdmaUnk0[i - 1];
            gHdmaUnk1[i] = gHdmaUnk1[i - 1];
        }
        oldA = gHdmaUnk0[0];
        oldB = gHdmaUnk1[0];
        gHdmaUnk0[0] = newA;
        gHdmaUnk1[0] = newB;
        if (gRaceRegsB.horizonColumn != oldA) {
            horizon_columns_update(gRaceRegsB.horizonMap, 0x4000, oldA, gRaceRegsB.horizonColumn);
            gRaceRegsB.horizonColumn = oldA;
        }
        if (gRaceRegsB.horizonColumn2 != oldB) {
            horizon_columns_update(gRaceRegsB.horizonMap2, 0x40A0, oldB, gRaceRegsB.horizonColumn2);
            gRaceRegsB.horizonColumn2 = oldB;
        }
    }

    if (horizon > -80) {
        nearA = ~divide(y * cosP - (sinP * 920 << 8), (y * sinP >> 8) + cosP * 920);
        if (nearA > horizon)
            nearA = horizon;
        else if (nearA < -80)
            nearA = -80;
        nearB = ~divide(y * cosP - sinP * 416 * 256, (y * sinP >> 8) + cosP * 416);
        if (nearB > nearA)
            nearB = nearA;
        else if (nearB < -80)
            nearB = -80;

        dy = y * sinH >> 8;
        stepX = dy * sinP >> 12;
        distStep = -cosP >> 4;
        dist = (sinP << 4) + nearA * distStep;
        fogStep = y * sinP >> 12;
        fog = (y * cosP >> 4) + nearA * fogStep;
        px = (dy * cosP >> 4) + nearA * stepX;
        dx = -(y * cosH) >> 8;
        stepY = -(dx * sinP) >> 12;
        py = nearA * stepY - (dx * cosP >> 4);
        p = gHdmaSlots[1].draw;
        p += (80 - horizon) * gHdmaSlots[1].width;
        for (i = horizon; i > nearA; i--) {
            *p++ = 0x204C;
            *p++ = 0x1000;
        }
        for (i = nearA; i > nearB; i--) {
            r = reciprocal(dist);
            t = ((mul_high(fog, r) >> 4) - 416) >> 5;
            *p++ = 0x204C;
            *p++ = t < 0 ? 16 : (16 - t) | t << 8;
            dist -= distStep;
            fog -= fogStep;
        }
        dist = (sinP << 4) + nearA * distStep;
        width = gHdmaSlots[0].width;
        line = (struct LineB *)gHdmaSlots[0].draw;
        NEXT_LINE(line, width * (80 - nearA));
        for (i = nearA; i > -80; i--) {
            s32 u, v;

            r = reciprocal(dist);
            u = mul_high(dx, r);
            v = mul_high(dy, r);
            line->bg2pa = u;
            BG_REF(line->bg2x) = mul_high(px, r) - 120 * u + x;
            line->bg2cnt = 0xE888;
            line->bg2pc = v;
            BG_REF(line->bg2y) = mul_high(py, r) - v * 120 + z;
            dist -= distStep;
            NEXT_LINE(line, width);
            px -= stepX;
            py -= stepY;
        }

        y = gCamera->y + 0x2000;
        distStep = -cosP >> 4;
        dy = y * sinH >> 8;
        dx = -(y * cosH) >> 8;
        dist = (sinP << 4) + nearA * distStep;
        stepX = dy * sinP >> 12;
        px = (dy * cosP >> 4) + nearA * stepX;
        stepY = -(dx * sinP) >> 12;
        py = nearA * stepY - (dx * cosP >> 4);
        line = (struct LineB *)gHdmaSlots[0].draw;
        width = gHdmaSlots[0].width;
        NEXT_LINE(line, width * (80 - horizon));
        for (i = horizon; i > nearB; i--) {
            line->bg3cnt = 0x7088;
            line->bg3pa = 0x100;
            line->bg3pc = 0;
            BG_REF(line->bg3x) = 0;
            BG_REF(line->bg3y) = 0;
            NEXT_LINE(line, width);
        }
        for (i = nearB; i > -80; i--) {
            s32 u, v;

            r = reciprocal(dist);
            u = mul_high(dx, r);
            v = mul_high(dy, r);
            line->bg3pa = u;
            BG_REF(line->bg3x) = mul_high(px, r) - 120 * u + (x >> 2);
            line->bg3pc = v;
            line->bg3cnt = 0xE08C;
            BG_REF(line->bg3y) = mul_high(py, r) - 120 * v + (z >> 2);
            dist -= distStep;
            NEXT_LINE(line, width);
            px -= stepX;
            py -= stepY;
        }
    }

    if (gRaceFlags & (1 << RACE_FLYBY)) {
        p = gHdmaSlots[1].draw;
        p += gHdmaSlots[1].width * 122;
        *p++ = 0x2C4C;
        *p++ = 0;
        for (i = 0; i < 32; i++) {
            *p++ = 0x2C4C;
            *p++ = 11;
        }
        *p++ = 0x2C4C;
        *p = 0;
    }
    gHdmaSlots[0].swapDelay = 2;
    gHdmaSlots[1].swapDelay = 2;
    gHdmaSlots[2].swapDelay = 2;
}
