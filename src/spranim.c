/* Playing the animations of sprites */
#include "sprite.h"

/* All of them take the speed in 1/256 frames; a negative one plays backwards */

s32 spr_anim_once(s32 id, s32 speed)
{
    struct Sprite *spr = &gSprArray[id];
    s32 old = spr->frame >> 8;
    struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;
    s32 ended = 0;

    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= count << 8) {
                spr->frame = (count - 1) << 8;
                ended = 1;
            }
        } else if (spr->frame < 0) {
            spr->frame = 0;
            ended = 1;
        }
    }
    if (spr->frame >> 8 != old) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
    return ended;
}

s32 spr_anim_once_range(s32 id, s32 speed, s32 first, s32 last)
{
    struct Sprite *spr = &gSprArray[id];
    s32 old = spr->frame >> 8;
    struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;
    s32 ended;

    last++;
    ended = 0;
    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= last << 8) {
                spr->frame = (last - 1) << 8;
                ended = 1;
            }
        } else if (spr->frame < first << 8) {
            spr->frame = first << 8;
            ended = 1;
        }
    }
    if (spr->frame >> 8 != old) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
    return ended;
}

void spr_anim_loop(s32 id, s32 speed)
{
    struct Sprite *spr = &gSprArray[id];
    s32 old = spr->frame >> 8;
    struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            while (spr->frame >= count << 8)
                spr->frame -= count << 8;
        } else {
            while (spr->frame < 0)
                spr->frame += count << 8;
        }
    }
    if (spr->frame >> 8 != old) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

void spr_anim_loop_range(s32 id, s32 speed, s32 first, s32 last)
{
    struct Sprite *spr = &gSprArray[id];
    s32 old = spr->frame >> 8;
    struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            while (spr->frame >> 8 > last)
                spr->frame -= (last - first + 1) << 8;
        } else {
            while (spr->frame >> 8 > first)
                spr->frame += (last - first + 1) << 8;
        }
    }
    if (spr->frame >> 8 != old) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

void spr_anim_pingpong(s32 id, s32 speed)
{
    struct Sprite *spr = &gSprArray[id];
    s32 old = spr->frame >> 8;
    struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (spr->flags & SPRF_BACKWARDS)
        speed = -speed;
    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= count << 8) {
                spr->frame = ((count - 1) << 8) - speed;
                spr->flags ^= SPRF_BACKWARDS;
            }
        } else if (spr->frame < 0) {
            spr->frame = 0x100 - speed;
            spr->flags ^= SPRF_BACKWARDS;
        }
    }
    if (spr->frame >> 8 != old) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

void spr_anim_pingpong_range(s32 id, s32 speed, s32 first, s32 last)
{
    struct Sprite *spr = &gSprArray[id];
    s32 old = spr->frame >> 8;
    struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
    s32 count = anim->frameCount;

    if (spr->flags & SPRF_BACKWARDS)
        speed = -speed;
    last++;
    if (count > 0) {
        spr->frame += speed;
        if (speed > 0) {
            if (spr->frame >= last << 8) {
                spr->frame = ((last - 1) << 8) - speed;
                spr->flags ^= SPRF_BACKWARDS;
            }
        } else if (spr->frame < first << 8) {
            spr->frame = ((first + 1) << 8) - speed;
            spr->flags ^= SPRF_BACKWARDS;
        }
    }
    if (spr->frame >> 8 != old) {
        spr->flags |= SPRF_REDRAW;
        spr->flags |= SPRF_NEW_TILES;
    }
}

/* Hides the OAM entries of blinking sprites by an 8-frame counter */
void spr_blink_update(void)
{
    struct Sprite *spr;
    u32 hide;
    u16 *oam;
    u32 n;
    u32 flags;

    hide = gSprBlinkCounter & 1 ? 0x10 : 8;
    if (gSprBlinkCounter & 4)
        hide = 0x20;
    gSprBlinkCounter++;
    for (spr = gSprDrawList; spr; spr = spr->next) {
        flags = spr->flags;
        if (flags & SPRF_BLINK_MASK) {
            if (flags & hide) {
                oam = spr->oam;
                if (oam) {
                    for (n = spr->oamCount; n--; oam += 4)
                        *oam = (*oam & ~0x300) | 0x200;
                }
            } else {
                oam = spr->oam;
                if (oam) {
                    for (n = spr->oamCount; n--; oam += 4) {
                        u32 attr = *oam & ~0x300;

                        if (flags & SPRF_AFFINE)
                            attr |= flags & SPRF_DOUBLE_SIZE ? 0x300 : 0x100;
                        *oam = attr;
                    }
                }
            }
        }
    }
}
