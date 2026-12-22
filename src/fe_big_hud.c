/* Text made of race sprites; the rest is in fe_text.c */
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

extern const struct HudFont gHudFont0;
extern const struct HudFont gHudFont1;
extern const struct HudFont gHudFont2;

extern s32 hud_line_width(const char *str, u32 font);
extern void hud_text_measure(const char *str, u32 font);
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

/* Centred on x + the width / 2; "sprite" is the first of a chain of race sprites */
void hud_text_draw(const char *str, u32 font, u32 sprite, s32 x, s32 y)
{
    struct RaceSprite *s;
    const struct HudFont *f;
    s32 charX, charY;

    hud_text_measure(str, font);
    f = hud_font(font);
    charX = x + gTextWidth / 2 - hud_line_width(str, font) / 2;
    charY = y;
    while (*str) {
        switch (*str) {
        case '\n':
            charX = x + gTextWidth / 2 - hud_line_width(str + 1, font) / 2;
            charY += f->lineHeight;
            str++;
            break;
        case ' ':
            charX += char_width(font, ' ');
            str++;
            break;
        default:
            if (f->glyphs[*str - ' '].frame != -1) {
                s = &gSprites[sprite];
                s->x = charX;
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
#ifndef VERSION_PROTO
    /* the rest of the chain shows nothing */
    if (sprite != 0xFF) {
        do {
            gSprites[sprite].gfx = NULL;
            gSprites[sprite].palette = NULL;
            sprite = gSpriteNext[sprite];
        } while (sprite != 0xFF);
    }
#endif
}
