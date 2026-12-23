#ifndef VOXEL_TEXT_H
#define VOXEL_TEXT_H

#include "types.h"
#include "voxel_sprite.h"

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
    u8 changed;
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
extern u8 gLinkActive;
extern u32 gFrameCount;

extern struct Font *font_get(u32 font);
extern u8 *text_get(s32 id, u32 *flags);

void text_icons_init(void);
s32 text_icon_width(u8 code);
s32 text_icon_place(u8 code, s16 x, s16 y, struct Sprite *text, struct Font *font);
void text_icon_free(struct TextIcon *icon);
struct TextIcon *text_icon_find_free(void);

void win_open(void);
void win_close(void);
void win_bg_enable(s32 layer);
struct WinFrame *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom);
void win_erase(struct WinFrame *frame);
struct WinFrame *speech_bubble_place(const u8 *str, s32 *x, s32 *y, s8 speaker, u32 font);
void text_center_in_box(const u8 *str, u32 font, s32 left, s32 top, s32 right, s32 bottom, s32 *x, s32 *y);

s32 text_at_end(const u8 *str, u32 font);
struct TextObj *textobj_create(s32 text, s32 x, s32 y, u32 font);
struct TextObj *textobj_create_str(const u8 *str, u32 font, s32 x, s32 y);
void textobj_finish(struct TextObj *obj, struct Font *font);
void textobj_skip_page(struct TextObj *obj, struct Font *font);
s32 textobj_next_page(struct TextObj *obj);
s32 textobj_update(struct TextObj *obj, u16 keys);
void textobj_free(struct TextObj *obj);

void text_measure(const u8 *str, u32 font);
s32 text_line_width(const u8 *str, u32 font);
s32 text_align_x(const u8 *str, u32 flags, s32 width);
const struct TextSpriteSize *text_find_sprite_size(s32 width, s32 height);
u32 text_copy_line(u8 *dst, s32 text, s32 line);
s32 text_draw_char(u16 c, u32 font, s32 x, s32 y, struct Sprite *spr, const struct TextSpriteSize *size);
void glyph_blit(const u32 *src, s16 x, s16 y, s16 h, struct Sprite *spr, const struct TextSpriteSize *size);
s16 text_create(const u8 *str, u32 flags);
s16 text_create_per_char(const u8 *str, u32 flags);

#endif
