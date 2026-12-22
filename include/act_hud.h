#ifndef ACT_HUD_H
#define ACT_HUD_H

/* Pieces of the race display and their text */
#include "types.h"

#define HUD_FLAGS (1 << OBJ_SCREEN | 1)
#ifndef VERSION_PROTO
#define HUD_SPRITE_FLAGS (1 << OBJ_SCREEN | 1 << OBJ_SPRITE | 1)
#define FONT_BIG 3
#else
#define HUD_SPRITE_FLAGS HUD_FLAGS
#define FONT_BIG 2
#endif

/* Object.data of a message shown for some time */
struct HudTimerData {
    s32 timer;
};

extern s16 gTextWidth;
extern s16 gTextHeight;

/* Moves the piece so that the text just drawn has its centre at the position */
#define hud_center_text(obj) \
    (obj)->x -= gTextWidth / 2 << 8; \
    (obj)->y -= gTextHeight / 2 << 8

s32 text_length(s32 text);
s32 text_line_length(s32 text, s32 line);
void text_copy(char *dst, s32 text);
void strcat_w(char *dst, s32 dstWide, const char *src, s32 srcWide);
s32 strlen_w(const char *str, s32 wide);
s32 hud_char_width(u32 font, u8 c);
void hud_text_draw(const char *str, u32 font, u32 sprite, s32 x, s32 y);
void hud_text_draw_line(s32 text, s32 line, u32 font, u32 sprite, s32 x, s32 y);
void int_to_string(char *dst, s32 n);
void hud_text_draw_wave_id(s32 text, u32 font, u32 sprite, s32 x, s32 y, s32 scale);
void hud_text_draw_id(s32 text, u32 font, u32 sprite, s32 x, s32 y);

#endif
