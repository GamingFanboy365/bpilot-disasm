/* Sprite numbers, single OAM entries */
#include "sprite.h"

extern s32 div(s32 denom, s32 num);
extern struct Sprite *spr_ptr(s32 id);

struct Sprite *spr_ptr(s32 id)
{
    return &gSprArray[id];
}

s32 spr_index(struct Sprite *spr)
{
    return div(sizeof(struct Sprite), (u8 *)spr - (u8 *)gSprArray);
}

void oam_put(u16 attr0, u16 attr1, u16 attr2)
{
    gOamNext->attr01 = attr0 | attr1 << 16;
    gOamNext->attr2 = attr2;
    gOamNext++;
}

void oam_put_checked(u16 attr0, u16 attr1, u16 attr2)
{
    if (gOamNext < gOamEnd) {
        gOamNext->attr01 = attr0 | attr1 << 16;
        gOamNext->attr2 = attr2;
        gOamNext++;
    }
}
