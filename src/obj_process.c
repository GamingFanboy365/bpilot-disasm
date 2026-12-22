/* The list of the objects that act */
#include "object.h"

/* sorted by priority; 0 goes to the front */
void obj_add_process(struct Object *obj, s32 priority)
{
    void (*act)(struct Object *obj) = gObjClassTable[obj->class].act;
    struct Object *last, *p;
    s32 found;

    if (act == NULL)
        return;
    obj->flags |= 1 << OBJ_PROCESS;
    obj->priority = priority;
    if (priority && (last = gObjProcessList)) {
        found = 0;
        for (p = gObjProcessList; p != NULL && !found; p = p->next) {
            if (p->priority >= priority) {
                found = 1;
                obj->next = p;
                obj->prev = p->prev;
                if (p->prev)
                    p->prev->next = obj;
                else
                    gObjProcessList = obj;
                p->prev = obj;
            }
            last = p;
        }
        if (!found) {
            obj->next = NULL;
            obj->prev = last;
            last->next = obj;
        }
    } else {
        obj->next = gObjProcessList;
        if (gObjProcessList)
            gObjProcessList->prev = obj;
        obj->prev = NULL;
        gObjProcessList = obj;
    }
}
