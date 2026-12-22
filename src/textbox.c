/* Text windows, speech bubbles and dialogs */
#include "gba.h"
#include "heap.h"
#include "bg.h"
#include "link.h"
#include "textbox.h"

extern u32 gFrameCounter;
extern u8 gLinkMode;
extern u16 *gPalBgShadow;
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);

void text_icons_init(void)
{
    gTextIcons = NULL;
}

void text_icon_create(void)
{
    struct TextIcon *icon;
    s32 i;

    icon = gTextIcons = mem_alloc(TEXT_ICONS * sizeof(struct TextIcon), MEM_CLEAR);
    for (i = 0; i < TEXT_ICONS; i++, icon++)
        icon->def = NULL;
    if (spr_res_is_compressed(9))
        spr_res_load(9);
}

s32 text_icon_width(u8 code)
{
    const struct TextIconDef *def = gTextIconTable;
    u32 i;

    for (i = 0; i < 9; i++, def++) {
        if (def->code == code)
            return def->width;
    }
    return 0;
}

/* The counter goes up and down again and never moves: without a free one the search runs on behind the array */
static inline struct TextIcon *text_icon_find_free(void)
{
    struct TextIcon *icon = gTextIcons;
    s32 i;

    for (i = 0; i < TEXT_ICONS; i++, icon++, i--) {
        if (icon->def == NULL)
            return icon;
    }
    return NULL;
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

/* Shows a layer and lets it blend with everything else */
void win_bg_enable(s32 layer)
{
    switch (layer) {
    case 0:
        REG16(0x04000000) |= 0x100;
        REG16(0x04000010) = 0;
        REG16(0x04000012) = 0;
        REG_BLDCNT = 0x1E41;
        REG_BLDALPHA = 0x808;
        break;
    case 1:
        REG16(0x04000000) |= 0x200;
        REG16(0x04000014) = 0;
        REG16(0x04000016) = 0;
        REG_BLDCNT = 0x1D42;
        REG_BLDALPHA = 0x808;
        break;
    case 2:
        REG16(0x04000000) |= 0x400;
        REG16(0x04000018) = 0;
        REG16(0x0400001A) = 0;
        REG_BLDCNT = 0x1B44;
        REG_BLDALPHA = 0x808;
        break;
    case 3:
        REG16(0x04000000) |= 0x800;
        REG16(0x0400001C) = 0;
        REG16(0x0400001E) = 0;
        REG_BLDCNT = 0x1748;
        REG_BLDALPHA = 0x808;
        break;
    }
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

    gTextWindow = mem_alloc(sizeof(struct TextWindow), MEM_CLEAR);
    layer = -1;
    if (gBgSystem->layers[0].flags & BGF_POINTERS)
        layer = 0;
    if (gBgSystem->layers[1].flags & BGF_POINTERS)
        layer = 1;
    if (gBgSystem->layers[2].flags & BGF_POINTERS)
        layer = 2;
    if (gBgSystem->layers[3].flags & BGF_POINTERS)
        layer = 3;
    gTextWindow->layer = layer;
    gTextWindow->tiles = (u8 *)VRAM;
    gTextWindow->tiles += gBgSystem->layers[layer].charBlock * 0x4000;
    gTextWindow->tiles += gBgSystem->layers[layer].baseTile * 32;
    gTextWindow->map = (u16 *)VRAM;
    gTextWindow->map += gBgSystem->layers[layer].screenBlock * 0x400;
    bank = -1;
    color = -1;
    pal = gPalBgShadow;
    for (i = 0; i < 256; i++, pal++) {
        if ((i & 15) != 0 && *pal == 0) {
            bank = i >> 4;
            color = i & 15;
            break;
        }
    }
    p = res_load(4, 3, 0, (u32 *)&size);
    for (i = 0; i < size; i++) {
        if (*p & 0x0F)
            *p = (*p & 0xF0) | color;
        if (*p & 0xF0)
            *p = (*p & 0x0F) | (color << 4);
        p++;
    }
    CpuFastSet(p - size, gTextWindow->tiles, (size / 4) & 0x1FFFFF);
    mem_free(p - size);
    map = gTextWindow->map;
    for (n = 0; n < 0x400; n++)
        *map++ = gBgSystem->layers[gTextWindow->layer].baseTile | (bank << 12);
    win_bg_enable(layer);
    gTextWindow->palette = bank;
}

void win_close(void)
{
    mem_free(gTextWindow);
    gTextWindow = NULL;
}

/* Map entry for tile n of the frames */
#define WIN_TILE(n) ((gTextWindow->palette << 12) | (gBgSystem->layers[gTextWindow->layer].baseTile + (n)))
#define WIN_EMPTY (gBgSystem->layers[gTextWindow->layer].baseTile | (gTextWindow->palette << 12))
#define TILE_HFLIP 0x400
#define TILE_VFLIP 0x800

/* Draws a box, in pixels; returns its place for win_erase */
struct WinFrame *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom)
{
    struct WinFrame *frame = mem_alloc(sizeof(struct WinFrame), MEM_CLEAR);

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
    p = map + frame->tailY * 32 + frame->tailX;
    p[0] = WIN_EMPTY;
    p[1] = WIN_EMPTY;
    p[32] = WIN_EMPTY;
    p[33] = WIN_EMPTY;
    mem_free(frame);
}

s32 text_is_end(const u8 *str, u32 font)
{
    if (*str == 0)
        return 1;
    return 0;
}

void textobj_skip_page(struct TextObj *obj, struct Font *font)
{
    u8 *str = obj->pos;

    while (*str && *str != CH_PAGE) {
        str++;
        obj->pos++;
    }
}

void textbox_free(struct TextObj *obj)
{
    if (obj->copy)
        mem_free(obj->copy);
    mem_free(obj);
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
        } else {
            u8 c = *str;

            if (c >= CH_FIRST) {
                width += f->glyphs[c - CH_FIRST].width;
                if (c != ' ')
                    gTextChars++;
            } else {
                width += text_icon_width(c);
            }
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
    u32 font = obj->font;
    u8 *str = obj->pos;

    obj->spr = NULL;
    obj->pageDone = 0;
    if (text_is_end(str, font)) {
        textbox_free(obj);
        return 1;
    }
    obj->pos = str + 1;
    text_measure(obj->pos, font);
    obj->width = gTextWidth;
    obj->height = gTextHeight;
    return 0;
}

struct TextObj *textobj_create_str(const u8 *str, u32 font, s32 x, s32 y)
{
    struct TextObj *obj = mem_alloc(sizeof(struct TextObj), MEM_CLEAR);

    obj->copy = mem_alloc(strlen_w((const s8 *)str, font) + 1, MEM_CLEAR);
    strcpy_w(obj->copy, font, str, font);
    text_measure(obj->copy, font);
    obj->width = gTextWidth;
    obj->height = gTextHeight;
    obj->pos = obj->copy;
    obj->font = font;
    obj->x = x;
    obj->y = y;
    obj->spr = NULL;
    return obj;
}

struct TextObj *textobj_create(s32 text, s32 x, s32 y, u32 font)
{
    struct TextObj *obj = mem_alloc(sizeof(struct TextObj), MEM_CLEAR);
    u32 flags;

    obj->pos = text_get(text, &flags);
    obj->font = flags | font;
    text_measure(obj->pos, obj->font);
    obj->width = gTextWidth;
    obj->height = gTextHeight;
    obj->x = x;
    obj->y = y;
    obj->spr = NULL;
    return obj;
}

/* Position of a text in the middle of a box, on a multiple of 8 */
void text_center_in_box(const u8 *str, u32 font, s32 left, s32 top, s32 right, s32 bottom, s32 *x, s32 *y)
{
    s32 width = right - left;
    s32 height = bottom - top;

    text_measure(str, font);
    *x = left + (width - gTextWidth) / 2 + 8;
    *y = top + (height - gTextHeight) / 2;
    *x &= ~7;
    *y &= ~7;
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
    if ((u8)speaker != 0xFF) {
        if ((u8)speaker != 0) {
            tail -= 19;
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
    const struct TextSpriteSize *size = gTextSpriteSizes;
    const struct TextSpriteSize *best = NULL;
    s32 i;

    for (i = 0; i < 28; i++, size++) {
        if (size->width >= width && size->height >= height) {
            if (best == NULL || size->bytes < best->bytes)
                best = size;
        }
    }
    return best;
}

struct TextBox *speech_bubble_create(s32 text, s32 x, s32 y, u32 font, s8 speaker)
{
    struct TextBox *box = mem_alloc(sizeof(struct TextBox), MEM_CLEAR);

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
    struct TextBox *box = mem_alloc(sizeof(struct TextBox), MEM_CLEAR | MEM_SPLIT);

    box->font = font;
    box->text = textobj_create_str(str, font, x, y);
    box->x = x;
    box->y = y;
    box->state = 0;
    box->oldState = -1;
    box->speaker = speaker;
    box->blend = 0x1000;
    REG_BLDALPHA = 0x1000;
    return box;
}

struct TextBox *dialog_create(s32 text, s32 left, s32 right, s32 top, s32 bottom, u32 font, struct WinFrame *frame)
{
    struct TextBox *box = mem_alloc(sizeof(struct TextBox), MEM_CLEAR);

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
    struct TextBox *box = mem_alloc(sizeof(struct TextBox), MEM_CLEAR | MEM_SPLIT);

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
    u8 *str = obj->pos;
    u8 *next;

    obj->pageDone = 1;
    while (*str && *str != CH_PAGE) {
        if (*str == CH_LINE) {
            next = str + 1;
            obj->curY += font->lineHeight;
            obj->curX = text_align_x(next, obj->font, obj->width);
        } else {
            u8 c = *str;

            if (c < CH_FIRST)
                obj->curX += text_icon_place(c, obj->curX, obj->curY, obj->spr, font);
            else
                obj->curX += text_draw_char(c, obj->font, obj->curX, obj->curY, obj->spr, obj->size);
            next = str + 1;
        }
        obj->pos++;
        str = next;
    }
}

/* Shows the text letter by letter; returns 1 when it is over (the object is freed then) */
#ifdef VERSION_PROTO
s32 textobj_update(struct TextObj *obj, u16 keys)
#else
s32 textobj_update(struct TextObj *obj, u16 keys, s32 sound)
#endif
{
    struct Font *font = font_get(obj->font);
    struct Sprite *spr;

    if (obj->spr == NULL) {
        text_measure(obj->pos, obj->font);
        obj->width = gTextWidth;
        obj->height = gTextHeight;
        obj->curX = text_align_x(obj->pos, obj->font, obj->width);
        obj->curY = 0;
        obj->size = text_find_sprite_size(obj->width, obj->height);
        obj->sprite = spr_create_pal(obj->size->res, font->palette);
        spr = &gSprArray[obj->sprite];
        spr->flags |= 0x400;
        obj->spr = spr;
        spr_set_layer(obj->sprite, 2, 0);
        mem_fill32(0, (u8 *)OBJ_VRAM + spr_frame_tile(obj->spr) * 32, obj->size->bytes);
    }
    spr_set_pos(obj->sprite, obj->x, obj->y, 0);
    if (obj->pageDone) {
        if ((keys & 1) && textobj_next_page(obj))
            return 1;
    } else if ((keys & 1) && !(obj->flags & 1)) {
        if (gLinkMode) {
            textobj_skip_page(obj, font);
            if (textobj_next_page(obj))
                return 1;
        } else {
            textobj_finish(obj, font);
        }
    } else if (obj->delay) {
        obj->delay--;
    } else {
#ifndef VERSION_PROTO
        if (sound && (gTextTick & 1))
            snd_play(0xAF, 100, 0x10000);
#endif
        gTextTick++;
        if (*obj->pos == 0 || *obj->pos == CH_PAGE) {
            obj->pageDone = 1;
            obj->unk4 = 60;
        } else {
            if (*obj->pos == CH_LINE) {
                obj->curY += font->lineHeight;
                obj->curX = text_align_x(obj->pos + 1, obj->font, obj->width);
            } else if (*obj->pos < CH_FIRST) {
                obj->curX += text_icon_place(*obj->pos, obj->curX, obj->curY, obj->spr, font);
            } else {
                obj->curX += text_draw_char(*obj->pos, obj->font, obj->curX, obj->curY, obj->spr, obj->size);
            }
            obj->pos++;
        }
        obj->delay = 1;
    }
    return 0;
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
        if (gFrameCounter & 1) {
            level = box->blend & 0x1F;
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
        if (TEXTOBJ_UPDATE(box->text, gKeysHeld.pressed, 1)) {
            box->state = 2;
            box->text = NULL;
        } else if (box->text->spr == NULL) {
            text_center_in_box(box->text->pos, box->text->font, box->left, box->top, box->right, box->bottom, &x, &y);
            box->text->x = x;
            box->text->y = y;
        }
        if (gKeysHeld.pressed & 8) {
            if (box->text) {
                if (box->text->spr) {
                    spr_free_p(box->text->spr);
                    box->text->spr = NULL;
                }
                textbox_free(box->text);
                box->text = NULL;
            }
            box->state = 2;
        }
        break;
    case 2:
        if (gFrameCounter & 1) {
            level = box->blend & 0x1F;
            if (level == 0) {
                win_erase(box->frame);
                mem_free(box);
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
        if (gFrameCounter & 1) {
            s32 level = box->blend & 0x1F;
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
        if (TEXTOBJ_UPDATE(box->text, gKeysHeld.pressed, 1)) {
            box->text = NULL;
            box->state = 2;
        } else if (box->text->spr == NULL) {
            box->state = 2;
        }
        break;
    case 2:
        if (gFrameCounter & 1) {
            s32 level = box->blend;

            level &= 0x1F;
            if (level == 0) {
                win_erase(box->frame);
                if (box->text) {
                    box->state = 0;
                } else {
                    mem_free(box);
                    return 1;
                }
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
