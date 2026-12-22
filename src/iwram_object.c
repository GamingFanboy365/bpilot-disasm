/* Objects of the race, ARM code in IWRAM */
#include "iwram.h"
#include "object.h"

extern s32 gAreaMinX;
extern s32 gAreaSizeX;
extern s32 gAreaMinZ;
extern s32 gAreaSizeZ;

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

/* the box around the hitbox at the old and the new place */
void obj_update_sweep_box(struct Object *obj)
{
    s32 minX, maxX, minY, maxY, minZ, maxZ, t, r;

    minX = obj->startX;
    minY = obj->startY;
    minZ = obj->startZ;
    maxX = obj->x;
    maxY = obj->y;
    maxZ = obj->z;
    if (minX > maxX) {
        t = minX;
        minX = maxX;
        maxX = t;
    }
    if (minY > maxY) {
        t = minY;
        minY = maxY;
        maxY = t;
    }
    if (minZ > maxZ) {
        t = minZ;
        minZ = maxZ;
        maxZ = t;
    }
    r = obj->radius;
    obj->minX = minX -= r;
    obj->maxX = maxX += r;
    obj->minY = minY -= r;
    obj->maxY = maxY += r;
    obj->minZ = minZ -= r;
    obj->maxZ = maxZ += r;
    obj->gridX = grid_span_mask(minX, maxX, gAreaMinX, gAreaSizeX);
    obj->gridZ = grid_span_mask(minZ, maxZ, gAreaMinZ, gAreaSizeZ);
}
