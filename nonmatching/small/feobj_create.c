#include "gba.h"
#include "feobj.h"
#include "heap.h"
extern struct FeRecord *gFeLayoutRecord;
extern long gFeObjNextId;
struct FeObj *feobj_create(s32 type, u32 memflags, s32 x, s32 y)
{
    u32 flags = 0x100;
    s32 z = 0;
    const struct FeObjType *info = &gFeObjTypes[type];
    struct FeObj *obj = mem_alloc(info->size, memflags | MEM_CLEAR);
    s32 id;
    struct FeObj **head, **tail;
    if (!obj)
        return NULL;
    obj->flags = flags;
    obj->pieces = NULL;
    obj->type = type;
    obj->x = x << 8;
    obj->y = y << 8;
    id = gFeObjNextId;
    obj->id = id;
    id++;
    obj->record = gFeLayoutRecord;
    gFeLayoutRecord = NULL;
    obj->unk4 = z;
    if (id == -1)
        gFeObjNextId = id + 1;
    else
        gFeObjNextId = id;
    if (info->sprite != -1)
        feobj_add_piece(&obj->pieces, info->sprite, 0);
    gFeObjTypes[obj->type].init(obj);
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
