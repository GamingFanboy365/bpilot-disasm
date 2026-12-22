/* Renderer A, ARM code in the IWRAM overlay: the ground, two layers of horizon and the sky */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"
#include "game.h"
#include "hdma.h"

#define GROUND_MAP (VRAM + 0x8000)
/* the line after this one; width counts halfwords */
#define NEXT_LINE(line, width) ((line) = (struct LineA *)((u16 *)(line) + (width)))

/* background registers from 0x0400000C on, one record per line */
struct LineA {
    /* 00 */ s16 bg2cnt;
    /* 02 */ u16 bg3cnt;
    /* 04 */ u16 bg0hofs;
    /* 06 */ u16 bg0vofs;
    /* 08 */ u16 bg1hofs;
    /* 0A */ u16 bg1vofs;
    /* 0C */ u16 bg2hofs;
    /* 0E */ u16 bg2vofs;
    /* 10 */ u16 bg3hofs;
    /* 12 */ u16 bg3vofs;
    /* 14 */ s16 bg2pa;
    /* 16 */ s16 bg2pb;
    /* 18 */ s16 bg2pc;
    /* 1A */ s16 bg2pd;
    /* 1C */ s32 bg2x;
    /* 20 */ s32 bg2y;
};

struct GroundBlock {
    u32 rows[4];                /* 4x4 tiles */
};

extern const struct GroundBlock gGroundBlocks[];
extern const u16 gHorizonBlocks[][16];      /* 4x4 tiles */

#define VIEWS 1                 /* pictures the screen is divided into */

extern const s32 gReciprocalTable[];
extern s32 gFadeBrightness;
extern u16 gPalBuffer[256];
extern s32 gHdmaUnk0[VIEWS];    /* map columns of the horizon in the last frame */
extern s32 gHdmaUnk1[VIEWS];
extern s32 gHdmaUnk2[VIEWS];
extern s32 tan_fx(s32 angle) MATH_CODE;
extern void level_anim_tiles_update(void) __attribute__((long_call));
extern void race_lines_squeeze_half(void) __attribute__((long_call));

/* 1 / x, interpolated between the entries of the table; x has two bits of fraction */
static inline s32 reciprocal(s32 x)
{
    s32 i = x >> 2;
    s32 f = x & 3;
    s32 g = 4 - f;

    return f * gReciprocalTable[i + 1] + g * gReciprocalTable[i];
}

/* the map blocks between center - half and center + half; half may be negative */
#define BLOCK_SPAN(center, half, first, last)           \
    if ((half) > 0) {                                   \
        first = ((center) - (half)) >> 13;              \
        last = ((center) + (half) + 0x1FFF) >> 13;      \
    } else {                                            \
        first = ((center) + (half)) >> 13;              \
        last = ((center) - (half) + 0x1FFF) >> 13;      \
    }

/* the same, added to what first and last contain already */
#define BLOCK_SPAN_ADD(center, half, first, last)       \
    if ((half) > 0) {                                   \
        if (first > ((center) - (half)) >> 13)          \
            first = ((center) - (half)) >> 13;          \
        if (last < ((center) + (half) + 0x1FFF) >> 13)  \
            last = ((center) + (half) + 0x1FFF) >> 13;  \
    } else {                                            \
        s32 end = ((center) - (half) + 0x1FFF) >> 13;   \
                                                        \
        if (first > ((center) + (half)) >> 13)          \
            first = ((center) + (half)) >> 13;          \
        if (last < end)                                 \
            last = end;                                 \
    }

/* blocks x0 to x1, y0 to y1 of the map; outside of it its border is repeated */
void ground_map_draw_rect(s32 x0, s32 y0, s32 x1, s32 y1)
{
    s32 width = gRaceRegs.groundMap->width;
    s32 height = gRaceRegs.groundMap->height;
    s32 x, y, column, row;
    const u32 *src;
    u32 *dst;

    for (y = y0; y < y1; y++) {
        row = y < 0 ? 0 : y;
        if (row >= height)
            row = height - 1;
        for (x = x0; x < x1; x++) {
            column = x < 0 ? 0 : x;
            if (column >= width)
                column = width - 1;
            src = gGroundBlocks[gRaceRegs.groundMap->blocks[width * row + column]].rows;
            dst = (u32 *)GROUND_MAP + (y & 0x1F) * 128 + (x & 0x1F);
            dst[0] = src[0];
            dst[32] = src[1];
            dst += 64;
            dst[0] = src[2];
            dst[32] = src[3];
        }
    }
}

/* the columns that scrolled into view when the map moved from old to new */
void horizon_columns_update_a(const struct BlockMap *map, s32 base, s32 new, s32 old)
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
    if (count > 32)
        count = 32;
    else if (count < -32)
        count = -32;
    if (count >= 0) {
        x = new - count + 31;
    } else {
        count = -count;
        x = new;
    }
    while (count--) {
        column = x >> 2;
        while (column >= width)
            column -= width;
        tiles = &gHorizonBlocks[0][x & 3];
        dst = screen + (x & 31);
        src = tiles + blocks[column] * 16;
        dst[0] = src[0];
        dst[32] = src[4];
        dst[64] = src[8];
        dst[96] = src[12];
        src = tiles + blocks[column + width] * 16;
        dst[128] = src[0];
        dst[160] = src[4];
        dst[192] = src[8];
        dst[224] = src[12];
        src = tiles + blocks[column + width2] * 16;
        dst[256] = src[0];
        dst[288] = src[4];
        x++;
    }
}

/* a background's vertical offset for every line: above, on and below the horizon */
void scanline_fill_vscroll(s32 horizon, s32 height, s32 offset, u16 *dst)
{
    s32 above, below, on, value, i;
    s32 width;

    if (horizon > 80)
        horizon = 80;
    above = -horizon;
    if (above > 160)
        above = 160;
    on = 80;
    if (horizon > 0)
        on = 80 - horizon;
    below = horizon - height;
    if (below < 0) {
        on += below;
        below = 0;
    }
    if (above + on + below > 160) {
        on = 160 - above;
        below = 0;
    }
    width = gHdmaSlots[0].width;
    value = offset + horizon;
    if (above > 0)
        dst += width * above;
    for (i = 0; i < on; i++) {
        *dst = value;
        dst += width;
    }
    for (i = 0; i < below; i++) {
        *dst = value - i - 1;
        dst += width;
    }
}

/* the same for the affine layer's map, 16 columns of 2x2 blocks */
static inline void sky_columns_update(const u16 *map, s32 base, s32 new, s32 old)
{
    s32 width = map[0];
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
    map += 2;                   /* behind width and height */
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
        src = tiles + map[column] * 8;
        dst[0] = src[0];
        dst[16] = src[2];
        dst[32] = src[4];
        dst[48] = src[6];
        src = tiles + map[column + width] * 8;
        dst[64] = src[0];
        dst[80] = src[2];
        dst[96] = src[4];
        dst[112] = src[6];
        src = tiles + map[column + width2] * 8;
        dst[128] = src[0];
        dst[144] = src[2];
        x++;
    }
}

/* fills the line tables of the frame: sky, horizon and ground, and draws new blocks of the maps */
void race_draw_view_a(void)
{
    struct LineA *line;
    s32 stepX, stepY, dx, dy, fogStep, distStep;
    u32 scroll0, scroll1, scroll2;
    s32 horizon0, horizon1, horizon2;       /* of BG0, BG1 and the affine layer */
    s32 nearA, nearB, horizon;
    u16 *p, *colors;
    s32 i, width;
    s32 px, py, dist, fog;
    s32 sinP, cosP, sinH, cosH, x, y, z;
    s32 minX, minZ, maxX, maxZ;             /* map blocks on the screen */
    s32 z0, z1;
    s32 pitch;
    u16 heading, color;
    s32 r, t, c, u, v;
    s32 above, on, below, first;
    s32 old0, old1, old2, new0, new1, new2;

    level_anim_tiles_update();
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

    /* near, middle and far layer; which of them is the affine one depends on the level */
    {
        u32 scrollNear = (u16)-heading >> 6;
        u32 scrollMiddle, scrollFar;
        s32 middle, far;

        scrollMiddle = scrollNear * 3 >> 2;
        scrollFar = scrollNear >> 1;
        scrollNear += gRaceRegs.scrollNear;
        scrollMiddle += gRaceRegs.scrollMiddle;
        scrollFar += gRaceRegs.scrollFar;
        middle = horizon + (sinP >> 7);
        scroll0 = gRaceRegs.bg2Layer == 0 ? scrollMiddle : scrollNear;
        horizon0 = gRaceRegs.bg2Layer == 0 ? middle : horizon;
        far = horizon + (sinP >> 6);
        scroll1 = gRaceRegs.bg2Layer == 2 ? scrollMiddle : scrollFar;
        horizon1 = gRaceRegs.bg2Layer == 2 ? middle : far;
        switch (gRaceRegs.bg2Layer) {
        case 0:
            scroll2 = scrollNear;
            horizon2 = horizon;
            break;
        case 1:
            scroll2 = scrollMiddle;
            horizon2 = middle;
            break;
        default:
            scroll2 = scrollFar;
            horizon2 = far;
            break;
        }
    }
    if (horizon < -80)
        horizon = -80;
    else if (horizon > 80)
        horizon = 80;

    line = (struct LineA *)gHdmaSlots[0].draw;
    p = gHdmaSlots[1].draw;
    width = gHdmaSlots[0].width;
    for (i = 0; i < 160; i++) {
        line->bg0hofs = scroll0;
        line->bg1hofs = scroll1;
        line->bg0vofs = -i;
        line->bg1vofs = -i;
        NEXT_LINE(line, width);
        *p++ = 0x2740;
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
            color = color_fade(((const u16 *)gRaceRegs.sky)[0], gFadeBrightness);
            for (i = 0; i < above; i++)
                *colors++ = color;
        }
        if (on > 0) {
            first = horizon + 48;
            if (first < 0)
                first = 0;
            if (gFadeBrightness == 16) {
                for (i = 0; i < on; i++)
                    *colors++ = ((const u16 *)gRaceRegs.sky)[first + i];
            } else {
                for (i = 0; i < on; i++)
                    *colors++ = color_fade(((const u16 *)gRaceRegs.sky)[first + i], gFadeBrightness);
            }
        }
        if (below > 0) {
            color = color_fade(gRaceRegs.palette[0], gFadeBrightness);
            for (i = 0; i < below; i++)
                *colors++ = color;
        }
        gPalBuffer[0] = gHdmaSlots[2].draw[0];

        /* the affine layer above the horizon */
        {
            struct LineA *line;
            s32 i, above, on, below, width, top;

            above = -horizon2;
            if (above > 160)
                above = 160;
            on = 80;
            if (horizon2 > 0)
                on = 80 - horizon2;
            below = horizon2 - horizon;
            if (below < 0) {
                on += below;
                below = 0;
            }
            if (above + on + below > 160) {
                on = 160 - above;
                below = 0;
            }
            top = horizon2;
            if (top < 0)
                top = 0;
            line = (struct LineA *)gHdmaSlots[0].draw;
            width = gHdmaSlots[0].width;
            for (i = 0; i < above; i++) {
                line->bg2cnt = gRaceRegs.bg2cnt;
                line->bg2pa = 0x100;
                line->bg2pc = 0;
                line->bg2x = scroll2 << 8;
                line->bg2y = 16 << 8;
                NEXT_LINE(line, width);
            }
            for (i = 0; i < on; i++) {
                line->bg2cnt = gRaceRegs.bg2cnt;
                line->bg2pa = 0x100;
                line->bg2pc = 0;
                line->bg2x = scroll2 << 8;
                line->bg2y = (top + 16 + i) << 8;
                NEXT_LINE(line, width);
            }
            for (i = 0; i < below; i++) {
                line->bg2cnt = gRaceRegs.bg2cnt;
                line->bg2pa = 0x100;
                line->bg2pc = 0;
                line->bg2x = scroll2 << 8;
                line->bg2y = 95 << 8;
                NEXT_LINE(line, width);
            }
        }
        line = (struct LineA *)gHdmaSlots[0].draw;
        scanline_fill_vscroll(horizon0, horizon, 48, &line->bg0vofs);
        scanline_fill_vscroll(horizon1, horizon, 128, &line->bg1vofs);

        new0 = scroll0 >> 3;
        new2 = scroll2 >> 4;
        new1 = scroll1 >> 3;
        for (i = VIEWS - 1; i > 0; i--) {
            gHdmaUnk0[i] = gHdmaUnk0[i - 1];
            gHdmaUnk1[i] = gHdmaUnk1[i - 1];
            gHdmaUnk2[i] = gHdmaUnk2[i - 1];
        }
        old0 = gHdmaUnk0[0];
        old2 = gHdmaUnk1[0];
        old1 = gHdmaUnk2[0];
        gHdmaUnk0[0] = new0;
        gHdmaUnk1[0] = new2;
        gHdmaUnk2[0] = new1;
        if (gRaceRegs.horizonColumn != old0) {
            horizon_columns_update_a(gRaceRegs.horizonMap, 0xC0, old0, gRaceRegs.horizonColumn);
            gRaceRegs.horizonColumn = old0;
        }
        if (gRaceRegs.horizonColumn2 != old1) {
            horizon_columns_update_a(gRaceRegs.horizonMap2, 0x200, old1, gRaceRegs.horizonColumn2);
            gRaceRegs.horizonColumn2 = old1;
        }
        if (gRaceRegs.skyColumn != old2) {
            sky_columns_update((const u16 *)gRaceRegs.skyMap, 0x20, old2, gRaceRegs.skyColumn);
            gRaceRegs.skyColumn = old2;
        }
    }

    if (horizon > -80) {
        /* screen lines of the distances 920 and 416, between them the ground fades in */
        nearA = ~divide(y * cosP - sinP * (920 * 256), (y * sinP >> 8) + cosP * 920);
        if (nearA > horizon)
            nearA = horizon;
        else if (nearA < -80)
            nearA = -80;
        nearB = ~divide(y * cosP - sinP * (416 * 256), (y * sinP >> 8) + cosP * 416);
        if (nearB > nearA)
            nearB = nearA;
        else if (nearB < -80)
            nearB = -80;

        dx = -(y * cosH) >> 8;
        stepY = -(sinP * dx) >> 12;
        fogStep = y * sinP >> 12;
        dy = y * sinH >> 8;
        stepX = dy * sinP >> 12;
        px = (dy * cosP >> 4) - stepX * 80;
        py = -(dx * cosP >> 4) - stepY * 80;
        distStep = -cosP >> 4;
        dist = (sinP << 4) - distStep * 80;
        r = gReciprocalTable[dist >> 2] << 2;
        u = mul_high(dx, r) * 120;
        v = mul_high(dy, r) * 120;
        t = mul_high(px, r) + x;
        c = mul_high(py, r) + z;
        BLOCK_SPAN(t, u, minX, maxX);
        BLOCK_SPAN(c, v, minZ, maxZ);

        fog = (cosP * y >> 4) + nearA * fogStep;
        px = (cosP * dy >> 4) + nearA * stepX;
        dist = (sinP << 4) + nearA * distStep;
        py = -(cosP * dx >> 4) + nearA * stepY;
        r = reciprocal(dist);
        u = mul_high(dx, r) * 120;
        v = mul_high(dy, r) * 120;
        t = mul_high(px, r) + x;
        c = mul_high(py, r) + z;
        BLOCK_SPAN_ADD(t, u, minX, maxX);
        BLOCK_SPAN_ADD(c, v, minZ, maxZ);

        /* blending with the backdrop */
        p = gHdmaSlots[1].draw;
        p += (80 - horizon) * gHdmaSlots[1].width;
        for (i = horizon; i > nearA; i--) {
            *p++ = 0x2047;
            *p++ = 0x1000;
        }
        for (i = nearA; i > nearB; i--) {
            s32 level;

            r = reciprocal(dist);
            level = ((mul_high(fog, r) >> 4) - 416) >> 5;
            *p++ = 0x2047;
            *p++ = level >= 0 ? (16 - level) | level << 8 : 16;
            dist -= distStep;
            fog -= fogStep;
        }

        /* the ground */
        width = gHdmaSlots[0].width;
        line = (struct LineA *)gHdmaSlots[0].draw;
        NEXT_LINE(line, width * (80 - nearA));
        dist = (sinP << 4) + nearA * distStep;
        for (i = nearA; i > -80; i--) {
            s32 u, v;

            r = reciprocal(dist);
            u = mul_high(dx, r);
            v = mul_high(dy, r);
            line->bg2pa = u;
            line->bg2cnt = 0xF08D;
            line->bg2x = mul_high(px, r) - u * 120 + x;
            line->bg2pc = v;
            dist -= distStep;
            line->bg2y = mul_high(py, r) - v * 120 + z;
            NEXT_LINE(line, width);
            px -= stepX;
            py -= stepY;
        }

        /* blocks that were not on the screen in the last frame */
        if (gRaceRegs.groundMinZ > minZ) {
            z0 = gRaceRegs.groundMinZ;
            ground_map_draw_rect(minX, minZ, maxX, z0);
        } else {
            z0 = minZ;
        }
        if (gRaceRegs.groundMaxZ < maxZ) {
            z1 = gRaceRegs.groundMaxZ;
            ground_map_draw_rect(minX, z1, maxX, maxZ);
        } else {
            z1 = maxZ;
        }
        if (gRaceRegs.groundMinX > minX)
            ground_map_draw_rect(minX, z0, gRaceRegs.groundMinX, z1);
        if (gRaceRegs.groundMaxX < maxX)
            ground_map_draw_rect(gRaceRegs.groundMaxX, z0, maxX, z1);
        gRaceRegs.groundMinX = minX;
        gRaceRegs.groundMinZ = minZ;
        gRaceRegs.groundMaxX = maxX;
        gRaceRegs.groundMaxZ = maxZ;
    }

    if (gRaceFlags & (1 << RACE_FLYBY)) {
        /* darker lines behind the text */
        p = gHdmaSlots[1].draw;
        p += gHdmaSlots[1].width * 122;
        *p++ = 0x2047;
        *p++ = 0;
        for (i = 0; i < 32; i++) {
            *p++ = 0x2047;
            *p++ = 11;
        }
        *p++ = 0x2047;
        *p = 0;
    }
    if (gRaceFlags & 0x10000)
        race_lines_squeeze_half();
    gHdmaSlots[0].swapDelay = 2;
    gHdmaSlots[1].swapDelay = 2;
    gHdmaSlots[2].swapDelay = 2;
}
