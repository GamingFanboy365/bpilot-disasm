/* Differs only in one register pair: the ROM keeps the tile address in r4 as if it lived across a call */
#include "gba.h"
#include "voxel_system.h"
#include "voxel_util.h"
#include "voxel_text.h"

/* Makes a sprite with a whole text; \n starts a line, CH_PAGE ends the page */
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
        dst = sprite_get_tile_p(spr) * 32 + 0x06010000;
        mem_fill32(0, (void *)dst, size->bytes);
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
