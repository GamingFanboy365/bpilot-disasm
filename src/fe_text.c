/* Fonts, the language of the texts, and the text made of race sprites */
#include "frontend.h"

struct Glyph {
    s16 frame;                  /* -1 none */
    s8 width;
    u8 unk3;
};

struct HudFont {
    const void *gfx;
    const void *palette;
    s32 lineHeight;
    const struct Glyph *glyphs; /* from ' ' on */
};

struct Font;

/* A sprite of the race (struct Sprite in object.h) */
struct RaceSprite {
    s16 x;
    s16 y;
    u16 unk4;
    u16 flags;
    s16 frame;
    u16 scale;
    u16 unkC;
    u16 unkE;
    const void *palette;
    const void *gfx;
};

extern const struct Font *const gFonts[];
extern const struct HudFont gHudFont0;
extern const struct HudFont gHudFont1;
extern const struct HudFont gHudFont2;

extern s32 text_copy(char *dst, s32 text);
extern void text_copy_line(char *dst, s32 text, s32 line);
extern void text_block_load(s32 first, s32 a1);
extern void hud_text_draw(const char *str, u32 font, u32 sprite, s32 x, s32 y);
extern void hud_text_draw_wave(const char *str, u32 font, u32 sprite, s32 x, s32 y, s32 scale);
extern struct RaceSprite gSprites[256];
extern u8 gSpriteNext[256];

/* The prototype has no font 0; the others are one lower */
#ifdef VERSION_PROTO
#define HUD_FONT(n) ((n) - 1)
#else
#define HUD_FONT(n) (n)
#endif

static inline const struct HudFont *hud_font(u32 font)
{
    switch (font) {
#ifndef VERSION_PROTO
    case 0:
        return &gHudFont0;
#endif
    case HUD_FONT(1):
        return &gHudFont1;
    case HUD_FONT(2):
    case HUD_FONT(3):
        return &gHudFont2;
    }
    return NULL;
}

static inline s32 char_width(u32 font, char c)
{
    return hud_font(font)->glyphs[c - ' '].width;
}

const struct Font *font_get(s32 id)
{
    return gFonts[id & 0xFF];
}

void text_language_load(s32 when)
{
    switch (when) {
    case 0:
    case 1:
        text_block_load(10000, 0);
        text_block_load(0, 0);
        break;
    case 2:
        text_block_load(10000, 0);
        text_block_load(0, 0);
        break;
    case 3:
        text_block_load(10000, 0);
        text_block_load(0, 0);
        break;
    }
}

s32 hud_char_width(u32 font, char c)
{
    const struct HudFont *f;

    switch (font) {
#ifndef VERSION_PROTO
    case 0:
        f = &gHudFont0;
        break;
#endif
    case HUD_FONT(1):
        f = &gHudFont1;
        break;
    case HUD_FONT(2):
    case HUD_FONT(3):
        f = &gHudFont2;
        break;
    default:
        f = NULL;
        break;
    }
    return f->glyphs[c - ' '].width;
}

s32 hud_line_width(const char *str, u32 font)
{
    const struct HudFont *f;
    s32 width = 0;

    while (*str && *str != '\n') {
        char c = *str;

        switch (font) {
#ifndef VERSION_PROTO
        case 0:
            f = &gHudFont0;
            break;
#endif
        case HUD_FONT(1):
            f = &gHudFont1;
            break;
        case HUD_FONT(2):
        case HUD_FONT(3):
            f = &gHudFont2;
            break;
        default:
            f = NULL;
            break;
        }
        width += f->glyphs[c - ' '].width;
        str++;
    }
    return width;
}

void hud_text_measure(const char *str, u32 font)
{
    const struct HudFont *f;
    s32 width;

    switch (font) {
#ifndef VERSION_PROTO
    case 0:
        f = &gHudFont0;
        break;
#endif
    case HUD_FONT(1):
        f = &gHudFont1;
        break;
    case HUD_FONT(2):
    case HUD_FONT(3):
        f = &gHudFont2;
        break;
    default:
        f = NULL;
        break;
    }
    gTextWidth = 0;
    gTextHeight = 0;
    while (*str) {
        width = hud_line_width(str, font);
        if (gTextWidth < width)
            gTextWidth = width;
        while (*str && *str != '\n')
            str++;
        while (*str == '\n') {
            gTextHeight += f->lineHeight;
            str++;
        }
    }
}

void hud_text_draw_line(s32 text, s32 line, u32 font, u32 sprite, s32 x, s32 y)
{
    char buf[0x100];

    text_copy_line(buf, text, line);
    hud_text_draw(buf, font, sprite, x, y);
}

void hud_text_draw_id(s32 text, u32 font, u32 sprite, s32 x, s32 y)
{
    char buf[0x100];

    text_copy(buf, text);
    hud_text_draw(buf, font, sprite, x, y);
}

void hud_text_draw_wave_id(s32 text, u32 font, u32 sprite, s32 x, s32 y, s32 scale)
{
    char buf[0x100];

    text_copy(buf, text);
    hud_text_draw_wave(buf, font, sprite, x, y, scale);
}

/* The same with the x positions scaled (8.8); the rest of the chain stays */
void hud_text_draw_wave(const char *str, u32 font, u32 sprite, s32 x, s32 y, s32 scale)
{
    const struct HudFont *f;
    s32 charX, charY;

    hud_text_measure(str, font);
    f = hud_font(font);
    charX = x + gTextWidth / 2 - hud_line_width(str, font) / 2;
    charY = y;
    while (*str) {
        switch (*str) {
        case '\n':
            str++;
            charX = x + gTextWidth / 2 - hud_line_width(str, font) / 2;
            charY += f->lineHeight;
            break;
        case ' ':
            charX += char_width(font, ' ');
            str++;
            break;
        default:
            if (f->glyphs[*str - ' '].frame != -1) {
                struct RaceSprite *s = &gSprites[sprite];

                s->x = charX * scale >> 8;
                s->y = charY;
                s->scale = 0x100;
                s->flags = 0;
                s->gfx = f->gfx;
                s->palette = f->palette;
                s->frame = f->glyphs[*str - ' '].frame;
                sprite = gSpriteNext[sprite];
            }
            charX += char_width(font, *str);
            str++;
            break;
        }
    }
}
