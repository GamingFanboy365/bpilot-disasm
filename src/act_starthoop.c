/* The hoop at the start line, and whether a silver coin is taken */
#include "object.h"
#include "main.h"

s32 silvercoin_is_collected(struct Object *obj)
{
    s32 state = *(s32 *)obj->data;

    if (state == 0 || state == -1)
        return 0;
    return 1;
}
