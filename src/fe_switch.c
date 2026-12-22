/* Front end: the moving background, times, texts of the shop, the old pause menu */
#include "frontend.h"

extern s32 wrap_range(s32 value, s32 lo, s32 hi);
extern void fe_bg_scroll_wrap_y(s32 layer);
extern void format_time(char *dst, s32 frames, s32 len);

extern void fe_windows_close(void);
extern void pal_bg_load(s32 palette);
extern void win_open(void);
extern void *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom);

extern const s32 gFeBackgroundPalettes[];

/* Position of a layer in the background system */
struct BgScroll {
    s32 x;
    s32 y;
    u8 unk8[0x4C];
};

struct BgScrolls {
    u8 unk0[0x54];
    struct BgScroll layers[4];
};

#ifdef VERSION_PROTO
#define FE_WIN_TIMER (*(s32 *)((u8 *)gFe + 0x1D14))
#else
#define FE_WIN_TIMER (*(s32 *)((u8 *)gFe + 0x1D2C))
#endif

void fe_bg_scroll_update(void)
{
    s32 i;

    if (gFe->bgFade == 0 || gFe->bgFade == 8) {
        switch (gGameMode.state) {
        case 0:
        case 1:
        case 2:
        case 8:
        case 15:
        case 19:
        case 24:
        case 25:
        case 29:
        case 34:
        case 62:
        case 63:
        case 64:
        case 65:
        case 67:
            gFe->scroll[1].x += 0x80;
            break;
        case 26:
        case 30:
            gFe->scroll[1].x += 0x80;
            break;
        case 12:
            gFe->scroll[1].x += 0x80;
            gFe->scroll[0].y += 0x20;
            fe_bg_scroll_wrap_y(0);
            break;
        case 21:
            gFe->scroll[1].x += 0x80;
            fe_bg_scroll_wrap_y(1);
            break;
        case 3:
        case 4:
        case 5:
        case 6:
        case 9:
        case 10:
        case 37:
        case 38:
        case 40:
        case 41:
        case 46:
        case 47:
        case 50:
        case 51:
        case 53:
        case 54:
        case 55:
        case 59:
        case 68:
        case 69:
        case 71:
            gFe->scroll[1].x += 0x80;
            gFe->scroll[0].y -= 0x20;
            fe_bg_scroll_wrap_y(0);
            break;
        case 20:
            gFe->scroll[2].x += 0x80;
            if (FE_WIN_TIMER > 30 && gFe->scroll[0].x < 0x1E000) {
                gFe->scroll[0].x += 0x100;
                gFe->scroll[1].x += 0x100;
                gFe->scroll[2].x += 0x100;
            }
            break;
        }
    }
    for (i = 0; i < 4; i++) {
        ((struct BgScrolls *)gBgSystem)->layers[i].x = gFe->scroll[i].x;
        ((struct BgScrolls *)gBgSystem)->layers[i].y = gFe->scroll[i].y;
    }
}

/* 0, 1: records of the course, 2: race time, 3 to 7: lap times */
void fe_time_sprite(struct FeItem *item, s32 kind)
{
    char *text = mem_alloc(0x100, 8);
    s32 time;

    switch (kind) {
    case 0:
        time = gSave.raceRecords[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.timeTrialClass];
        if (item->sprite != -1)
            spr_free(item->sprite);
        break;
    case 1:
        time = gSave.lapRecords[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.timeTrialClass];
        if (item->sprite != -1)
            spr_free(item->sprite);
        item->sprite = text_sprite_create_str(text, 1);
        break;
    case 2:
        time = gGameMode.raceTime;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        {
            s32 offset = kind * 4 + 0xBC;   /* from raceTime on: 3 to 5 the laps */

            time = *(s32 *)((u8 *)&gGameMode + offset);
        }
        break;
    default:
        time = -1;
        break;
    }
    format_time(text, time, 14);
    item->sprite = text_sprite_create_str(text, 1);
    mem_free(text);
}

s32 shop_item_text_get(void)
{
    switch (gFe->shopEntry->price) {
    case 0x9E:
        return 0x9F;
    case 0xA2:
        return 0xA3;
    case 0xA6:
        return 0xA7;
    case 0xAA:
        return 0xAD;
    case 0xBA:
        return 0xBB;
    case 0xBE:
        return 0xBF;
    case 0xC2:
        return 0xC3;
    case 0xC6:
        return 0xC8;
    }
    return -1;
}

/* 0 to 3; the compiler does not load the field again after a store to an s32, so its type is an enum */
enum FeBackground { BACKGROUND_0, BACKGROUND_1, BACKGROUND_2, BACKGROUND_3 };
#define FE_BACKGROUND (*(enum FeBackground *)&gFe->background)

/* 1 when the fade is finished */
s32 fe_bg_crossfade_update(void)
{
    s32 done = 0;

    switch (gFe->bgFade) {
    case 5:
        gFe->bgFade = 0;
        done = 1;
        break;
    case 3:
        gFe->scroll[0].x = gFe->nextBackground << 16;
        gFe->scroll[0].y = FE_BACKGROUND * 288 << 8;
        pal_bg_load(gFeBackgroundPalettes[FE_BACKGROUND]);
        *(u16 *)gFe->unk6 = gFe->brightness - 1;
        gFe->bgFade = 4;
        break;
    case 6:
        win_open();
        gFe->blend = 0;
        fe_bg_blend_apply();
        if (gFe->windowFlags & 1)
            gFe->windows[0] = win_draw_frame(8, 0x88, 0xE8, 0xA0);
        if ((u32)gFe->windowFlags >> 1 & 1)
            gFe->windows[1] = win_draw_frame(0x28, 0x28, 0xC8, 0x70);
        gFe->bgFade = 7;
        break;
    case 7:
        gFe->blend += 16;
        if (gFe->blend > 0x80) {
            gFe->blend = 0x80;
            gFe->bgFade = 8;
        }
        break;
    case 2:
        gFe->blend -= 20;
        if (gFe->blend < 0) {
            gFe->blend = 0;
            gFe->bgFade = 3;
        }
        break;
    case 10:
        fe_windows_close();
        gFe->blend = 0x100;
        blend_set_first(2, 16);
        blend_set_second(0x1C, 16);
        fe_bg_blend_apply();
        gFe->bgFade = 0;
        break;
    case 4:
        gFe->blend += 16;
        if (gFe->blend > 0x100) {
            gFe->blend = 0x100;
            gFe->bgFade = 5;
        }
        break;
    case 9:
        gFe->blend -= 20;
        if (gFe->blend < 0) {
            gFe->blend = 0;
            gFe->bgFade = 10;
        }
        break;
    case 0:
        if (gFe->windowFlags)
            gFe->bgFade = 6;
        break;
    case 1:
        gFe->bgFade = 2;
        break;
    }
    return done;
}
