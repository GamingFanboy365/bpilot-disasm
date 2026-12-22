#include "object.h"

/* The animation of a script for a sprite: a running one with the same owner is
 * shared, otherwise the first free one is set up. No script or no owner: none.
 * The owner is only a number here: the address of an object or of the script. */
void anim_get(s32 sprite, s32 owner, const u8 *script)
{
    s32 i;

    if (script && owner) {
        for (i = 1; i < 128; i++) {
            if (!gAnims[i].users)
                continue;
            if (gAnims[i].owner != owner)
                continue;
            if (gAnims[i].script != script)
                continue;
            gAnims[i].users++;
            gSprites[sprite].anim = i | 0x8000;
            return;
        }
        for (i = 1; gAnims[i].users; i++)
            ;
        if (i < 128) {
            gAnims[i].frame = 0;
            gAnims[i].timer = 0;
            gAnims[i].pos = 0;
            gAnims[i].delay = 0;
            gAnims[i].flags = 0;
            gAnims[i].owner = owner;
            gAnims[i].script = script;
            gAnims[i].users = 1;
            gSprites[sprite].anim = i | 0x8000;
        } else {
            gSprites[sprite].anim = 0;
        }
    } else {
        gSprites[sprite].anim = 0;
    }
}
