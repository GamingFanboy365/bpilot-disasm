/* Texts: drawing letters into the tiles of a sprite */
#include "gba.h"
#include "textbox.h"

/* Adds h lines of 8 pixels to the tiles of the sprite, across the borders of tiles and OBJs */
void glyph_blit(const u32 *src, s16 x, s16 y, s16 h, struct Sprite *spr, const struct TextSpriteSize *size)
{
    u32 *dst = (u32 *)(spr->tile * 32 + 0x06010000);
    s32 words = size->pieceWidth * size->pieceHeight >> 3;
    s32 row = words * size->pieceTiles;
    s32 shift;
    s32 last, bit;

    last = size->pieceWidth - 8;
    while (x > last) {
        dst += words;
        x -= last;
    }
    dst += x & ~7;
    while (y >= size->pieceHeight) {
        dst += row;
        y -= size->pieceHeight;
    }
    dst += (y >> 3) * size->pieceWidth;
    bit = x & 7;
    dst += y & 7;
    h += y;
    shift = bit * 4;
    do {
        dst[0] |= *src << shift;
        dst[8] |= *src >> (32 - shift);
        y++;
        if ((y & 7) == 0) {
            if (y >= size->pieceHeight) {
                dst += row;
                dst -= words;
                dst += size->pieceWidth - 8;
                y -= size->pieceHeight;
                h -= size->pieceHeight;
            } else {
                dst += size->pieceWidth - 8;
            }
        }
        src++;
        dst++;
    } while (y < h);
}

/* Draws a letter and its accent; returns the width */
s32 text_draw_char(u16 c, u32 fontId, s32 x, s32 y, struct Sprite *spr, const struct TextSpriteSize *size)
{
    struct Font *font = font_get(fontId);
    const u32 *gfx;
    s32 width, i, j;
    u8 accent, letter;
    s32 skip;

    if (c == ' ') {
        width = font->glyphs[0].width;
    } else {
        width = font->glyphs[c - CH_FIRST].width;
        accent = font->glyphs[c - CH_FIRST].accent;
        letter = font->glyphs[c - CH_FIRST].tile;
        gfx = (u32 *)res_get(4, font->res);
        gfx += letter * font->glyphTiles * 8 + 1;
        y += font->accentHeight;
        if (font->width > 8) {
            for (j = 0; j < font->height; j += 8) {
                for (i = 0; i < font->width; i += 8) {
                    glyph_blit(gfx, x + i, y + j, 8, spr, size);
                    gfx += 8;
                }
            }
        } else {
            glyph_blit(gfx, x, y, font->lineHeight - font->accentHeight, spr, size);
        }
        if (accent) {
            gfx = (u32 *)res_get(4, font->res);
            gfx += accent * font->glyphTiles * 8 + 1;
            skip = font->accentSkip;
            while (skip > 7) {
                gfx += font->width;
                skip -= 8;
            }
            gfx += skip;
            y -= font->accentHeight;
            if (char_is_lower(c & 0xFF, fontId))
                y += font->accentLower;
            else if (char_is_upper(c & 0xFF, fontId))
                y += font->accentUpper;
            if (font->width > 8) {
                for (i = 0; i < font->width; i += 8) {
                    glyph_blit(gfx, x + i, y, font->accentHeight, spr, size);
                    gfx += 8;
                }
            } else {
                glyph_blit(gfx, x, y, font->accentHeight, spr, size);
            }
        }
    }
    return width;
}

s32 text_line_count(s32 id)
{
    u32 flags;
    s32 n = 1;
    const u8 *str = text_get(id, &flags);

    while (*str) {
        if (*str == CH_LINE)
            n++;
        str++;
    }
    return n;
}
