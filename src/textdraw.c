/* Text drawn into sprites, lengths, and numbers as text */
#include "gba.h"
#include "textbox.h"

extern u16 gFrameDelta;
extern s16 gSinTable256[256];

s32 text_length(s32 text)
{
    const u8 *str = text_get(text, NULL);
    s32 n = 0;

    while (*str++)
        n++;
    return n;
}

s32 text_line_length(s32 text, s32 line)
{
    const u8 *str = text_get(text, NULL);
    s32 n;

    while (line) {
        if (*str == CH_LINE)
            line--;
        str++;
    }
    n = 0;
    while (*str && *str != CH_LINE) {
        str++;
        n++;
    }
    return n;
}

/* Returns the flags of the text */
u32 text_copy(u8 *dst, s32 text)
{
    u32 flags;
    const u8 *str = text_get(text, &flags);

    while (*str)
        *dst++ = *str++;
    *dst = 0;
    return flags;
}

u32 text_copy_line(u8 *dst, s32 text, s32 line)
{
    u32 flags;
    const u8 *str = text_get(text, &flags);

    while (line) {
        while (*str != CH_LINE)
            str++;
        str++;
        line--;
    }
    while (*str && *str != CH_LINE)
        *dst++ = *str++;
    *dst = 0;
    return flags;
}

/* Up to 7 digits, without a sign */
void int_to_string(u8 *dst, s32 n)
{
    s32 started = 0;
    u8 digit;

    digit = 0;
    while (n >= 1000000) {
        digit++;
        n -= 1000000;
    }
    if (digit) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 100000) {
        digit++;
        n -= 100000;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 10000) {
        digit++;
        n -= 10000;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 1000) {
        digit++;
        n -= 1000;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 100) {
        digit++;
        n -= 100;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 10) {
        digit++;
        n -= 10;
    }
    if (digit || started)
        *dst++ = digit + '0';
    dst[0] = n + '0';
    dst[1] = 0;
}

/* Moves the letters of a text_sprite_create_custom sprite up and down */
void text_sprite_wave_on(s16 id)
{
    struct Sprite *spr = &gSprArray[id];
    struct SprAnim *anim;
    struct SprFrame *frame;
    struct SprPiece *piece;
    s16 last;
    u16 n;
    u8 angle;

    spr->flags |= SPRF_REDRAW;
    anim = (struct SprAnim *)(spr->data->anims[0] + (u32)spr->data);
    frame = anim->frames;
    n = (s16)(frame[1].pieces - frame[0].pieces) >> 2;
    anim->waveAngle += gFrameDelta * 16;
    angle = anim->waveAngle;
    last = 0;
    piece = (struct SprPiece *)(frame->pieces + (u32)anim);
    while (n) {
        piece->y = (gSinTable256[angle] * 2 >> 8) - last;
        last = gSinTable256[angle] * 2 >> 8;
        angle += 0x30;
        n--;
        piece++;
    }
}

void text_sprite_wave_off(s16 id)
{
    struct Sprite *spr = &gSprArray[id];
    struct SprAnim *anim;
    struct SprFrame *frame;
    struct SprPiece *piece;
    u16 n;

    spr->flags |= SPRF_REDRAW;
    anim = (struct SprAnim *)(spr->data->anims[0] + (u32)spr->data);
    frame = anim->frames;
    n = (s16)(frame[1].pieces - frame[0].pieces) >> 2;
    piece = (struct SprPiece *)(frame->pieces + (u32)anim);
    while (n) {
        n--;
        piece->y = 0;
        piece++;
    }
}

/* Width of the first line */
s32 text_line_width(const u8 *str, u32 font)
{
    struct Font *f = font_get(font);
    s32 width = 0;

    while (*str && *str != CH_PAGE && *str != CH_LINE) {
        if (*str >= CH_FIRST)
            width += f->glyphs[*str - CH_FIRST].width;
        else
            width += text_icon_width(*str);
        str++;
    }
    return width;
}

s32 text_align_x(const u8 *str, u32 flags, s32 width)
{
    s32 x = 0;

    if (flags & TEXTF_CENTER)
        x = (width - text_line_width(str, flags)) >> 1;
    else if (flags & TEXTF_RIGHT)
        x = width - text_line_width(str, flags);
    return x;
}

/* rec: a record of a text block, flags and then the text */
void text_measure_record(const u32 *rec, u32 font)
{
    font |= *rec++;
    text_measure((const u8 *)rec, font);
}

/* A sprite with a whole text; returns its number */
s16 text_sprite_create_str(const u8 *str, u32 flags)
{
    const u8 *p;
    struct Font *font;
    const struct TextSpriteSize *size;
    struct Sprite *spr;
    s16 id;
    s32 x;
    s32 y;

    if (flags & TEXTF_OWN_TILES) {
        id = text_sprite_create_custom(str, flags);
    } else {
        y = 0;
        font = font_get(flags);
        text_measure(str, flags);
        size = text_find_sprite_size(gTextWidth, gTextHeight);
        id = spr_create_pal(size->res, font->palette);
        spr = &gSprArray[id];
        spr->flags |= 0x400;
        spr_set_layer(id, 2, 0);
        mem_fill32(0, (u8 *)OBJ_VRAM + spr_frame_tile(spr) * 32, size->bytes);
        x = text_align_x(str, flags, gTextWidth);
        p = str;
        while (*p && *p != CH_PAGE) {
            if (*p == CH_LINE) {
                y += font->lineHeight;
                p++;
                x = text_align_x(p, flags, gTextWidth);
            } else {
                if (*p < CH_FIRST)
                    x += text_icon_place(*p, x, y, spr, font);
                else
                    x += text_draw_char(*p, flags, x, y, spr, size);
                p++;
            }
        }
    }
    return id;
}

s16 text_sprite_create(s32 text, u32 font)
{
    u32 flags;
    const u8 *str = text_get(text, &flags);

    return text_sprite_create_str(str, font | flags);
}

s16 text_sprite_create_line(s32 text, s32 line, u32 font)
{
    u8 *buf = mem_alloc(0x80, MEM_SPLIT);
    s16 id;

    text_copy_line(buf, text, line);
    id = text_sprite_create_str(buf, font);
    mem_free(buf);
    return id;
}

/* One letter as a sprite of its own, in double size if big is set */
s16 text_sprite_create_char(u8 c, u32 font, s32 big)
{
    struct Font *f = font_get(font);
    struct SprData *data = spr_data_alloc(1, MEM_CLEAR);
    struct SprAnim *anim;
    struct SprPiece *piece;
    struct Sprite *spr;
    const struct Glyph *glyph;
    const u8 *src;
    u8 *dst;
    s16 id;
    u16 tiles;

    if (big)
        tiles = spr_tiles_for_size(f->width * 2, f->height * 2);
    else
        tiles = spr_tiles_for_size(f->width, f->height);
    data->palette = f->palette;
    data->tileCount = tiles;
    anim = spr_data_anim(data, 0);
    piece = spr_frame_pieces(anim, spr_anim_frame_ptr(anim, 0));
    id = spr_create_custom(data);
    spr = &gSprArray[id];
    spr->flags |= 0x400;
    spr_set_layer(id, 2, 0);
    dst = (u8 *)OBJ_VRAM + spr->tile * 32;
    mem_fill32(0, dst, data->tileCount * 32);
    src = res_get(4, f->res);
    glyph = &f->glyphs[c - CH_FIRST];
    if (big)
        spr_piece_set(piece, -glyph->width >> 1, -f->lineHeight >> 1, f->width * 2, f->height * 2);
    else
        spr_piece_set(piece, -glyph->width >> 1, -f->lineHeight >> 1, f->width, f->height);
    src += *(s16 *)glyph * (f->height * (f->width / 8)) * 4 + 4;
    if (big) {
        CpuSet(src, dst, (f->height * f->width / 16 & 0x1FFFFF) | CPU_32BIT);
        CpuSet(src + 0x40, dst + 0x80, (f->height * f->width / 16 & 0x1FFFFF) | CPU_32BIT);
    } else {
        CpuSet(src, dst, (f->width * f->height / 8 & 0x1FFFFF) | CPU_32BIT);
    }
    return id;
}
