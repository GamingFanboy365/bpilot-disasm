/* Differs in x and y (registers swapped) and x << 16, which the ROM computes again and this keeps on the stack */
#include "gba.h"
#include "voxel_system.h"
#include "voxel_util.h"
#include "voxel_text.h"

/* Adds h lines of 8 pixels to the tiles of the sprite, across the borders of tiles and pieces */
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
