/* Object layout of a course: records of different sizes, by type */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_asset.h"
#include "voxel_object.h"

struct ObjLayout {
    s32 count;
    void *data;
    s32 size;                   /* of data */
    struct LayoutRecord *records;
};

extern struct ObjLayout gObjLayoutCount;
extern s32 gGameMode;

extern s32 level_obj_in_mode(s32 mode, s32 type);
extern s32 level_obj_mode_flag4(s32 mode, s32 type);

#define NEXT_RECORD(r) ((struct LayoutRecord *)((u8 *)(r) + gObjClasses[(r)->type].recordSize))

/* flags of a record */
#define LAYOUT_SKIP 8
#define LAYOUT_HUD 0x100

void obj_layout_free(void)
{
    heap_free(gObjLayoutCount.data);
    gObjLayoutCount.data = NULL;
    gObjLayoutCount.records = NULL;
    gObjLayoutCount.count = 0;
    gObjLayoutCount.size = 0;
}

/* Creates the objects of the layout */
void obj_layout_load(s32 id)
{
    u16 *p;
    struct LayoutRecord *r;
    s32 i, count, size;

    p = asset_load(6, id, 0, (u32 *)&gObjLayoutCount.size);
    gObjLayoutCount.data = p;
    gObjLayoutCount.records = (struct LayoutRecord *)(p + 1);
    count = *p;
    gObjLayoutCount.count = count;
    gObjLayoutRecord = NULL;
    r = (struct LayoutRecord *)(p + 1);
    for (i = 0; i < gObjLayoutCount.count; i++) {
        size = gObjClasses[r->type].recordSize;
        if (!(r->flags & LAYOUT_SKIP) && level_obj_in_mode(gGameMode, r->type)) {
            gObjLayoutRecord = r;
            if (r->flags & LAYOUT_HUD)
                obj_create_hud(r->type, 0, r->x, r->y);
            else
                obj_create(r->type, level_obj_mode_flag4(gGameMode, r->type) ? 4 : 0, r->x, 0, r->y);
        }
        r = (struct LayoutRecord *)((u8 *)r + size);
    }
}

/* The first record of a type from this one on */
struct LayoutRecord *obj_layout_find(struct LayoutRecord *first, s32 type)
{
    struct LayoutRecord *r = first;
    s32 i;

    for (i = 0; i < gObjLayoutCount.count; i++) {
        if (r->type == type)
            return r;
        r = NEXT_RECORD(r);
    }
    return NULL;
}

/* The start position with this number */
struct LayoutRecord *obj_layout_find_id(s32 id)
{
    struct LayoutRecord *r = gObjLayoutCount.records;

    while ((r = obj_layout_find(r, 1)) != NULL) {
        if (r->id == id)
            return r;
        r = NEXT_RECORD(r);
    }
    return NULL;
}

#endif
