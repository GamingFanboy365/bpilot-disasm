/* Texts: a sprite with a piece and tiles of its own for every letter */
#include "gba.h"
#include "textbox.h"

#define OBJ_TILES 0x06010000
#define TEXTF_ACCENT_LOW 0x2000 /* accents of capitals as low as those of small letters */

extern void spr_shape_round_up(s32 *w, s32 *h);

/* The tile (low byte) and accent of a letter, read together */
union GlyphCode {
    struct Glyph glyph;
    u16 code;
};

/* Draws a letter with its accent to dst, the tiles of its piece; returns the width. char_is_upper gets the number
   of the tile, not the letter, as c is used again */
static inline s32 font_draw_tiles(u32 *dst, u8 c, u32 flags)
{
    u32 *p = dst;
    struct Font *font = font_get(flags);
    s32 width = font->glyphs[c - CH_FIRST].width;
    u16 code = ((union GlyphCode *)&font->glyphs[c - CH_FIRST])->code;
    u8 accent = code >> 8;
    u32 *line;
    const u32 *gfx;
    s32 i, x, row, y;

    c = code;                   /* the tile from here on */
    if (accent) {
        const u32 *src;

        gfx = (u32 *)res_get(4, font->res);
        gfx += accent * font->glyphTiles * 8 + 1;
        for (i = 0; i <= font->accentSkip - 8; i += 8)
            gfx += font->width / 8 * 8;
        gfx += font->accentSkip - i;
        y = font->accentLower;
        if (!(flags & TEXTF_ACCENT_LOW) && char_is_upper(c, flags))
            y = font->accentUpper;
        for (i = 0; i <= y - 8; i += 8)
            p += font->width / 8 * 8;
        p += y - i;
        line = p;
        src = gfx;
        for (x = 0; x < font->width; x += 8) {
            p = line + x;
            gfx = src + x;
            i = 0;
            do {
                *p++ |= *gfx++;
                i++;
            } while (i < font->accentHeight);
        }
        p = dst;
    }
    gfx = (u32 *)res_get(4, font->res);
    gfx += c * font->glyphTiles * 8 + 1;
    for (i = 0; i <= font->accentHeight - 8; i += 8)
        p += font->width / 8 * 8;
    p += font->accentHeight - i;
    line = p;
    for (row = 0; row < font->height / 8; row++) {
        for (x = 0; x < font->width; x += 8) {
            p = line + (row * font->width + x);
            i = font->accentHeight;
            do {
                *p++ |= *gfx++;
                i++;
                if ((i & 7) == 0)
                    p += font->width - 8;
            } while (i < font->accentHeight + 8);
        }
    }
    return width;
}

s16 text_sprite_create_custom(const u8 *str, u32 flags)
{
    s32 w, h;
    struct SprPiece *piece;
    u32 *dst;
    s32 lastX, lastY;
    s32 x, y;
    struct Font *font;
    struct SprData *data;
    struct SprAnim *anim;
    struct Sprite *spr;
    s16 id;
    u16 tiles;
    const u8 *s;

    font = font_get(flags);
    text_measure(str, flags);
    x = y = 0;
    lastY = lastX = 0;
    data = spr_data_alloc((s16)gTextChars, 8);
    w = font->width;
    h = font->lineHeight;
    spr_shape_round_up(&w, &h);
    tiles = spr_tiles_for_size(w, h);
    data->palette = font->palette;
    data->tileCount = tiles * gTextChars;
    anim = spr_data_anim(data, 0);
    piece = spr_frame_pieces(anim, spr_anim_frame_ptr(anim, 0));
    id = spr_create_custom(data);
    if (id == -1)
        return -1;
    spr = &gSprArray[id];
    spr->flags |= 0x400;
    spr_set_layer(id, 2, 0);
    dst = (u32 *)(spr->tile * 32 + OBJ_TILES);
    mem_fill32(0, dst, data->tileCount * 32);
    s = str;
    while (*s && *s != CH_PAGE) {
        if (*s == CH_LINE) {
            y += font->lineHeight;
            x = text_align_x(s + 1, flags, gTextWidth);
        } else if (*s == ' ') {
            x += font->glyphs[0].width;
        } else {
            spr_piece_set(piece, x - lastX, y - lastY, w, h);
            lastX = x;
            lastY = y;
            x += font_draw_tiles(dst, *s, flags);
            dst += w / 8 * h;
            piece++;
        }
        s++;
    }
    return id;
}
