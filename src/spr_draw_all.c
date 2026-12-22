/* Draws the sprites that were placed since the last frame, in the order of the draw list */
#define OAM_AS_WORDS
#include "sprite.h"
#include "bg.h"
#include "gba.h"

void spr_draw_all(void)
{
    struct Sprite *spr, *next;
    struct SprAnim *anim;
    struct SprFrame *frame;
    u32 oam, *src;
    s32 i, x, y, dx, dy;
    u16 attr0, attr2;

    *(vu16 *)0x04000000 |= 0x1040;
    for (spr = gSprDrawList; spr; spr = next) {
        next = spr->next;
        oam = (u32)spr->oam;
        if (!spr->oam) {
            spr->flags |= SPRF_REDRAW;
            spr->flags |= SPRF_NEW_TILES;
        }
        if (*(u32 *)&spr->scaleX != 0x01000100 || spr->angle)
            spr->flags |= SPRF_REDRAW;
        if (spr->flags & SPRF_BG_RELATIVE) {
            s32 left = gBgSystem->screenX;
            s32 top = gBgSystem->screenY;
            s32 sx = spr->x >> 8;
            s32 sy = spr->y >> 8;

            if (sx <= left - 128 || sx >= left + 368 || sy <= top - 48 || sy >= top + 208)
                spr->flags |= SPRF_HIDDEN;
        }
        if (spr->flags & SPRF_DELETE) {
            spr_free_p(spr);
        } else if (spr->flags & SPRF_HIDDEN) {
            oam = 0;
            spr->oam = (u16 *)oam;
        } else if (!(spr->flags & SPRF_REDRAW)) {
            /* only moves: copies the entries of the last frame */
            if (spr->flags & SPRF_BG_RELATIVE) {
                x = (spr->x >> 8) - gBgSystem->screenX;
                y = (spr->y >> 8) - gBgSystem->screenY;
            } else {
                x = spr->x;
                y = spr->y;
            }
            dx = x - spr->oamX;
            dy = y - spr->oamY;
            spr->oamX = x;
            spr->oamY = y;
            src = (u32 *)oam;
            oam = 0x07000000 + ((u8 *)gOamNext - (u8 *)gOamShadow);
            spr->oam = (u16 *)oam;
            if (gOamNext + spr->oamCount * 2 < gOamEnd) {
                if (dx || dy) {
                    for (i = 0; i < spr->oamCount; i++) {
                        s32 attr = *src++;
                        u8 oy = attr;
                        s32 ox = (attr >> 16) & 0x1FF;

                        oy += dy;
                        ox += dx;
                        attr &= 0xFE00FF00;
                        attr |= (ox & 0x1FF) << 16;
                        attr |= oy;
                        *gOamNext++ = attr;
                        attr = *gOamNext;
                        attr &= 0xFFFF0000;
                        attr |= *src++ & 0xFFFF;
                        *gOamNext++ = attr;
                    }
                } else {
                    for (i = 0; i < spr->oamCount; i++) {
                        u32 attr;

                        *gOamNext++ = *src++;
                        attr = *gOamNext & 0xFFFF0000;
                        attr |= *src++ & 0xFFFF;
                        *gOamNext++ = attr;
                    }
                }
            }
            if ((spr->flags & (SPRF_NEW_TILES | SPRF_SHARED | 0x400)) == SPRF_NEW_TILES) {
                struct SprAnim *a = SPR_ANIM(spr->data, spr->anim);

                spr_queue_tiles(spr, a, &a->frames[spr->frame >> 8]);
            }
        } else {
            if (spr->newPalette != -1)
                spr_update_palette(spr);
            attr0 = spr->flags & 4;
            attr0 = attr0 << 8;
            attr2 = spr->priority << 10;
            attr2 |= spr->palSlot << 12;
            anim = SPR_ANIM(spr->data, spr->anim);
            frame = &anim->frames[spr->frame >> 8];
            spr->oam = NULL;
            if (spr->angle == 0 && *(u32 *)&spr->scaleX == 0x01000100) {
                spr->flags &= ~(SPRF_AFFINE | SPRF_DOUBLE_SIZE);
                spr_draw_plain(spr, anim, frame, attr0, attr2);
            } else if (spr->angle == 0 && spr->scaleX <= 0x100 && spr->scaleY <= 0x100) {
                spr->flags &= ~SPRF_DOUBLE_SIZE;
                spr->flags |= SPRF_AFFINE;
                spr_draw_scaled(spr, anim, frame, attr0, attr2);
            } else {
                spr->flags |= SPRF_AFFINE | SPRF_DOUBLE_SIZE;
                spr_draw_rotated(spr, anim, frame, attr0, attr2);
            }
            if ((spr->flags & (SPRF_NEW_TILES | SPRF_SHARED | 0x400)) == SPRF_NEW_TILES)
                spr_queue_tiles(spr, anim, frame);
        }
        spr->flags = (spr->flags | SPRF_DELETE) & ~(SPRF_REDRAW | SPRF_NEW_TILES | 0x40000);
    }
}
