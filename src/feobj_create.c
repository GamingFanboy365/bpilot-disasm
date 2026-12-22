/* Front end objects: a new one, at the end of the list */
#include "gba.h"
#include "feobj.h"
#include "heap.h"

/* The type is an enum: the compiler takes writes to s32 variables as no change of it */
enum FeObjId { FEOBJ_NONE = -1, FEOBJ_0 };
#define FEOBJ_TYPE(obj) (*(enum FeObjId *)&(obj)->type)

extern struct FeRecord *gFeLayoutRecord;
extern s32 gFeObjNextId;

/* Always used with flags FEOBJF_LISTED and z 0 */
static inline struct FeObj *feobj_new(s32 type, u32 memflags, u32 flags, s32 x, s32 z, s32 y)
{
    const struct FeObjType *info = &gFeObjTypes[type];
    struct FeObj *obj = mem_alloc(info->size, memflags | MEM_CLEAR);
    struct FeObj **head, **tail;
    s32 id;

    if (!obj)
        return NULL;
    obj->pieces = NULL;
    FEOBJ_TYPE(obj) = type;
    obj->x = x << 8;
    obj->flags = flags;
    obj->y = y << 8;
    obj->unk4 = z;
    id = gFeObjNextId;
    obj->id = id;
    id++;
    obj->record = gFeLayoutRecord;
    gFeLayoutRecord = NULL;
    if (id == -1)
        gFeObjNextId = id + 1;
    else
        gFeObjNextId = id;
    if (info->sprite != -1)
        feobj_add_piece(&obj->pieces, info->sprite, 0);
    gFeObjTypes[FEOBJ_TYPE(obj)].init(obj);
    head = &gFeObjHead;
    tail = &gFeObjTail;
    if (*head == NULL) {
        *head = obj;
        *tail = obj;
        obj->next = NULL;
        obj->prev = NULL;
    } else {
        obj->next = NULL;
        obj->prev = *tail;
        (*tail)->next = obj;
        *tail = obj;
    }
    if (obj->flags & FEOBJF_KILL) {
        feobj_destroy(obj);
        obj = NULL;
    }
    return obj;
}

struct FeObj *feobj_create(s32 type, u32 memflags, s32 x, s32 y)
{
    return feobj_new(type, memflags, FEOBJF_LISTED, x, 0, y);
}
