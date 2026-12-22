#include "object.h"
#include "game.h"
#include "main.h"

struct FloorPoint {
    s16 dx, dz;
};

/* A piece of ground of another kind: a polygon, seen from above */
struct FloorArea {
    /* 00 */ u8 type;
    /* 01 */ u8 type2;
    /* 02 */ s16 x, z;                      /* the first corner */
    /* 06 */ s16 minX, maxX;
    /* 0A */ s16 minZ, maxZ;
    /* 0E */ u16 count;
    /* 10 */ u32 gridX;                     /* bits of the grid columns touched */
    /* 14 */ u32 gridZ;
    /* 18 */ struct FloorPoint points[1];   /* count of them: back to the next corner */
};

struct FloorAreas {
    /* 00 */ s32 count;
    /* 04 */ s32 unk4[4];
    /* 14 */ struct FloorArea areas[1];     /* one after the other, sizes differ */
};

/* Is the point inside? Counts the edges crossed on one side of it */
static inline s32 area_contains(const struct FloorArea *area, s32 x, s32 z)
{
    s32 below, prevX, prevZ, i, inside;
    const struct FloorPoint *point;
    s32 x0, z0;

    if (area == 0 || area->count == 0)
        return 0;
    if (area->minX > x || area->maxX < x || area->minZ > z || area->maxZ < z)
        return 0;
    inside = 0;
    prevX = area->x - x;
    prevZ = area->z - z;
    x0 = prevX;
    z0 = prevZ;
    point = area->points;
    below = z0 >= 0;
    for (i = 0; i < area->count; i++) {
        s32 dx, dz, below1;

        dx = point->dx;
        x0 -= dx;
        dz = point->dz;
        z0 -= dz;
        below1 = z0 >= 0;
        if (below != below1) {
            s32 right = prevX >= 0, right1 = x0 >= 0;

            if (right1 == right) {
                if (right)
                    inside = !inside;
            } else {
                s32 cross = dx * z0 >= dz * x0;

                if (cross == below1)
                    inside = !inside;
            }
        }
        prevX = x0;
        prevZ = z0;
        below = below1;
        point++;
    }
    return inside;
}

/* The kind of ground under an object, and a second value: of the first area it
 * is in, or else those of the level */
s32 hits_floor_type(struct Object *obj, s32 *type2)
{
    const struct LevelHeader *level = &gLevelHeaders[gGameSetup.level];
    const struct FloorArea *area;
    s32 other, type, i, x, z, count;
    u32 gridX, gridZ;
    const struct FloorAreas *areas;
    const u16 *floor = &level->floorType;

    type = floor[0];
    other = floor[1];
    areas = (const struct FloorAreas *)level->area;
    if (areas == 0) {
        *type2 = other;
        return type;
    }
    x = obj->x >> 8;
    z = obj->z >> 8;
    gridX = obj->gridX;
    gridZ = obj->gridZ;
    count = areas->count;
    area = areas->areas;
    for (i = 0; i < count; i++) {
        if ((area->gridX & gridX) && (area->gridZ & gridZ) && area_contains(area, x, z)) {
            type = area->type;
            other = area->type2;
            i = count;
        }
        area = (const struct FloorArea *)&area->points[area->count];
    }
    *type2 = other;
    return type;
}
