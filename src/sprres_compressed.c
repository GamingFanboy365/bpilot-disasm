/* Sprite resources: which of them are compressed */
#include "sprite.h"

s32 spr_res_is_compressed(s32 id)
{
    u8 *p = res_get(1, id);

    switch (*p >> 4) {
    case 0:
        return 0;
    case 1:
    case 2:
    case 3:
        return 1;
    case 4:
        return 0;
    case 5:
    case 6:
        return 1;
    }
    return 0;
}
