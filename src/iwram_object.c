/* Objects of the race, ARM code in IWRAM */
#include "iwram.h"
#include "object.h"

/* every 16 frames, an eighth of the objects at a time */
void obj_process_staggered(void)
{
    u32 frame = gFrameCount;
    struct Object *obj;
    s32 mask;

    if ((frame & 0x8008) == 8) {
        mask = (frame & 7) | 8;
        for (obj = gObjProcessList; obj != NULL; obj = obj->next)
            if ((mask & ~obj->flags) == 0)
                gObjClassTable[obj->class].act(obj);
    }
}
