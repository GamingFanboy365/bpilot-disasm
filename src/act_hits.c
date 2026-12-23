/* Collisions between objects, and the racer whose engine is heard besides the player's */
#include "object.h"
#include "main.h"
#include "animation.h"

/* All set to -1; nothing reads them */
struct SfxData {
    s32 unk0;
    s32 unk4;
    s32 unk8;
};

void act_hits(struct Object *obj)
{
    if (frame_flag_get(6))
        obj_check_hits();
}

void init_sfx(struct Object *obj)
{
    struct SfxData *data;

    obj->flags = 1;
    data = obj->data;
    data->unk8 = -1;
    data->unk0 = -1;
    data->unk4 = -1;
}
