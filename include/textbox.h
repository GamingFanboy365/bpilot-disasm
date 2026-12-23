#ifndef TEXTBOX_H
#define TEXTBOX_H

#include "types.h"
#include "sprite.h"

/* Control characters of the texts */
#define CH_LINE '\n'
#define CH_PAGE 0xC
#define CH_FIRST 0x20           /* codes below are button symbols */

/* Text flags; the low bits select the font */
#define TEXTF_CENTER 0x100
#define TEXTF_RIGHT 0x200
#define TEXTF_OWN_TILES 0x1000  /* text_sprite_create_custom */

struct Glyph {
    u8 tile;
    u8 accent;
    s8 width;
    u8 unk3;
};

struct Font {
    s16 width;
    s16 lineHeight;
    s16 height;
    s16 accentHeight;
    s16 accentLower;            /* offset of the accent */
    s16 accentUpper;
    s16 accentSkip;             /* empty rows in the accent tiles */
    s16 glyphTiles;
    s16 res;                    /* resource type 4 */
    s16 palette;
    struct Glyph *glyphs;       /* from CH_FIRST on */
};

/* Sprite sizes for whole texts */
struct TextSpriteSize {
    s16 pieceWidth;
    s16 pieceHeight;
    s16 unk4;
    s16 res;
    s16 bytes;
    s16 width;
    s16 height;
    s16 pieceTiles;
};

/* Button symbols in texts */
struct TextIconDef {
    s16 res;
    s16 anim;
    s16 code;
    s16 width;
    u32 mode;                   /* 1 once, 2 loop, 3 ping-pong */
    s16 speed;
};

struct TextIcon {
    s16 sprite;                 /* -1: none yet */
    s16 unk2;                   /* only set to 0 */
    const struct TextIconDef *def;  /* NULL: free */
    s16 x;
    s16 y;
    s16 textRes;                /* to notice that the text sprite is gone */
    struct Sprite *text;
};
#define TEXT_ICONS 4

/* Text shown letter by letter */
struct TextObj {
    u8 delay;
    u8 pageDone;
    u16 flags;                  /* bit 0: keys cannot skip */
    u16 unk4;                   /* 60 at the end of a page; nothing reads it */
    s16 sprite;
    s32 x;
    s32 y;
    s32 curX;
    s32 curY;
    s32 width;
    s32 height;
    u32 font;
    u8 *copy;                   /* own copy, freed with the object */
    u8 *pos;
    struct Sprite *spr;
    const struct TextSpriteSize *size;
};

/* Frame of a window in tiles */
struct WinFrame {
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    s32 tailX;
    s32 tailY;
};

/* Speech bubble or dialog */
struct TextBox {
    s8 speaker;
    s16 font;
    s32 x;
    s32 y;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    struct TextObj *text;
    struct WinFrame *frame;
    u16 blend;
    s8 changed;
    u32 oldState;
    u32 state;                  /* 0 fades in, 1 text, 2 fades out */
};

struct TextWindow {
    u8 layer;
    u8 palette;
    u16 *map;
    u8 *tiles;
};

extern s16 gTextWidth;
extern s16 gTextHeight;
extern u16 gTextChars;
extern u32 gTextTick;
extern struct TextWindow *gTextWindow;
extern struct TextIcon *gTextIcons;
extern const struct TextIconDef gTextIconTable[9];
extern const struct TextSpriteSize gTextSpriteSizes[28];

extern struct Font *font_get(u32 font);
extern u8 *text_get(s32 id, u32 *flags);
extern s32 strlen_w(const s8 *s, u32 flags);
extern u8 *strcpy_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags);

void text_icon_create(void);
s32 text_icon_width(u8 code);
s32 text_icon_place(u8 code, s16 x, s16 y, struct Sprite *text, struct Font *font);

struct WinFrame *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom);
void win_erase(struct WinFrame *frame);
s32 text_is_end(const u8 *str, u32 font);
void textobj_skip_page(struct TextObj *obj, struct Font *font);
void textbox_free(struct TextObj *obj);
void text_measure(const u8 *str, u32 font);
s32 textobj_next_page(struct TextObj *obj);
struct TextObj *textobj_create_str(const u8 *str, u32 font, s32 x, s32 y);
struct TextObj *textobj_create(s32 text, s32 x, s32 y, u32 font);
void textobj_finish(struct TextObj *obj, struct Font *font);
#ifdef VERSION_PROTO            /* no typing sound yet */
s32 textobj_update(struct TextObj *obj, u16 keys);
#define TEXTOBJ_UPDATE(obj, keys, sound) textobj_update(obj, keys)
#else
s32 textobj_update(struct TextObj *obj, u16 keys, s32 sound);
#define TEXTOBJ_UPDATE(obj, keys, sound) textobj_update(obj, keys, sound)
#endif
void text_center_in_box(const u8 *str, u32 font, s32 left, s32 top, s32 right, s32 bottom, s32 *x, s32 *y);
struct WinFrame *speech_bubble_place(const u8 *str, s32 *x, s32 *y, s8 speaker, u32 font);
const struct TextSpriteSize *text_find_sprite_size(s32 width, s32 height);

void glyph_blit(const u32 *src, s16 x, s16 y, s16 h, struct Sprite *spr, const struct TextSpriteSize *size);
s32 text_line_width(const u8 *str, u32 font);
s32 text_align_x(const u8 *str, u32 flags, s32 width);
s32 text_draw_char(u16 c, u32 font, s32 x, s32 y, struct Sprite *spr, const struct TextSpriteSize *size);
u32 text_copy_line(u8 *dst, s32 text, s32 line);
s16 text_sprite_create_str(const u8 *str, u32 flags);

s32 text_icon_place(u8 code, s16 x, s16 y, struct Sprite *text, struct Font *font);
s16 text_sprite_create_custom(const u8 *str, u32 flags);
extern s32 char_is_lower(s32 c, u32 font);
extern s32 char_is_upper(s32 c, u32 font);
extern struct SprData *spr_data_alloc(s32 pieces, u32 flags);
extern s32 spr_tiles_for_size(s32 w, s32 h);
extern struct SprPiece *spr_frame_pieces(struct SprAnim *anim, struct SprFrame *frame);
extern void spr_piece_set(struct SprPiece *piece, s16 x, s16 y, s16 w, s16 h);
extern s16 spr_create_custom(struct SprData *data);

/* sprites by number */
extern s16 spr_create(s16 res);
extern s16 spr_create_pal(s16 res, s16 palette);
extern void spr_free(s16 id);
extern void spr_set_pos(s16 id, s32 x, s32 y, u8 flags);
extern void spr_set_layer(s16 id, s32 layer, s32 priority);
extern void spr_set_anim(s16 id, s32 anim, s32 frame);
extern s32 spr_anim_once(s32 id, s32 speed);
extern void spr_anim_loop(s32 id, s32 speed);
extern void spr_anim_pingpong(s32 id, s32 speed);

#endif
