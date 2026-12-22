/* Texts: button symbols, windows, speech bubbles, dialogs and drawing into sprites */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"
#include "voxel_system.h"
#include "voxel_camera.h"

extern struct VoxelBgSystem *gBgSystem;
#include "voxel_util.h"
#include "voxel_text.h"

#define BGL_CUSTOM 0x100        /* tiles and map are written by the program */

extern u16 *gPalBgBuffer;
extern u16 gTextWavePhase;
extern s32 char_is_lower(s32 c, u32 font);
extern s32 char_is_upper(s32 c, u32 font);
extern s16 gSinTable256[256];

void text_icons_clear(void)
{
    gTextIcons = NULL;
}

void text_icons_init(void)
{
    struct TextIcon *icon;
    s32 i;

    icon = gTextIcons = heap_alloc(TEXT_ICONS * sizeof(struct TextIcon), MEM_CLEAR);
    for (i = 0; i < TEXT_ICONS; i++) {
        icon->def = NULL;
        icon++;
    }
    if (sprite_gfx_is_compressed(0x23))
        sprite_gfx_load(0x23);
}

void text_icons_update(void)
{
    struct TextIcon *icon = gTextIcons;
    s32 i;

    for (i = TEXT_ICONS - 1; i >= 0; icon++, i--) {
        if (icon->def) {
            if (icon->text->res != icon->textRes) {
                text_icon_free(icon);
            } else {
                if (icon->sprite == -1) {
                    icon->sprite = sprite_create(icon->def->res);
                    if (icon->sprite != -1)
                        sprite_set_anim(icon->sprite, icon->def->anim, 0);
                }
                if (icon->sprite != -1) {
                    switch (icon->def->mode) {
                    case 0:
                        break;
                    case 1:
                        sprite_anim_once(icon->sprite, icon->def->speed);
                        break;
                    case 2:
                        sprite_step_anim(icon->sprite, icon->def->speed);
                        break;
                    case 3:
                        sprite_anim_pingpong(icon->sprite, icon->def->speed);
                        break;
                    }
                    sprite_set_layer(icon->sprite, icon->text->layer - 1, icon->text->priority);
                    sprite_draw_at(icon->sprite, icon->text->x + icon->x, icon->text->y + icon->y, (u8)icon->text->flags);
                }
            }
        }
    }
}

void text_icon_free(struct TextIcon *icon)
{
    icon->def = NULL;
    if (icon->sprite != -1) {
        sprite_destroy(icon->sprite);
        icon->sprite = -1;
    }
}

/* The counter never moves: without a free one the search runs on behind the array */
struct TextIcon *text_icon_find_free(void)
{
    struct TextIcon *icon = gTextIcons;
    s32 i;

    for (i = 0; i < TEXT_ICONS; icon++) {
        if (icon->def == NULL)
            return icon;
    }
    return NULL;
}

s32 text_icon_width(u8 code)
{
    const struct TextIconDef *def = gTextIconTable;
    u32 i;

    for (i = 0; i < 9; def++, i++) {
        if (def->code == code)
            return def->width;
    }
    return 0;
}

/* Puts a button symbol on a text sprite; returns its width */
s32 text_icon_place(u8 code, s16 x, s16 y, struct Sprite *text, struct Font *font)
{
    const struct TextIconDef *def = gTextIconTable;
    struct TextIcon *icon;
    u32 i;

    for (i = 0; i < 9; def++, i++) {
        if (def->code == code) {
            icon = text_icon_find_free();
            if (icon) {
                icon->unk2 = 0;
                icon->text = text;
                icon->textRes = text->res;
                icon->def = def;
                icon->x = x;
                icon->y = y + font->lineHeight;
                icon->sprite = -1;
                return def->width;
            }
            break;
        }
    }
    return 0;
}

void win_close(void)
{
    heap_free(gTextWindow);
    gTextWindow = NULL;
}

/* Map entry for tile n of the frames */
#define WIN_TILE(n) ((gTextWindow->palette << 12) | (gBgSystem->layers[gTextWindow->layer].baseTile + (n)))
#define WIN_EMPTY (gBgSystem->layers[gTextWindow->layer].baseTile | (gTextWindow->palette << 12))
#define TILE_HFLIP 0x400
#define TILE_VFLIP 0x800

s32 text_at_end(const u8 *str, u32 font)
{
    if (*str == 0)
        return 1;
    return 0;
}

void textobj_free(struct TextObj *obj)
{
    if (obj->copy)
        heap_free(obj->copy);
    heap_free(obj);
}

/* Size of a page in pixels -> gTextWidth, gTextHeight; letters without spaces -> gTextChars */
void text_measure(const u8 *str, u32 font)
{
    struct Font *f = font_get(font);
    s32 width = 0;
    s32 widest = 0;
    s32 height;

    gTextChars = 0;
    height = f->lineHeight;
    while (*str && *str != CH_PAGE) {
        if (*str == CH_LINE) {
            height += f->lineHeight;
            if (width > widest)
                widest = width;
            width = 0;
        } else if (*str < CH_FIRST) {
            width += text_icon_width(*str);
        } else {
            width += f->glyphs[*str - CH_FIRST].width;
            if (*str != ' ')
                gTextChars++;
        }
        str++;
    }
    if (width > widest)
        widest = width;
    gTextWidth = widest;
    gTextHeight = height;
}

/* Returns 1 (and frees the object) after the last page */
s32 textobj_next_page(struct TextObj *obj)
{
    obj->spr = NULL;
    obj->pageDone = 0;
    if (text_at_end(obj->pos, obj->font)) {
        textobj_free(obj);
        return 1;
    }
    obj->pos++;
    text_measure(obj->pos, obj->font);
    obj->width = gTextWidth;
    obj->height = gTextHeight;
    return 0;
}

struct TextObj *textobj_create_str(const u8 *str, u32 font, s32 x, s32 y)
{
    struct TextObj *obj = heap_alloc(sizeof(struct TextObj), MEM_CLEAR);

    obj->copy = heap_alloc(strlen_w((const s8 *)str, font) + 1, MEM_CLEAR);
    strcpy_w(obj->copy, font, str, font);
    text_measure(obj->copy, font);
    obj->width = gTextWidth;
    obj->height = gTextHeight;
    obj->font = font;
    obj->pos = obj->copy;
    obj->x = x;
    obj->y = y;
    obj->spr = NULL;
    return obj;
}

struct TextObj *textobj_create(s32 text, s32 x, s32 y, u32 font)
{
    struct TextObj *obj = heap_alloc(sizeof(struct TextObj), MEM_CLEAR);
    u32 flags;

    u8 *str = text_get(text, &flags);
    obj->font = flags | font;
    obj->pos = str;
    text_measure(str, obj->font);
    obj->width = gTextWidth;
    obj->height = gTextHeight;
    obj->x = x;
    obj->y = y;
    obj->spr = NULL;
    return obj;
}

/* Box around a text above a point, with a tail to the left (0) or right; -1: no tail.
 * x and y get the position of the text */
struct WinFrame *speech_bubble_place(const u8 *str, s32 *x, s32 *y, s8 speaker, u32 font)
{
    struct WinFrame *frame;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    s32 tail;
    u16 *map;

    text_measure(str, font);
    tail = *x;
    *y -= 16;
    *x -= gTextWidth / 2;
    *y -= gTextHeight;
    if (*x < 12)
        *x = 12;
    if (*x + gTextWidth > 228)
        *x += 228 - (*x + gTextWidth);
    left = (*x - 4) & ~7;
    top = (*y - 4) & ~7;
    right = (*x + gTextWidth + 8) & ~7;
    bottom = (*y + gTextHeight + 8) & ~7;
    *x = (right - left) / 2 - gTextWidth / 2 + left;
    *y = (bottom - top) / 2 - gTextHeight / 2 + top;
    frame = win_draw_frame(left, top, right, bottom);
    if (speaker != -1) {
        if (speaker != 0) {
            tail -= 19;
            tail &= ~7;
            tail >>= 3;
            bottom >>= 3;
            map = gTextWindow->map;
            map[bottom * 32 + tail] = WIN_TILE(6) | TILE_HFLIP;
            map[bottom * 32 + tail - 1] = WIN_TILE(7) | TILE_HFLIP;
            map[(bottom + 1) * 32 + tail] = WIN_TILE(8) | TILE_HFLIP;
            map[(bottom + 1) * 32 + tail - 1] = WIN_TILE(9) | TILE_HFLIP;
            frame->tailX = tail - 1;
            frame->tailY = bottom;
        } else {
            tail += 19;
            tail &= ~7;
            tail >>= 3;
            bottom >>= 3;
            map = gTextWindow->map;
            map[bottom * 32 + tail] = WIN_TILE(6);
            map[bottom * 32 + tail + 1] = WIN_TILE(7);
            map[(bottom + 1) * 32 + tail] = WIN_TILE(8);
            map[(bottom + 1) * 32 + tail + 1] = WIN_TILE(9);
            frame->tailX = tail;
            frame->tailY = bottom;
        }
    }
    return frame;
}

/* The smallest sprite that holds a text */
const struct TextSpriteSize *text_find_sprite_size(s32 width, s32 height)
{
    const struct TextSpriteSize *best = NULL;
    const struct TextSpriteSize *size = gTextSpriteSizes;
    s32 i;

    for (i = 0; (u32)i < 28; size++, i++) {
        if (size->width >= width && size->height >= height) {
            if (best == NULL || size->bytes < best->bytes)
                best = size;
        }
    }
    return best;
}

struct TextBox *speech_bubble_create(s32 text, s32 x, s32 y, u32 font, s8 speaker)
{
    struct TextBox *box = heap_alloc(sizeof(struct TextBox), MEM_CLEAR);

    box->font = font;
    box->text = textobj_create(text, x, y, font);
    box->speaker = speaker;
    box->x = x;
    box->y = y;
    box->state = 0;
    box->oldState = -1;
    box->blend = 0x1000;
    REG_BLDALPHA = 0x1000;
    return box;
}

struct TextBox *speech_bubble_create_str(const u8 *str, u32 font, s32 x, s32 y, s8 speaker)
{
    struct TextBox *box = heap_alloc(sizeof(struct TextBox), MEM_CLEAR | MEM_IWRAM);

    box->font = font;
    box->text = textobj_create_str(str, font, x, y);
    box->speaker = speaker;
    box->x = x;
    box->y = y;
    box->state = 0;
    box->oldState = -1;
    box->blend = 0x1000;
    REG_BLDALPHA = 0x1000;
    return box;
}

struct TextBox *dialog_create(s32 text, s32 left, s32 right, s32 top, s32 bottom, u32 font, struct WinFrame *frame)
{
    struct TextBox *box = heap_alloc(sizeof(struct TextBox), MEM_CLEAR);

    box->font = font;
    box->left = left;
    box->top = top;
    box->right = right;
    box->bottom = bottom;
    box->text = textobj_create(text, 0, 0, font);
    box->speaker = -1;
    box->x = 0;
    box->y = 0;
    box->oldState = -1;
    if (frame == NULL) {
        box->state = 0;
        box->frame = win_draw_frame(box->left, box->top, box->right, box->bottom);
        box->blend = 0x1000;
        REG_BLDALPHA = 0x1000;
    } else {
        box->frame = frame;
        box->state = 1;
    }
    return box;
}

struct TextBox *dialog_create_str(const u8 *str, u32 font, s32 left, s32 right, s32 top, s32 bottom)
{
    struct TextBox *box = heap_alloc(sizeof(struct TextBox), MEM_CLEAR | MEM_IWRAM);

    box->left = left;
    box->top = top;
    box->right = right;
    box->bottom = bottom;
    box->text = textobj_create_str(str, font, 0, 0);
    box->speaker = -1;
    box->x = 0;
    box->y = 0;
    box->state = 0;
    box->oldState = -1;
    box->frame = win_draw_frame(box->left, box->top, box->right, box->bottom);
    box->blend = 0x1000;
    REG_BLDALPHA = 0x1000;
    return box;
}

/* Writes the rest of the page at once */
void textobj_finish(struct TextObj *obj, struct Font *font)
{
    u8 *str;

    obj->pageDone = 1;
    str = obj->pos;
    while (*str && *str != CH_PAGE) {
        if (*str == CH_LINE) {
            obj->curY += font->lineHeight;
            obj->curX = text_align_x(str + 1, obj->font, obj->width);
        } else if (*str < CH_FIRST) {
            obj->curX += text_icon_place(*str, obj->curX, obj->curY, obj->spr, font);
        } else {
            obj->curX += text_draw_char(*str, obj->font, obj->curX, obj->curY, obj->spr, obj->size);
        }
        str++;
        obj->pos++;
    }
}

/* Returns 1 when the dialog is closed (and freed) */
s32 dialog_update(struct TextBox *box)
{
    s32 x;
    s32 y;
    s32 level;

    box->changed = 0;
    if (box->oldState != box->state) {
        box->changed = 1;
        box->oldState = box->state;
    }
    switch (box->state) {
    case 0:
        if (box->changed) {
            text_center_in_box(box->text->pos, box->text->font, box->left, box->top, box->right, box->bottom, &x, &y);
            box->text->x = x;
            box->text->y = y;
        }
        if (gFrameCount & 1) {
            level = box->blend;
            level &= 0x1F;
            if (level == 8) {
                box->state = 1;
            } else {
                level++;
                box->blend = ((16 - level) << 8) | level;
                REG_BLDALPHA = box->blend;
            }
        }
        break;
    case 1:
        if (textobj_update(box->text, gJoyHeld.pressed)) {
            box->state = 2;
            box->text = NULL;
        } else if (box->text->spr == NULL) {
            text_center_in_box(box->text->pos, box->text->font, box->left, box->top, box->right, box->bottom, &x, &y);
            box->text->x = x;
            box->text->y = y;
        }
        if (gJoyHeld.pressed & 8) {
            if (box->text) {
                if (box->text->spr) {
                    sprite_free_p(box->text->spr);
                    box->text->spr = NULL;
                }
                textobj_free(box->text);
                box->text = NULL;
            }
            box->state = 2;
        }
        break;
    case 2:
        if (gFrameCount & 1) {
            level = box->blend;
            level &= 0x1F;
            if (level == 0) {
                win_erase(box->frame);
                heap_free(box);
                return 1;
            }
            level--;
            box->blend = ((16 - level) << 8) | level;
            REG_BLDALPHA = box->blend;
        }
        break;
    }
    return 0;
}

/* Returns 1 when the bubble is closed (and freed) */
s32 speech_bubble_update(struct TextBox *box)
{
    s32 x;
    s32 y;

    box->changed = 0;
    if (box->oldState != box->state) {
        box->changed = 1;
        box->oldState = box->state;
    }
    switch (box->state) {
    case 0:
        if (box->changed) {
            x = box->x;
            y = box->y;
            box->frame = speech_bubble_place(box->text->pos, &x, &y, box->speaker, box->text->font);
            box->text->x = x;
            box->text->y = y;
        }
        if (gFrameCount & 1) {
            s32 level = box->blend;

            level &= 0x1F;
            if (level == 8) {
                box->state = 1;
            } else {
                level++;
                box->blend = ((16 - level) << 8) | level;
                REG_BLDALPHA = box->blend;
            }
        }
        break;
    case 1:
        if (textobj_update(box->text, gJoyHeld.pressed)) {
            box->text = NULL;
            box->state = 2;
        } else if (box->text->spr == NULL) {
            box->state = 2;
        }
        break;
    case 2:
        if (gFrameCount & 1) {
            s32 level = box->blend;

            level &= 0x1F;
            if (level == 0) {
                win_erase(box->frame);
                if (box->text == NULL) {
                    heap_free(box);
                    return 1;
                }
                box->state = 0;
            } else {
                level--;
                box->blend = ((16 - level) << 8) | level;
                REG_BLDALPHA = box->blend;
            }
        }
        break;
    }
    return 0;
}

/* Up to 7 digits, without a sign */
void int_to_string(u8 *dst, s32 n)
{
    s32 started = 0;
    u8 digit;

    digit = 0;
    while (n >= 1000000) {
        n -= 1000000;
        digit++;
    }
    if (digit) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 100000) {
        n -= 100000;
        digit++;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 10000) {
        n -= 10000;
        digit++;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 1000) {
        n -= 1000;
        digit++;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 100) {
        n -= 100;
        digit++;
    }
    if (digit || started) {
        *dst++ = digit + '0';
        started = 1;
    }
    digit = 0;
    while (n >= 10) {
        n -= 10;
        digit++;
    }
    if (digit || started)
        *dst++ = digit + '0';
    dst[0] = n + '0';
    dst[1] = 0;
}

void text_sprite_wave_off(s16 id)
{
    struct Sprite *spr = &gSprites[id];
    struct SpriteAnim *anim;
    struct SpriteFrame *frame;
    struct SpritePart *piece;
    s16 n;

    spr->flags |= SPRF_REDRAW;
    anim = SPR_ANIM(spr->data, 0);
    frame = anim->frames;
    n = (s16)(frame[1].pieces - frame[0].pieces) >> 2;
    piece = (struct SpritePart *)(frame->pieces + (u32)anim);
    while (n) {
        piece->y = 0;
        piece++;
        n--;
    }
}

/* Width of the first line */
s32 text_line_width(const u8 *str, u32 font)
{
    struct Font *f;
    s32 width = 0;

    f = font_get(font);
    while (*str && *str != CH_PAGE && *str != CH_LINE) {
        if (*str < CH_FIRST)
            width += text_icon_width(*str);
        else
            width += f->glyphs[*str - CH_FIRST].width;
        str++;
    }
    return width;
}

s32 text_align_x(const u8 *str, u32 flags, s32 width)
{
    s32 x = 0;

    if (flags & TEXTF_CENTER) {
        x = text_line_width(str, flags);
        x = width - x;
        x >>= 1;
    } else if (flags & TEXTF_RIGHT) {
        x = text_line_width(str, flags);
        x = width - x;
    }
    return x;
}

/* rec: a record of a text block, flags and then the text */
void text_measure_entry(const u32 *rec, u32 font)
{
    font |= *rec++;
    text_measure((const u8 *)rec, font);
}

s16 text_create_by_id(s32 text, u32 font)
{
    u32 flags;
    const u8 *str = text_get(text, &flags);

    return text_create(str, font | flags);
}

s16 text_create_line(s32 text, s32 line, u32 font)
{
    u8 *buf = heap_alloc(0x80, MEM_IWRAM);
    s16 id;

    text_copy_line(buf, text, line);
    id = text_create(buf, font);
    heap_free(buf);
    return id;
}

/* One letter as a sprite of its own, in double size if big is set */
s16 text_create_char(u8 c, u32 font, s32 big)
{
    u16 tiles;
    s16 id;

    struct Font *f = font_get(font);
    struct SpriteAnim *anim;
    struct SpriteRes *data = sprite_res_build(1, MEM_CLEAR);
    const struct Glyph *glyph;
    struct SpritePart *piece;
    struct Sprite *spr;
    const u8 *src;

    u8 *dst;

    if (big)
        tiles = tiles_for_size(f->width * 2, f->height * 2);
    else
        tiles = tiles_for_size(f->width, f->height);
    data->palette = f->palette;
    data->tileCount = tiles;
    anim = sprite_res_anim_ptr(data, 0);
    piece = sprite_frame_parts_ptr(anim, sprite_anim_frame_ptr(anim, 0));
    id = sprite_create_custom(data);
    spr = &gSprites[id];
    spr->flags |= 0x400;
    sprite_set_layer(id, 2, 0);
    dst = (u8 *)OBJ_VRAM + spr->tile * 32;
    mem_fill32(0, dst, 32 * data->tileCount);
    src = (const u8 *)asset_get_ptr(4, f->res);
    glyph = &f->glyphs[c - CH_FIRST];
    if (big)
        sprite_part_set(piece, -glyph->width >> 1, -f->lineHeight >> 1, 2 * f->width, 2 * f->height);
    else
        sprite_part_set(piece, -glyph->width >> 1, -f->lineHeight >> 1, f->width, f->height);
    src += *(s16 *)glyph * (f->height * (f->width / 8)) * 4 + 4;
    if (big) {
        CpuSet(src, dst, (f->height * f->width / 16 & 0x1FFFFF) | CPU_32BIT);
        CpuSet(0x40 + src, dst + 0x80, (f->height * f->width / 16 & 0x1FFFFF) | CPU_32BIT);
    } else {
        CpuSet(src, dst, (f->height * f->width / 8 & 0x1FFFFF) | CPU_32BIT);
    }
    return id;
}

s32 text_line_count(s32 id)
{
    u32 info;
    s32 count = 1;
    u8 *p;

    for (p = text_get(id, &info); *p != 0; p++) {
        if (*p == '\n')
            count++;
    }
    return count;
}

/* tile and accent as one number */
#define GLYPH_CODE(g) (*(u16 *)&(g)->tile)

/* Draws a letter and its accent into the tiles of a sprite; returns the width */
s32 text_draw_char(u16 c, u32 fontId, s32 x, s32 y, struct Sprite *spr, const struct TextSpriteSize *size)
{
    struct Font *font = font_get(fontId);
    const u32 *gfx;
    s32 width, i, j;
    u32 code, accent, letter;
    s32 offset;

    if (c == ' ') {
        width = font->glyphs[0].width;
    } else {
        width = font->glyphs[c - CH_FIRST].width;
        code = GLYPH_CODE(&font->glyphs[c - CH_FIRST]);
        accent = code >> 8;
        letter = (u8)code;
        gfx = asset_get_ptr(4, font->res);
        letter *= 8;
        gfx = (u32 *)((u8 *)gfx + (letter * font->glyphTiles * 4 + 4));
        y += font->accentHeight;
        if (font->width > 8) {
            for (j = 0; j < font->lineHeight; j += 8) {
                for (i = 0; i < font->width; i += 8) {
                    glyph_blit(gfx, x + i, y + j, 8, spr, size);
                    gfx += 8;
                }
            }
        } else {
            glyph_blit(gfx, x, y, font->lineHeight - font->accentHeight, spr, size);
        }
        if (accent) {
            gfx = asset_get_ptr(4, font->res);
            offset = accent * 8;
            gfx = (u32 *)((u8 *)gfx + (font->glyphTiles * offset * 4 + 4));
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

/* Position of a text in the middle of a box, on a multiple of 8 */
void text_center_in_box(const u8 *str, u32 font, s32 left, s32 top, s32 right, s32 bottom, s32 *x, s32 *y)
{
    s32 width = right - left;
    s32 height = bottom - top;

    text_measure(str, font);
    *x = left + 8 + (width - gTextWidth) / 2;
    *y = top + (height - gTextHeight) / 2;
    *x &= ~7;
    *y &= ~7;
}

/* Shows a layer and lets it blend with everything else */
void win_bg_enable(s32 layer)
{
    switch (layer) {
    case 0:
        REG16(0x04000000) |= 0x100;
        REG16(0x04000010) = 0;
        REG16(0x04000012) = 0;
        REG_BLDCNT = (1 << layer) | 0x40 | ((0x1F & ~(1 << layer)) << 8);
        REG_BLDALPHA = 0x808;
        break;
    case 1:
        REG16(0x04000000) |= 0x200;
        REG16(0x04000014) = 0;
        REG16(0x04000016) = 0;
        REG_BLDCNT = (1 << layer) | 0x40 | ((0x1F & ~(1 << layer)) << 8);
        REG_BLDALPHA = 0x808;
        break;
    case 2:
        REG16(0x04000000) |= 0x400;
        REG16(0x04000018) = 0;
        REG16(0x0400001A) = 0;
        REG_BLDCNT = (1 << layer) | 0x40 | ((0x1F & ~(1 << layer)) << 8);
        REG_BLDALPHA = 0x808;
        break;
    case 3:
        REG16(0x04000000) |= 0x800;
        REG16(0x0400001C) = 0;
        REG16(0x0400001E) = 0;
        REG_BLDCNT = (1 << layer) | 0x40 | ((0x1F & ~(1 << layer)) << 8);
        REG_BLDALPHA = 0x808;
        break;
    }
}

void win_erase(struct WinFrame *frame)
{
    u16 *map = gTextWindow->map;
    s32 left = frame->left;
    s32 right = frame->right;
    s32 top = frame->top;
    s32 bottom = frame->bottom;
    u16 *p;
    s32 x;
    s32 y;

    for (y = top; y <= bottom; y++) {
        for (x = left; x <= right; x++)
            map[y * 32 + x] = WIN_EMPTY;
    }
    p = (u16 *)((frame->tailY * 32 + frame->tailX) * 2 + (u32)map);
    map[frame->tailY * 32 + frame->tailX] = WIN_EMPTY;
    p[1] = WIN_EMPTY;
    p[32] = WIN_EMPTY;
    p[33] = WIN_EMPTY;
    heap_free(frame);
}

/* Moves the letters of a text_create_per_char sprite up and down */
void text_sprite_wave_on(s16 id)
{
    struct Sprite *spr = &gSprites[id];
    struct SpriteAnim *anim;
    struct SpriteFrame *frame;
    struct SpritePart *piece;
    u16 last;
    s16 n;
    u8 angle;

    spr->flags |= SPRF_REDRAW;
    anim = SPR_ANIM(spr->data, 0);
    frame = anim->frames;
    n = (s16)(frame[1].pieces - frame[0].pieces) >> 2;
    anim->unk1 += gTextWavePhase * 16;
    angle = anim->unk1;
    last = 0;
    piece = (struct SpritePart *)(frame->pieces + (u32)anim);
    while (n) {
        piece->y = (gSinTable256[angle] * 2 >> 8) - last;
        last = gSinTable256[angle] * 2 >> 8;
        angle += 0x30;
        piece++;
        n--;
    }
}

/* Shows the text letter by letter; returns 1 when it is over (the object is freed then) */
s32 textobj_update(struct TextObj *obj, u16 keys)
{
    struct Font *font = font_get(obj->font);
    struct Sprite *spr;
    u32 dst;

    dst = (u32)obj->spr;
    if (dst == 0) {
        text_measure(obj->pos, obj->font);
        obj->width = gTextWidth;
        obj->height = gTextHeight;
        obj->curX = text_align_x(obj->pos, obj->font, obj->width);
        obj->curY = 0;
        obj->size = text_find_sprite_size(obj->width, obj->height);
        obj->sprite = sprite_create_sized(obj->size->res, font->palette);
        spr = &gSprites[obj->sprite];
        spr->flags |= 0x400;
        obj->spr = &gSprites[obj->sprite];
        sprite_set_layer(obj->sprite, 2, 0);
        dst = sprite_get_tile_p(obj->spr);
        dst <<= 5;
        dst += (u32)OBJ_VRAM;
        mem_fill32(0, (void *)dst, obj->size->bytes);
    }
    sprite_draw_at(obj->sprite, obj->x, obj->y, 0);
    if (obj->pageDone) {
        if ((keys & 1) && textobj_next_page(obj))
            return 1;
    } else if ((keys & 1) && !(obj->flags & 1)) {
        if (gLinkActive) {
            textobj_skip_page(obj, font);
            if (textobj_next_page(obj))
                return 1;
        } else {
            textobj_finish(obj, font);
        }
    } else if (obj->delay == 0) {
        gTextTick++;
        if (*obj->pos && *obj->pos != CH_PAGE) {
            if (*obj->pos == CH_LINE) {
                obj->curY += font->lineHeight;
                obj->curX = text_align_x(obj->pos + 1, obj->font, obj->width);
            } else if (*obj->pos < CH_FIRST) {
                obj->curX += text_icon_place(*obj->pos, obj->curX, obj->curY, obj->spr, font);
            } else {
                obj->curX += text_draw_char(*obj->pos, obj->font, obj->curX, obj->curY, obj->spr, obj->size);
            }
            obj->pos++;
        } else {
            obj->pageDone = 1;
            obj->unk4 = 60;
        }
        obj->delay = 1;
    } else {
        obj->delay--;
    }
    return 0;
}

/* A sprite with a whole text; returns its number */
s16 text_create(const u8 *str, u32 flags)
{
    s16 id;
    const u8 *p, *next;
    struct Font *font;
    const struct TextSpriteSize *size;
    struct Sprite *spr;
    s32 x;
    u32 dst;
    s32 y;

    if (flags & TEXTF_OWN_TILES) {
        id = text_create_per_char(str, flags);
    } else {
        y = 0;
        font = font_get(flags);
        text_measure(str, flags);
        size = text_find_sprite_size(gTextWidth, gTextHeight);
        id = sprite_create_sized(size->res, font->palette);
        spr = &gSprites[id];
        spr->flags |= 0x400;
        sprite_set_layer(id, 2, 0);
        p = (u8 *)sprite_get_tile_p(spr);
        p = (u8 *)((u32)p << 5);
        p += 0x06010000;
        mem_fill32(0, (void *)p, size->bytes);
        x = text_align_x(str, flags, gTextWidth);
        for (p = str; *p && *p != CH_PAGE; p = next) {
            if (*p == CH_LINE) {
                y += font->lineHeight;
                p++;
                x = text_align_x(p, flags, gTextWidth);
                next = p;
            } else {
                if (*p < CH_FIRST)
                    x += text_icon_place(*p, x, y, spr, font);
                else
                    x += text_draw_char(*p, flags, x, y, spr, size);
                next = p + 1;
            }
        }
    }
    return id;
}

/* One OBJ per letter, for texts that wave */
s16 text_create_per_char(const u8 *str, u32 flags)
{
    struct Font *font = font_get(flags);
    struct SpriteRes *res;
    struct SpriteAnim *anim;
    struct SpritePart *part;
    struct Sprite *spr;
    const u8 *next;
    const u32 *gfx;
    u8 *dst;
    s32 lastX, lastY, y, x;
    s16 id;
    s16 tiles;

    text_measure(str, flags);
    y = 0;
    x = 0;
    lastX = 0;
    lastY = 0;
    res = sprite_res_build((s16)gTextChars, 8);
    tiles = tiles_for_size(font->width, (font->lineHeight + 7) & ~7);
    res->palette = font->palette;
    res->tileCount = gTextChars * tiles;
    anim = sprite_res_anim_ptr(res, 0);
    part = sprite_frame_parts_ptr(anim, sprite_anim_frame_ptr(anim, 0));
    id = sprite_create_custom(res);
    spr = &gSprites[id];
    spr->flags |= 0x400;
    sprite_set_layer(id, 2, 0);
    dst = (u8 *)OBJ_VRAM + spr->tile * 32;
    mem_fill32(0, dst, res->tileCount * 32);
    while (*str && *str != CH_PAGE) {
        if (*str == CH_LINE) {
            y += 32;
            next = str + 1;
            x = text_align_x(next, flags, gTextWidth);
        } else {
            if (*str == ' ') {
                x += font->glyphs[0].width;
            } else {
                sprite_part_set(part, (s16)(x - lastX), (s16)(y - lastY), font->width, (font->lineHeight + 7) & ~7);
                part++;
                lastX = x;
                lastY = y;
                gfx = asset_get_ptr(4, font->res);
                gfx = (u32 *)((u8 *)gfx + ((s16)GLYPH_CODE(&font->glyphs[*str - CH_FIRST]) * font->height * (font->width / 8) * 4 + 4));
                CpuSet(gfx, dst + font->width * font->accentHeight / 8 * 4, (font->width * font->height / 8 & 0x1FFFFF) | 0x04000000);
                dst += ((font->lineHeight + 7) & ~7) * (font->width / 8) * 4;
                x += font->glyphs[*str - CH_FIRST].width;
            }
            next = str + 1;
        }
        str = next;
    }
    return id;
}

/* Adds h lines of 8 pixels to the tiles of the sprite, across the borders of tiles and OBJs */
void glyph_blit(const u32 *src, s16 x, s16 y, s16 h, struct Sprite *spr, const struct TextSpriteSize *size)
{
    u32 *dst = (u32 *)(spr->tile * 32 + OBJ_VRAM);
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

/* Prepares the text layer: tiles of the frames in the first free colour of the palette */
void win_open(void)
{
    s32 color;
    s32 bank;
    s32 layer;
    s32 i;
    s32 n;
    s32 size;
    u8 *p;
    u16 *pal;
    u16 *map;

    gTextWindow = heap_alloc(sizeof(struct TextWindow), MEM_CLEAR);
    layer = -1;
    if (gBgSystem->layers[0].flags & BGL_CUSTOM)
        layer = 0;
    if (gBgSystem->layers[1].flags & BGL_CUSTOM)
        layer = 1;
    if (gBgSystem->layers[2].flags & BGL_CUSTOM)
        layer = 2;
    if (gBgSystem->layers[3].flags & BGL_CUSTOM)
        layer = 3;
    gTextWindow->layer = layer;
    gTextWindow->tiles = (u8 *)VRAM;
    gTextWindow->tiles += gBgSystem->layers[layer].charBlock * 0x4000;
    gTextWindow->tiles += gBgSystem->layers[layer].baseTile * 32;
    gTextWindow->map = (u16 *)VRAM;
    gTextWindow->map += gBgSystem->layers[layer].screenBlock * 0x400;
    bank = -1;
    color = -1;
    pal = gPalBgBuffer;
    for (i = 0; i < 256; i++, pal++) {
        if ((i & 15) != 0 && *pal == 0) {
            bank = i >> 4;
            color = i & 15;
            break;
        }
    }
    p = asset_load(4, 3, 0, (u32 *)&size);
    for (i = 0; i < size; i++) {
        if (*p & 0x0F)
            *p = (*p & 0xF0) | color;
        if (*p & 0xF0)
            *p = (*p & 0x0F) | (color << 4);
        p++;
    }
    CpuFastSet(p - size, gTextWindow->tiles, (size / 4) & 0x1FFFFF);
    heap_free(p - size);
    map = gTextWindow->map;
    for (n = 0; n < 0x400; n++)
        *map++ = gBgSystem->layers[gTextWindow->layer].baseTile | (bank << 12);
    win_bg_enable(layer);
    gTextWindow->palette = bank;
}

/* Draws a box, in pixels; returns its place for win_erase */
struct WinFrame *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom)
{
    struct WinFrame *frame = heap_alloc(sizeof(struct WinFrame), MEM_CLEAR);

    left >>= 3;
    right >>= 3;
    top >>= 3;
    bottom >>= 3;
    bottom--;
    right--;
    frame->left = left;
    frame->right = right;
    frame->top = top;
    frame->bottom = bottom;
    if (bottom - top <= 3) {
        u16 *map = gTextWindow->map;
        s32 x;
        s32 y;

        map[top * 32 + left] = WIN_TILE(5);
        for (x = left + 1; x <= right - 1; x++)
            map[top * 32 + x] = WIN_TILE(4);
        map[top * 32 + right] = WIN_TILE(5) | TILE_HFLIP;

        for (y = top + 1; y <= bottom - 1; y++) {
            for (x = left; x <= right; x++)
                map[y * 32 + x] = WIN_TILE(4);
        }

        map[bottom * 32 + left] = WIN_TILE(5) | TILE_VFLIP;
        for (x = left + 1; x <= right - 1; x++)
            map[bottom * 32 + x] = WIN_TILE(4);
        map[bottom * 32 + right] = WIN_TILE(5) | TILE_HFLIP | TILE_VFLIP;
    } else {
        u16 *map = gTextWindow->map;
        s32 x;
        s32 y;

        map[top * 32 + left] = WIN_TILE(1);
        map[top * 32 + left + 1] = WIN_TILE(2);
        for (x = left + 2; x <= right - 2; x++)
            map[top * 32 + x] = WIN_TILE(4);
        map[top * 32 + right - 1] = WIN_TILE(2) | TILE_HFLIP;
        map[top * 32 + right] = WIN_TILE(1) | TILE_HFLIP;

        y = top + 1;
        map[y * 32 + left] = WIN_TILE(3);
        for (x = left + 1; x <= right - 1; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right] = WIN_TILE(3) | TILE_HFLIP;

        for (y = top + 2; y <= bottom - 2; y++) {
            for (x = left; x <= right; x++)
                map[y * 32 + x] = WIN_TILE(4);
        }

        y = bottom - 1;
        map[y * 32 + left] = WIN_TILE(3) | TILE_VFLIP;
        for (x = left + 1; x <= right - 1; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right] = WIN_TILE(3) | TILE_HFLIP | TILE_VFLIP;

        y++;
        map[y * 32 + left] = WIN_TILE(1) | TILE_VFLIP;
        map[y * 32 + left + 1] = WIN_TILE(2) | TILE_VFLIP;
        for (x = left + 2; x <= right - 2; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right - 1] = WIN_TILE(2) | TILE_HFLIP | TILE_VFLIP;
        map[y * 32 + right] = WIN_TILE(1) | TILE_HFLIP | TILE_VFLIP;
    }
    return frame;
}
#endif
