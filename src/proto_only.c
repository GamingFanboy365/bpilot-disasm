/* Functions of the September 2004 prototype that the release dropped (or put inline) */
#ifdef VERSION_PROTO
#include "gba.h"
#include "bg.h"
#include "sprite.h"
#include "hdma.h"
#include "wipe.h"
#include "rle.h"

/* struct GameSetup of object.h, as far as the bias of the racers goes */
struct BiasSetup {
    s16 mode;
    s16 sky;
    s16 character[8];           /* 0x04 */
    u8 unk14[0x3A - 0x14];
    u8 grid[8];                 /* 0x3A: racer of each starting place */
    s32 bias[9];                /* 0x44: against each character */
    u8 unk68[0x84 - 0x68];
    s16 racerCount;             /* 0x84 */
};

extern struct BiasSetup gGameSetup;
extern s32 gRacePlayerCount;
/* How much each character likes the others, of Diddy Kong Pilot */
extern const s32 gCharBiasTable[9][9];
extern s32 gLinkGameUnk;

extern u32 rng_b_u16(void);

/* The computer's racers by their bias, then player 1 */
void race_grid_setup_cup(void)
{
    s32 bias[8];
    s32 slot[8];
    s32 count = 0;
    s32 i, j, t, n;

    n = gRacePlayerCount;
    for (i = 0; i < gGameSetup.racerCount - gRacePlayerCount; i++) {
        slot[i] = n;
        bias[i] = gGameSetup.bias[gGameSetup.character[n]];
        for (j = i; j > 0 && bias[j] <= bias[j - 1]; j--) {
            t = bias[j];
            bias[j] = bias[j - 1];
            bias[j - 1] = t;
            t = slot[j];
            slot[j] = slot[j - 1];
            slot[j - 1] = t;
        }
        count++;
        n++;
    }
    slot[count] = 0;
    bias[count] = 0;
    for (i = 0; i < gGameSetup.racerCount; i++)
        gGameSetup.grid[i] = slot[i];
}

/* The computer's racers by their bias, then all players */
void race_grid_setup(void)
{
    s32 bias[8];
    s32 slot[8];
    s32 count = 0;
    s32 i, j, t, n;

    n = gRacePlayerCount;
    for (i = 0; i < gGameSetup.racerCount - gRacePlayerCount; i++) {
        slot[i] = n;
        bias[i] = gGameSetup.bias[gGameSetup.character[n]];
        for (j = i; j > 0 && bias[j] <= bias[j - 1]; j--) {
            t = bias[j];
            bias[j] = bias[j - 1];
            bias[j - 1] = t;
            t = slot[j];
            slot[j] = slot[j - 1];
            slot[j - 1] = t;
        }
        count++;
        n++;
    }
    for (i = 0; i < gRacePlayerCount; i++) {
        slot[count] = i;
        bias[count++] = 0;
    }
    for (i = 0; i < gGameSetup.racerCount; i++)
        gGameSetup.grid[i] = slot[i];
}

void setup_char_bias(void)
{
    s32 i;

    for (i = 0; i < 9; i++)
        gGameSetup.bias[i] = gCharBiasTable[gGameSetup.character[0]][i];
}

void char_bias_random(void)
{
    s32 i;

    for (i = 0; i < 9; i++)
        gGameSetup.bias[i] = ((rng_b_u16() & 0xFFFF) >> 1) + 0x4000;
}

void clear_char_bias(void)
{
    s32 i;

    for (i = 0; i < 9; i++)
        gGameSetup.bias[i] = 0;
}

s32 spr_get_frame(s32 id)
{
    struct Sprite *spr = &gSprArray[id];

    return spr->frame;
}

s32 spr_get_anim(s32 id)
{
    struct Sprite *spr = &gSprArray[id];

    return spr->anim;
}

s32 spr_get_pal_slot(s32 id)
{
    struct Sprite *spr = &gSprArray[id];

    return spr->palSlot;
}

void bg_system_alloc(void)
{
    gBgSystem = mem_alloc(sizeof(struct BgSystem), MEM_CLEAR | MEM_SPLIT);
}

/* Three more ways to start a wipe that stays on the screen */
extern const s16 gWipeShapeHold[];

s32 wipe_shape2_start_hold(void)
{
    u16 colour[2];

    colour[0] = 0x3FF;
    colour[1] = 0x3FF;
    pal_bg_save(&gWipe.savedColour, 0, 1);
    pal_bg_restore(colour, 0, 1);
    gPalBgDirty |= 1;
    gWipe.shape = 13;
    gWipe.edges = gWipeShapeHold;
    gWipe.rows = 82;
    gWipe.frames = 0;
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

s32 wipe_start_hold(void)
{
    u16 colour[2];

    if (!wipe_start(11, 0))
        return 0;
    colour[0] = 0x1A37;
    colour[1] = 0x1A37;
    pal_bg_save(&gWipe.savedColour, 0, 1);
    pal_bg_restore(colour, 0, 1);
    gPalBgDirty |= 1;
    gWipe.phase = 1;
    gWipe.timer = 0;
    wipe_hold_update();
    return 1;
}

s32 wipe_start_hold_to(void)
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
    wipe_hold_update_to(1);
    return 1;
}

struct WipeTriangle {
    s32 x[3];
    s32 y[3];
    s32 scale[3];
};

extern s32 div(s32 denom, s32 num);

/* One edge of a shape into the lines of a window, up and down from y */
void wipe_edge_draw(struct Wipe *w, s32 x, s32 y, s32 scale, s32 window, s32 closeRest)
{
    s32 step = div(scale, 0x1000000);
    const s16 *shape = w->edges;
    s32 first = shape[0];
    const s16 *edges = shape + 2;
    s32 rows = w->rows;
    s32 pos;
    s32 line, row, left, right;
    u16 *dst;

    pos = first << 8;
    dst = gHdmaSlots[1].draw + (y * 2 + window) - 2;
    for (line = y - 1; line >= 0; line--) {
        row = pos >> 8;
        if (row < 0) {
            if (closeRest) {
                while (line-- >= 0) {
                    *dst = CLOSED;
                    dst -= 2;
                }
            }
            break;
        }
        if (w->interlaced && (((w->frames ^ line) & 1) == 0)) {
            *dst = CLOSED;
        } else {
            left = edges[row * 2];
            right = edges[row * 2 + 1];
            left = ((left * scale) >> 16) + x;
            right = ((right * scale) >> 16) + x;
            if (left < 0)
                left = 0;
            if (right > 240)
                right = 240;
            *dst = left << 8 | right;
        }
        pos -= step;
        dst -= 2;
    }
    pos = first << 8;
    dst = gHdmaSlots[1].draw + (y * 2 + window);
    for (line = y; line < 160; line++) {
        row = pos >> 8;
        if (row >= rows) {
            if (closeRest) {
                while (line++ < 160) {
                    *dst = CLOSED;
                    dst += 2;
                }
            }
            break;
        }
        if (w->interlaced && (((w->frames ^ line) & 1) == 0)) {
            *dst = CLOSED;
        } else {
            left = edges[row * 2];
            right = edges[row * 2 + 1];
            left = ((left * scale) >> 16) + x;
            right = ((right * scale) >> 16) + x;
            if (left < 0)
                left = 0;
            if (right > 240)
                right = 240;
            *dst = left << 8 | right;
        }
        pos += step;
        dst += 2;
    }
}

void wipe_triangle_draw(struct WipeTriangle *t)
{
    wipe_edge_draw(&gWipe, t->x[0], t->y[0], t->scale[0] << 8, 0, 1);
    wipe_edge_draw(&gWipe, t->x[1], t->y[1], t->scale[1] << 8, 1, 1);
    wipe_edge_draw(&gWipe, t->x[2], t->y[2], t->scale[2] << 8, 0, 0);
    gWipe.frames++;
}

void wipe_two_edges_draw(s32 x1, s32 y1, s32 scale1, s32 x2, s32 y2, s32 scale2)
{
    wipe_edge_draw(&gWipe, x1, y1, scale1, 0, 1);
    wipe_edge_draw(&gWipe, x2, y2, scale2, 1, 1);
    gWipe.frames++;
}

/* Empties the key recorder */
void link_record_reset(void)
{
    s32 i;

    rle8_clear(&gLinkRecordSkips);
    for (i = 0; i < 4; i++) {
        rle16_clear(&gLinkRecordKeys1[i]);
        rle16_clear(&gLinkRecordKeys2[i]);
    }
    gLinkGameUnk = 1;
}
#endif
