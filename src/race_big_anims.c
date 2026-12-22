/* The animation scripts: every running animation reads its next frame when its time is up */
#include "object.h"
#include "main.h"

/* Bytes of a script: a frame, or 0xFF and a command:
   0 jump (s16 offset), 1 delay (u8), 2 end, 3 and 4 set and clear flag 1 */
void anims_update(void)
{
    struct Anim *anim;
    const u8 *script;
    s32 i, c;
    s16 offset;
    u32 frame = gFrameCount;

    if (!(frame >> 15 & 1) && (frame & 5)) {
        for (i = 1, anim = gAnims; i < 128; i++, anim++) {
            if (anim->users && anim->script) {
                if (anim->timer == 0) {
                    do {
                        c = anim->script[anim->pos++];
                        if (c == 0xFF) {
                            switch (anim->script[anim->pos++]) {
                            case 0:
                                script = anim->script;
                                offset = script[anim->pos] | script[anim->pos + 1] << 8;
                                anim->pos += offset;
                                break;
                            case 1:
                                anim->delay = anim->script[anim->pos++];
                                break;
                            case 2:
                                anim->script = NULL;
                                anim->flags |= 2;
                                c = 0;
                                break;
                            case 3:
                                anim->flags |= 1;
                                break;
                            case 4:
                                anim->flags &= ~1;
                                break;
                            }
                        } else {
                            anim->frame = c;
                        }
                    } while (c == 0xFF);
                    if (race_flag_get(RACE_RUNNING))
                        anim->timer = anim->delay >> 1;
                    else
                        anim->timer = anim->delay;
                }
                anim->timer--;
            }
        }
    }
}
