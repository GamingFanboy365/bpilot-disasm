/* OAM entries of a sprite: plain, scaled, or rotated and scaled */
#include "sprite.h"
#include "bg.h"

extern s8 gSprShapeWidths[12];
extern s8 gSprShapeHeights[12];
extern struct SprPiece *spr_frame_pieces(struct SprAnim *anim, struct SprFrame *frame);
extern s32 spr_frame_piece_count(struct SprFrame *frame);
extern void (*gSprDrawScaledCode)(struct Sprite *spr, struct SprPiece *piece, u32 attr01, u16 attr2, s32 x, s32 y, s32 count);   /* spr_build_oam_parts in RAM */
extern const u16 gSpriteScaleReciprocals[];
extern const s16 gSinTable256[];

/* spr_screen_pos, inline */
static inline void spr_pos(struct Sprite *spr, s32 *x, s32 *y)
{
    if (spr->flags & SPRF_BG_RELATIVE) {
        *x = (spr->x >> 8) - gBgSystem->screenX;
        *y = (spr->y >> 8) - gBgSystem->screenY;
    } else {
        *x = spr->x;
        *y = spr->y;
    }
}

void spr_draw_plain(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame, u16 attr0, u16 attr2)
{
    struct SprPiece *piece = spr_frame_pieces(anim, frame);
    s32 count = spr_frame_piece_count(frame);
    s32 tile, x, y;

    if (gOamNext + count >= gOamEnd)
        return;
    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SprAnim *a = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SprFrame *f = &a->frames[n];
            u8 *base = (u8 *)a + a->frames[0].tiles;
            u8 *p;

            if (spr->flags & SPRF_TILES_RAW) {
                s32 i;

                p = base;
                for (i = 0; i < n; i++) {
                    u32 *src = (u32 *)((u8 *)a + a->frames[i].tiles);

                    p += *src >> 8;
                }
            } else {
                p = (u8 *)a + f->tiles;
            }
            tile += (u32)(p - base) / 32;
        }
    } else {
        tile = spr->tile;
    }
    attr2 += tile;
    spr_pos(spr, &x, &y);
    spr->oamX = x;
    spr->oamY = y;
    spr->oam = (u16 *)((struct OamEntry *)0x07000000 + (gOamNext - gOamShadow));
    spr->oamCount = count;
    switch (spr->flags & 3) {
    case 0:
        do {
            u32 attr01, attr1;

            x += piece->x;
            y += piece->y;
            attr01 = (piece->shape & 12) << 12 | attr0 | (y & 0xFF);
            attr1 = (piece->shape & 3) << 14;
            attr1 |= x & 0x1FF;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 1: {
        s32 flip = 0x1000;

        do {
            u32 attr01, attr1;
            s32 px;

            x -= piece->x;
            y += piece->y;
            px = x - gSprShapeWidths[piece->shape];
            attr01 = (piece->shape & 12) << 12 | attr0 | (y & 0xFF);
            attr1 = (piece->shape & 3) << 14;
            attr1 |= flip;
            attr1 |= px & 0x1FF;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    }
    case 2: {
        s32 flip = 0x2000;

        do {
            u32 attr01, attr1;
            u8 py;

            x += piece->x;
            y -= piece->y;
            py = y - gSprShapeHeights[piece->shape];
            attr01 = (piece->shape & 12) << 12 | attr0 | py;
            attr1 = (piece->shape & 3) << 14;
            attr1 |= flip;
            attr1 |= x & 0x1FF;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    }
    case 3: {
        s32 flip = 0x3000;

        do {
            u32 attr01, attr1;
            s32 px;
            u8 py;

            x -= piece->x;
            y -= piece->y;
            px = x - gSprShapeWidths[piece->shape];
            py = y - gSprShapeHeights[piece->shape];
            attr01 = (piece->shape & 12) << 12 | attr0 | py;
            attr1 = (piece->shape & 3) << 14;
            attr1 |= flip;
            attr1 |= px & 0x1FF;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    }
    }
}

/* Scaled down, in the normal size of the OBJs */
void spr_draw_scaled(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame, u16 attr0, u16 attr2)
{
    struct SprPiece *piece = spr_frame_pieces(anim, frame);
    s32 count = spr_frame_piece_count(frame);
    u16 affine;
    s32 tile, x, y;
    s16 scaleX, scaleY;

    if (gOamNext + count >= gOamEnd)
        return;
    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SprAnim *a = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SprFrame *f = &a->frames[n];
            u8 *first = (u8 *)a + a->frames[0].tiles;
            u8 *p;
            s32 i;

            if (spr->flags & SPRF_TILES_RAW) {
                p = first;
                for (i = 0; i < n; i++) {
                    u32 *src = (u32 *)((u8 *)a + a->frames[i].tiles);

                    p += *src >> 8;
                }
            } else {
                p = (u8 *)a + f->tiles;
            }
            tile += (u32)(p - first) >> 5;
        }
    } else {
        tile = spr->tile;
    }
    attr2 += tile;
    spr_pos(spr, &x, &y);
    spr->oamX = x;
    spr->oamY = y;
    spr->oam = (u16 *)((struct OamEntry *)0x07000000 + (gOamNext - gOamShadow));
    spr->oamCount = count;
    x <<= 8;
    y <<= 8;
    scaleX = gSpriteScaleReciprocals[spr->scaleX + 9];
    scaleY = gSpriteScaleReciprocals[spr->scaleY + 9];
    if (spr->flags & 1)
        scaleX = -scaleX;
    if (spr->flags & 2)
        scaleY = -scaleY;
    affine = oam_affine_add(scaleX, 0, 0, scaleY) << 9;
    attr0 |= 0x100;
    if (gSprDrawScaledCode) {
        gSprDrawScaledCode(spr, piece, attr0 | affine << 16, attr2, x, y, count);
        return;
    }
    switch (spr->flags & 3) {
    case 0:
        do {
            u32 attr01, attr1;
            u16 ox;
            u8 oy;

            x += piece->x * spr->scaleX;
            y += piece->y * spr->scaleY;
            ox = (x - (0x100 - spr->scaleX) * (gSprShapeWidths[piece->shape] / 2)) >> 8;
            oy = (y - (0x100 - spr->scaleY) * (gSprShapeHeights[piece->shape] / 2)) >> 8;
            attr01 = (piece->shape & 12) << 12 | attr0 | oy;
            attr1 = (piece->shape & 3) << 14 | affine;
            attr1 |= ox & 0x1FF;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 1:
        do {
            u32 attr01, attr1;
            u8 shape;
            s16 ox;
            u8 oy;

            x -= piece->x * spr->scaleX;
            y += piece->y * spr->scaleY;
            shape = piece->shape;
            ox = (x >> 8) - gSprShapeWidths[shape] + ((0x100 - spr->scaleX) * (gSprShapeWidths[shape] / 2) >> 8);
            oy = (y - (0x100 - spr->scaleY) * (gSprShapeHeights[shape] / 2)) >> 8;
            attr01 = (shape & 12) << 12 | attr0 | oy;
            attr1 = (shape & 3) << 14 | affine;
            ox &= 0x1FF;
            attr1 |= ox;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 2:
        do {
            u32 attr01, attr1;
            u8 shape;
            u16 ox;
            u8 oy;

            x += piece->x * spr->scaleX;
            y -= piece->y * spr->scaleY;
            shape = piece->shape;
            ox = (x - (0x100 - spr->scaleX) * (gSprShapeWidths[shape] / 2)) >> 8;
            oy = (y >> 8) - gSprShapeHeights[shape] + ((0x100 - spr->scaleY) * (gSprShapeHeights[shape] / 2) >> 8);
            attr01 = (shape & 12) << 12 | attr0 | oy;
            attr1 = (shape & 3) << 14 | affine;
            attr1 |= ox & 0x1FF;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 3:
        do {
            u32 attr01, attr1;
            u8 shape;
            s16 ox;
            u8 oy;

            x -= piece->x * spr->scaleX;
            y -= piece->y * spr->scaleY;
            shape = piece->shape;
            ox = (x >> 8) - gSprShapeWidths[shape] + ((0x100 - spr->scaleX) * (gSprShapeWidths[shape] / 2) >> 8);
            oy = (y >> 8) - gSprShapeHeights[shape] + ((0x100 - spr->scaleY) * (gSprShapeHeights[shape] / 2) >> 8);
            attr01 = (shape & 12) << 12 | attr0 | oy;
            attr1 = (shape & 3) << 14 | affine;
            ox &= 0x1FF;
            attr1 |= ox;
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    }
}

/* Rotated or enlarged: OBJs of double size */
void spr_draw_rotated(struct Sprite *spr, struct SprAnim *anim, struct SprFrame *frame, u16 attr0, u16 attr2)
{
    struct SprPiece *piece = spr_frame_pieces(anim, frame);
    s32 count = spr_frame_piece_count(frame);
    u16 affine;
    s32 tile;
    u8 *first;
    s32 x, y;
    s16 scaleX, scaleY;
    s16 sin, cos;
    u8 angle;
    s32 cx, cy, ox;
    u8 shape;
    s32 rx, ry, cosX, cosY, sinX, sinY;

    if (gOamNext + count >= gOamEnd)
        return;
    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SprAnim *a = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SprFrame *f = &a->frames[n];
            u8 *p;
            s32 i;

            first = (u8 *)a + a->frames[0].tiles;
            if (spr->flags & SPRF_TILES_RAW) {
                p = first;
                for (i = 0; i < n; i++) {
                    u32 *src = (u32 *)((u8 *)a + a->frames[i].tiles);

                    p += *src >> 8;
                }
            } else {
                p = (u8 *)a + f->tiles;
            }
            tile += (u32)(p - first) >> 5;
        }
    } else {
        tile = spr->tile;
    }
    attr2 += tile;
    if (spr->flags & SPRF_BG_RELATIVE) {
        x = (spr->x >> 8) - gBgSystem->screenX;
        y = (spr->y >> 8) - gBgSystem->screenY;
    } else {
        x = spr->x;
        y = spr->y;
    }
    spr->oamX = x;
    spr->oamY = y;
    spr->oam = (u16 *)((struct OamEntry *)0x07000000 + (gOamNext - gOamShadow));
    spr->oamCount = count;
    angle = spr->angle;
    scaleX = gSpriteScaleReciprocals[spr->scaleX + 9];
    scaleY = gSpriteScaleReciprocals[spr->scaleY + 9];
    if (spr->flags & 1)
        scaleX = -scaleX;
    if (spr->flags & 2)
        scaleY = -scaleY;
    sin = gSinTable256[angle];
    cos = gSinTable256[(u8)(angle + 0x40)];
    affine = oam_affine_add(cos * scaleX >> 8, sin * scaleX >> 8, -sin * scaleY >> 8, cos * scaleY >> 8) << 9;
    attr0 |= 0x300;
    rx = 0;
    ry = 0;
    cosX = cos * spr->scaleX;
    cosY = cos * spr->scaleY;
    sinX = sin * spr->scaleX;
    sinY = sin * spr->scaleY;
    switch (spr->flags & 3) {
    case 0:
        do {
            u32 attr01, attr1;

            rx += piece->x;
            ry += piece->y;
            shape = piece->shape;
            cx = rx + (gSprShapeWidths[shape] >> 1);
            cy = ry + (gSprShapeHeights[shape] >> 1);
            ox = ((cx * cosX - cy * sinY) >> 16) - gSprShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gSprShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 1:
        do {
            u32 attr01, attr1;

            rx -= piece->x;
            ry += piece->y;
            shape = piece->shape;
            cx = rx + (gSprShapeWidths[shape] >> 1);
            cy = ry + (gSprShapeHeights[shape] >> 1);
            cx -= gSprShapeWidths[shape];
            ox = ((cx * cosX - cy * sinY) >> 16) - gSprShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gSprShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 2:
        do {
            u32 attr01, attr1;

            rx += piece->x;
            ry -= piece->y;
            shape = piece->shape;
            cx = rx + (gSprShapeWidths[shape] >> 1);
            cy = ry + (gSprShapeHeights[shape] >> 1);
            cy -= gSprShapeHeights[shape];
            ox = ((cx * cosX - cy * sinY) >> 16) - gSprShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gSprShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    case 3:
        do {
            u32 attr01, attr1;

            rx -= piece->x;
            ry -= piece->y;
            shape = piece->shape;
            cx = rx + (gSprShapeWidths[shape] >> 1);
            cy = ry + (gSprShapeHeights[shape] >> 1);
            cx -= gSprShapeWidths[shape];
            cy -= gSprShapeHeights[shape];
            ox = ((cx * cosX - cy * sinY) >> 16) - gSprShapeWidths[shape];
            cy = ((cy * cosY + cx * sinX) >> 16) - gSprShapeHeights[shape];
            ox += x;
            cy += y;
            attr01 = (shape & 12) << 12 | attr0 | (cy & 0xFF);
            attr1 = (shape & 3) << 14 | affine | (ox & 0x1FF);
            attr1 <<= 16;
            attr1 |= attr01;
            gOamNext->attr01 = attr1;
            gOamNext->attr2 = attr2;
            gOamNext++;
            attr2 += piece->tileCount;
            piece++;
        } while (--count);
        break;
    }
}
