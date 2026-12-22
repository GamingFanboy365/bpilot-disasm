/* Objects of the voxel prototype: lists, collisions, creation, update and drawing */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_util.h"
#include "voxel_camera.h"
#include "voxel_object.h"
#include "voxel_sprite.h"
#include "voxel_frontend.h"

struct RaceStateHead {
    u8 unk0[0x18];
    u8 paused;
};

extern const struct ColliderShape gColliderShapes[];
extern struct RaceStateHead *gRaceState;
extern s16 gRaceLevel;
extern struct Object *(*gObjSortFunc)(s32 *frustum, struct Object *list);
extern u32 obj_list_frustum_split[];
extern u32 gObjSortCode[];
extern u32 gObjSortCodeEnd[];
extern struct { s32 x, z, height, pitch, yaw; } gView;

extern s32 level_is_playable_thunk(s32 level);

void obj_list_append(struct Object **head, struct Object **tail, struct Object *obj)
{
    if (!*head) {
        *head = obj;
        *tail = obj;
        obj->next = NULL;
        obj->prev = NULL;
    } else {
        obj->next = NULL;
        obj->prev = *tail;
        obj->prev->next = obj;
        *tail = obj;
    }
}

void obj_list_unlink(struct Object **head, struct Object **tail, struct Object *obj)
{
    if (obj == *head) {
        *head = obj->next;
        (*head)->prev = NULL;
    }
    if (obj == *tail) {
        *tail = obj->prev;
        (*tail)->next = NULL;
    }
    if (obj->prev)
        obj->prev->next = obj->next;
    if (obj->next)
        obj->next->prev = obj->prev;
}

s32 obj_draw_list_remove(struct Object **head, struct Object *obj)
{
    struct Object *p = *head;
    struct Object *before = NULL;

    while (p) {
        if (p == obj) {
            if (!before)
                *head = p->drawNext;
            else
                before->drawNext = p->drawNext;
            return 1;
        }
        before = p;
        p = p->drawNext;
    }
    return 0;
}

void obj_add_collider(struct Object *obj, s32 kind)
{
    struct ObjCollider *c, *p;
    struct Collider *box;
    s32 i = 0;

    while (gColliders->pool[i].used)
        i++;
    c = &gColliders->pool[i];
    if (!obj->colliders) {
        obj->colliders = c;
    } else {
        p = obj->colliders;
        while (p->next)
            p = p->next;
        p->next = c;
    }
    c->used = 1;
    c->offsetX = gColliderShapes[kind].x << 8;
    c->offsetY = gColliderShapes[kind].y << 8;
    c->offsetZ = gColliderShapes[kind].z << 8;
    c->next = NULL;
    box = &c->box;
    c->box.active = 1;
    box->radius = gColliderShapes[kind].radius << 8;
    box->height = gColliderShapes[kind].height << 8;
    box->class = gColliderShapes[kind].class;
    box->obj = obj;
    obj->moved = 1;
    obj_move_colliders(obj);
    collider_register(box);
}

void obj_free_colliders(struct Object *obj)
{
    struct ObjCollider *c = obj->colliders;
    s32 i;

    while (c) {
        collider_unregister(&c->box);
        i = 0;
        while (&gColliders->pool[i] != c)
            i++;
        gColliders->pool[i].used = 0;
        c = c->next;
    }
    obj->colliders = NULL;
}

void collider_register(struct Collider *c)
{
    s32 i = 0;

    switch (c->class) {
    case 2:
        while (gColliders->list2[i])
            i++;
        gColliders->list2[i] = c;
        gColliders->count2++;
        break;
    case 3:
        while (gColliders->list3[i])
            i++;
        gColliders->list3[i] = c;
        gColliders->count3++;
        break;
    case 4:
        while (gColliders->list4[i])
            i++;
        gColliders->list4[i] = c;
        gColliders->count4++;
        break;
    case 1:
        while (gColliders->list1[i])
            i++;
        gColliders->list1[i] = c;
        gColliders->sweeps[i].first4 = 0;
        gColliders->sweeps[i].last4 = 39;
        gColliders->sweeps[i].first3 = 0;
        gColliders->sweeps[i].last3 = 19;
        gColliders->sweeps[i].up = 1;
        gColliders->count1++;
        break;
    }
}

void collider_unregister(struct Collider *c)
{
    s32 i = 0;

    switch (c->class) {
    case 2:
        while (gColliders->list2[i] != c)
            i++;
        gColliders->list2[i] = NULL;
        gColliders->count2--;
        break;
    case 3:
        while (gColliders->list3[i] != c)
            i++;
        gColliders->list3[i] = NULL;
        gColliders->count3--;
        break;
    case 4:
        while (gColliders->list4[i] != c)
            i++;
        gColliders->list4[i] = NULL;
        gColliders->count4--;
        break;
    case 1:
        while (gColliders->list1[i] != c)
            i++;
        gColliders->list1[i] = NULL;
        gColliders->count1--;
        break;
    }
}

/* The boxes, then the distance on the ground against the sum of the radii */
static __inline__ s32 sqr(s32 x)
{
    return x * x;
}

s32 collider_overlap(struct Collider *a, struct Collider *b)
{
    s32 d, dist, result;

    if (a->minX <= b->maxX && a->maxX >= b->minX && a->minZ <= b->maxZ && a->maxZ >= b->minZ && a->minY <= b->maxY && a->maxY >= b->minY) {
        d = a->x - b->x;
        dist = d * d;
        dist += sqr(a->z - b->z);
        d = sqr(a->radius + b->radius);
        result = 1;
        if (dist > d)
            result = 0;
    } else {
        result = 0;
    }
    return result;
}

void obj_add_hit(struct Object *obj, struct Object *other, u32 class)
{
    struct Hit *hit = &gColliders->hits[gColliders->hitCount];
    struct Hit *p;

    gColliders->hitCount++;
    if (gColliders->hitCount < 12) {
        if (!obj->hits) {
            obj->hits = hit;
        } else {
            p = obj->hits;
            while (p->next)
                p = p->next;
            p->next = hit;
        }
        hit->obj = other;
        hit->class = class;
        hit->next = NULL;
    }
}

s32 obj_has_hit_class(struct Object *obj, u32 class)
{
    struct Hit *hit;
    s32 found = 0;

    if (obj->hits) {
        hit = obj->hits;
        do {
            if (hit->class == class) {
                found = 1;
                break;
            }
            hit = hit->next;
        } while (hit);
    }
    return found;
}

void obj_colliders_enable(struct Object *obj)
{
    struct ObjCollider *c;

    for (c = obj->colliders; c; c = c->next)
        c->box.active = 1;
}

void obj_system_init(void)
{
    s32 size;
    u32 *code;

    gObjHudHead = NULL;
    gObjHudTail = NULL;
    gObjWorldHead = NULL;
    gObjWorldTail = NULL;
    gObjDrawList = NULL;
    gObjHiddenList = NULL;
    size = (u8 *)gObjSortCodeEnd - (u8 *)gObjSortCode;
    code = heap_alloc(size, MEM_IWRAM);
    CpuSet(gObjSortCode, code, (size / 4 & 0x1FFFFF) | CPU_32BIT);
    gObjSortFunc = (void *)(code + (*obj_list_frustum_split - *gObjSortCode));
}

void colliders_init(s32 level)
{
    if (level_is_playable_thunk(level)) {
        gColliders = heap_alloc(sizeof(struct Colliders), MEM_CLEAR);
        gColliders->hitCount = 0;
    } else {
        gColliders = NULL;
    }
}

struct Object *obj_create_core(s32 type, s32 memflags, u32 flags, s32 x, s32 y, s32 z)
{
    const struct ObjClass *class = &gObjClasses[type];
    struct Object *obj = heap_alloc(class->size, memflags | MEM_CLEAR);

    if (!obj)
        return NULL;
    obj->pieces = NULL;
    obj->type = type;
    obj->flags = flags;
    obj->x = x << 8;
    obj->y = y << 8;
    obj->z = z << 8;
    obj->serial = gObjSerial;
    obj->record = gObjLayoutRecord;
    gObjLayoutRecord = NULL;
    gObjSerial++;
    if (gObjSerial == -1)
        gObjSerial = 0;
    if (class->sprite != -1)
        piece_add(&obj->pieces, class->sprite, 0);
    gObjClasses[obj->type].init(obj);
    obj->hits = NULL;
    obj->colliders = NULL;
    if (flags & OBJ_HUD) {
        obj_list_append(&gObjHudHead, &gObjHudTail, obj);
    } else {
        if (gObjClasses[obj->type].collider)
            obj_add_collider(obj, gObjClasses[obj->type].collider);
        obj_list_append(&gObjWorldHead, &gObjWorldTail, obj);
        obj->drawNext = gObjDrawList;
        gObjDrawList = obj;
    }
    if (obj->flags & OBJ_DEAD) {
        obj_destroy(obj);
        obj = NULL;
    }
    return obj;
}

struct Object *obj_create_hud(s32 type, s32 memflags, s32 x, s32 y)
{
    return obj_create_core(type, memflags, OBJ_HUD, x, y, 0);
}

struct Object *obj_create(s32 type, s32 memflags, s32 x, s32 y, s32 z)
{
    return obj_create_core(type, memflags, 0, x, y, z);
}

/* There must be one */
struct Object *obj_find_type(s32 type)
{
    struct Object *obj = gObjWorldHead;

    while (obj->type != type)
        obj = obj->next;
    return obj;
}

/* also inlined into the two functions below */
__inline__ void obj_move_colliders(struct Object *obj)
{
    struct ObjCollider *c;
    struct Collider *box;
    s32 x, y, z;

    if (obj->moved) {
        for (c = obj->colliders; c; c = c->next) {
            box = &c->box;
            x = obj->x + c->offsetX;
            box->x = x;
            y = obj->y + c->offsetY;
            box->y = y;
            z = obj->z + c->offsetZ;
            box->z = z;
            box->minX = x - box->radius;
            box->maxX = x + box->radius;
            box->minY = y - box->height;
            box->maxY = y + box->height;
            box->minZ = z - box->radius;
            box->maxZ = z + box->radius;
        }
        obj->moved = 0;
    }
}

void obj_update_world(void)
{
    struct Object *obj, *p, *next;

    if (level_is_playable_thunk(gRaceLevel))
        colliders_update();
    for (p = gObjWorldHead; p; p = next) {
        obj = p;
        gObjClasses[obj->type].update(obj);
        next = obj->next;
        if (obj->flags & OBJ_DEAD) {
            obj_destroy(obj);
        } else {
            obj_move_colliders(obj);
            obj->hits = NULL;
        }
    }
}

void obj_update_hud(void)
{
    struct Object *obj, *p, *next;

    for (p = gObjHudHead; p; p = next) {
        obj = p;
        gObjClasses[obj->type].update(obj);
        next = obj->next;
        if (obj->flags & OBJ_DEAD) {
            obj_destroy(obj);
        } else {
            obj_move_colliders(obj);
            obj->hits = NULL;
        }
    }
}

void obj_update_all(void)
{
    if (!gWorldPaused)
        obj_update_world();
    obj_update_hud();
}

/* Position of every object as seen from the camera */
void obj_transform_to_view(void)
{
    struct Object *obj;
    s32 m[12];
    s32 d[3];
    s32 sinYaw, cosYaw, sinPitch, cosPitch;

    sin_cos_lerp(gView.yaw >> 8, &sinYaw, &cosYaw);
    sin_cos_lerp(-gView.pitch, &sinPitch, &cosPitch);
    m[0] = cosYaw;
    m[2] = sinYaw;
    m[4] = -sinYaw * -sinPitch >> 8;
    m[5] = cosPitch;
    m[6] = cosYaw * -sinPitch >> 8;
    m[8] = -sinYaw;
    m[10] = cosYaw;
    for (obj = gObjDrawList; obj; obj = obj->drawNext) {
        d[0] = obj->x - gView.x;
        d[1] = obj->y - gView.height;
        d[2] = obj->z - gView.z;
        obj->viewX = (m[0] * d[0] + m[2] * d[2]) >> 8;
        obj->viewY = (m[4] * d[0] + m[5] * d[1] + m[6] * d[2]) >> 8;
        obj->viewZ = (m[8] * d[0] + m[10] * d[2]) >> 8;
    }
}

/* Moves all to the hidden list, without sprites */
void obj_hide_world(void)
{
    struct Object *obj, *next;

    for (obj = gObjDrawList; obj; obj = next) {
        next = obj->drawNext;
        piece_list_free_sprites(obj->pieces);
        obj->drawNext = gObjHiddenList;
        gObjHiddenList = obj;
    }
    gObjDrawList = NULL;
}

void obj_draw_hud(void)
{
    struct Object *obj;
    struct Piece *p;
    s32 x, y;

    for (obj = gObjHudHead; obj; obj = obj->next) {
        x = obj->x >> 8;
        y = obj->y >> 8;
        for (p = obj->pieces; p; p = p->next)
            piece_draw_clipped(p, x, y, obj->flags & OBJ_PRIORITY);
    }
}

void obj_draw_all(void)
{
    if (!gRaceState->paused)
        obj_draw_world();
    obj_draw_hud();
}

void obj_kill(struct Object *obj)
{
    obj->flags |= OBJ_DEAD;
}

void obj_destroy(struct Object *obj)
{
    struct Piece *p;

    gObjClasses[obj->type].free(obj);
    obj_free_colliders(obj);
    if (obj->flags & OBJ_HUD) {
        obj_list_unlink(&gObjHudHead, &gObjHudTail, obj);
    } else {
        obj_list_unlink(&gObjWorldHead, &gObjWorldTail, obj);
        if (!obj_draw_list_remove(&gObjHiddenList, obj))
            obj_draw_list_remove(&gObjDrawList, obj);
    }
    p = obj->pieces;
    if (p) {
        while (p->next) {
            piece_destroy(&obj->pieces, p->next);
            p = obj->pieces;
        }
        piece_free_sprite(obj->pieces);
        heap_free(obj->pieces);
    }
    obj->type = -1;
    heap_free(obj);
}

void obj_destroy_all(void)
{
    struct Object *obj, *next;

    for (obj = gObjWorldHead; obj; obj = next) {
        next = obj->next;
        obj->flags &= ~OBJ_KEEP;
        obj_destroy(obj);
    }
    for (obj = gObjHudHead; obj; obj = next) {
        next = obj->next;
        obj->flags &= ~OBJ_KEEP;
        obj_destroy(obj);
    }
}

s32 obj_anim_once(struct Object *obj, s32 speed)
{
    return piece_anim_once(obj->pieces, speed);
}

s32 obj_anim_once_range(struct Object *obj, s32 speed, s32 first, s32 last)
{
    return piece_anim_once_range(obj->pieces, speed, first, last);
}

void obj_anim_loop(struct Object *obj, s32 speed)
{
    piece_anim_loop(obj->pieces, speed);
}

void obj_anim_loop_range(struct Object *obj, s32 speed, s32 first, s32 last)
{
    piece_anim_loop_range(obj->pieces, speed, first, last);
}

void obj_anim_pingpong(struct Object *obj, s32 speed)
{
    piece_anim_pingpong(obj->pieces, speed);
}

void obj_anim_pingpong_range(struct Object *obj, s32 speed, s32 first, s32 last)
{
    piece_anim_pingpong_range(obj->pieces, speed, first, last);
}

void obj_seq_loop(struct Object *obj, s32 speed)
{
    piece_seq_loop(obj->pieces, speed);
}

s32 obj_seq_once(struct Object *obj, s32 speed)
{
    return piece_seq_once(obj->pieces, speed);
}

void obj_multiseq_loop(struct Object *obj, s32 speed)
{
    piece_multiseq_loop(obj->pieces, speed);
}

s32 obj_multiseq_once(struct Object *obj, s32 speed)
{
    return piece_multiseq_once(obj->pieces, speed);
}
s32 obj_anim_frame_count(struct Object *obj)
{
    u8 *p = (u8 *)asset_get_ptr(1, obj->pieces->res);
    u32 type = *p >> 4;
    struct SpriteRes *res = NULL;
    struct SpriteAnim *anim;

    switch (type) {
    case 1:
    case 2:
    case 3:
        res = sprite_gfx_get(obj->pieces->res);
        break;
    case 0:
    case 4:
        res = (struct SpriteRes *)(p + 4);
        break;
    }
    anim = SPR_ANIM(res, obj->pieces->anim);
    return anim->frameCount;
}

/* Only the list of class 4 is sorted, and only when asked for class 3 */
void colliders_sort_x(s32 class)
{
    struct Collider *a, *b;
    s32 i, j;

    if (class == 3) {
        for (i = 0; i < 40 && gColliders->list4[i]; i++) {
            for (j = i + 1; j < 40 && gColliders->list4[j]; j++) {
                if (gColliders->list4[j]->x < gColliders->list4[i]->x) {
                    b = gColliders->list4[i];
                    gColliders->list4[i] = gColliders->list4[j];
                    gColliders->list4[j] = b;
                }
            }
        }
    }
}

/* Position on the screen of a point in the course; FALSE if it is behind the camera or too far */
s32 world_to_screen(s32 x, s32 y, s32 z, s32 *sx, s32 *sy)
{
    s32 m[3][4];
    s32 d[3];
    s32 v[3];
    s32 sin, cos;
    s32 scale;

    sin_cos_lerp(gView.yaw >> 8, &sin, &cos);
    m[0][0] = cos;
    m[0][2] = sin;
    m[2][0] = -sin;
    m[2][2] = cos;
    d[0] = x - gView.x;
    d[1] = y - gView.height;
    d[2] = z - gView.z;
    v[0] = (m[0][0] * d[0] + m[0][2] * d[2]) >> 8;
    v[1] = d[1];
    v[2] = (m[2][0] * d[0] + m[2][2] * d[2]) >> 8;
    z = -v[2];
    if (z < 0x100 || z > 0x10000)
        return 0;
    scale = div(z >> 4, 0x100000);
    x = ((v[0] * scale) >> 8) * 210 >> 16;
    y = ((v[1] * scale) >> 8) * 256;
    y >>= 18;
    x += 120;
    y = 80 - y;
    *sx = x;
    *sy = y;
    return 1;
}

/* Tests the planes against each other and against the lists 2-4; the
   lists 3 and 4 are sorted by x and swept in turns to either side */
void colliders_update(void)
{
    struct Collider *a, *b;
    s32 i, j, n, go;

    gColliders->hitCount = 0;
    for (i = 0; i < gGameMode.racerCount; i++) {
        a = gColliders->list1[i];
        if (a && a->active) {
            for (j = i + 1; j < gGameMode.racerCount; j++) {
                b = gColliders->list1[j];
                if (b && b->active && collider_overlap(a, b)) {
                    obj_add_hit(a->obj, b->obj, b->class);
                    obj_add_hit(b->obj, a->obj, a->class);
                }
            }
            n = 0;
            for (j = 0; n < gColliders->count2; j++) {
                b = gColliders->list2[j];
                if (b && b->active) {
                    if (collider_overlap(a, b)) {
                        obj_add_hit(a->obj, b->obj, b->class);
                        obj_add_hit(b->obj, a->obj, a->class);
                    }
                    n++;
                }
            }
            if (gColliders->sweeps[i].up)
                j = gColliders->sweeps[i].first4;
            else
                j = gColliders->sweeps[i].last4;
            go = 1;
            while (go) {
                b = gColliders->list4[j];
                if (b && b->active && collider_overlap(a, b))
                    obj_add_hit(a->obj, b->obj, b->class);
                if (gColliders->sweeps[i].up) {
                    if (b && b->active && a->maxX < b->minX) {
                        gColliders->sweeps[i].last4 = j;
                        go = 0;
                    }
                    j++;
                    if (j >= 40)
                        go = 0;
                } else {
                    if (b && b->active && a->minX > b->maxX) {
                        gColliders->sweeps[i].first4 = j;
                        go = 0;
                    }
                    j--;
                    if (j < 0)
                        go = 0;
                }
            }
            if (gColliders->sweeps[i].up)
                j = gColliders->sweeps[i].first3;
            else
                j = gColliders->sweeps[i].last3;
            go = 1;
            while (go) {
                b = gColliders->list3[j];
                if (b && b->active) {
                    if (collider_overlap(a, b)) {
                        obj_add_hit(a->obj, b->obj, b->class);
                        obj_add_hit(b->obj, a->obj, a->class);
                        b->active = 0;
                    }
                    n++;            /* left over from the loop above */
                }
                if (gColliders->sweeps[i].up) {
                    if (b && b->active && a->maxX < b->minX) {
                        gColliders->sweeps[i].last3 = j;
                        go = 0;
                    }
                    j++;
                    if (j >= 20)
                        go = 0;
                } else {
                    if (b && b->active && a->minX > b->maxX) {
                        gColliders->sweeps[i].first3 = j;
                        go = 0;
                    }
                    j--;
                    if (j < 0)
                        go = 0;
                }
            }
            gColliders->sweeps[i].up = !gColliders->sweeps[i].up;
        }
    }
}

#endif
