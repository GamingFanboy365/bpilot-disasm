#ifndef VOXEL_HUD_H
#define VOXEL_HUD_H

#include "voxel_sprite.h"

#define HUD_ELEMENTS 28

/* A piece of OBJ graphics to be copied while the screen is drawn */
struct HudTile {                /* 0x10 bytes */
    const void *src;
    u16 tile;
    u16 size;
    u8 phase;                   /* vcount_line_phase */
    struct HudTile *next;
};

struct HudTime {
    s32 res;                    /* the digits, the 11th picture is the colon */
    struct Sprite *sprite;
};

struct HudPos {
    s32 x;
    s32 y;
};

struct Hud {
    /* 000 */ s32 tileBase;
    /* 004 */ s32 tiles[HUD_ELEMENTS];
    /* 074 */ u32 elements;     /* mask */
    /* 078 */ u32 spriteFlags;  /* 0x40: hidden */
    /* 07C */ struct Sprite *sprites[HUD_ELEMENTS];
    /* 0EC */ struct HudPos pos[HUD_ELEMENTS];
    /* 1CC */ struct HudTile *lists[4][2];
    /* 1EC */ struct HudTile queue[40][2];
    /* 6EC */ s32 queued;
    /* 6F0 */ s32 queuedShown;
    /* 6F4 */ s32 queueBuffer;
    /* 6F8 */ s32 groupStarts[5];
    /* 70C */ struct HudTime lapTime;
    /* 714 */ struct HudTime splitTime;
    /* 71C */ s32 splitTimer;
    /* 720 */ s32 split;
    /* 724 */ s32 unk724;        /* only set to 0 */
    /* 728 */ s32 introTimer;   /* frames until the next course is shown */
    /* 72C */ s32 logoX;        /* 24.8 */
    /* 730 */ s32 logoY;
    /* 734 */ s32 logoTimer;
    /* 738 */ s32 logoSpeed;
    /* 73C */ u8 wrongWay;
    /* 740 */ s32 wrongWayTimer;
};

/* The elements */
#define HUD_PLACE 0
#define HUD_LAP_TIME 1
#define HUD_WRONG_WAY 2
#define HUD_SPLIT_ICON 3
#define HUD_SPLIT_SIGN 4
#define HUD_SPLIT_TIME 5
#define HUD_MAP 6
#define HUD_MAP_ICONS 7
#define HUD_WEAPON 15
#define HUD_LAPS 16
#define HUD_LAP 17
#define HUD_LAP_COUNT 18
#define HUD_JIGGIES 19
#define HUD_JIGGY 20
#define HUD_LOGO 21
#define HUD_PRESS_START 22
#define HUD_PREVIEW_TEXT 23
#define HUD_BOSS 24

extern struct Hud *gHud;

void hud_time_draw(struct HudTime *item, s32 time, s32 x, s32 y, u32 flags, s32 phase);
void hud_tile_queue_add(const void *src, s32 tile, s32 size, s32 phase);
void hud_tile_queue_clear(void);
s32 vcount_line_phase(s32 line);
s32 hud_is_hidden(void);
void hud_draw(void);
void hud_gfx_alloc(void);
void hud_sprites_create(void);

#endif
