/* Differs only in the registers of str and font, which are swapped (ROM: str r6, font r7) */
#include "gba.h"
#include "voxel_system.h"
#include "voxel_util.h"
#include "voxel_text.h"

#define GLYPH_CODE(g) (*(u16 *)&(g)->tile)

/* Makes a text sprite with one piece and own tiles for each letter */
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
