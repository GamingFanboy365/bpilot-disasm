#ifndef VOXEL_OBJECT_H
#define VOXEL_OBJECT_H

#include "types.h"

struct Object;

/* A sprite of an object or of a menu; an object can have several */
struct Piece {
    /* 00 */ s8 unk0;
    /* 01 */ s8 unk1;
    /* 02 */ u8 anim;
    /* 03 */ u8 unk3;
    /* 04 */ u16 frame;         /* 8.8 */
    /* 06 */ u16 unk6;
    /* 08 */ s16 scaleX;        /* 0x100: full size */
    /* 0A */ s16 scaleY;
    /* 0C */ s32 unkC;
    /* 10 */ s32 unk10;
    /* 14 */ s32 unk14;
    /* 18 */ s16 depth;
    /* 1A */ s16 sprite;
    /* 1C */ s32 unk1C;
    /* 20 */ s32 unk20;
    /* 24 */ s32 unk24;
    /* 28 */ s32 flip;
    /* 2C */ struct SpriteSlot *slot;
    /* 30 */ struct Piece *next;
};

struct Collider {
    /* 00 */ u8 active;
    /* 04 */ s32 x;
    /* 08 */ s32 y;
    /* 0C */ s32 z;
    /* 10 */ s32 radius;
    /* 14 */ s32 height;
    /* 18 */ s32 minX;
    /* 1C */ s32 maxX;
    /* 20 */ s32 minY;
    /* 24 */ s32 maxY;
    /* 28 */ s32 minZ;
    /* 2C */ s32 maxZ;
    /* 30 */ u32 class;         /* 1-4 */
    /* 34 */ struct Object *obj;
};

struct ObjCollider {
    /* 00 */ u8 used;
    /* 04 */ s32 offsetX;
    /* 08 */ s32 offsetY;
    /* 0C */ s32 offsetZ;
    /* 10 */ struct Collider box;
    /* 48 */ struct ObjCollider *next;
};

struct Hit {
    struct Object *obj;
    u32 class;                  /* of the other collider */
    struct Hit *next;
};

/* Ranges of the sorted lists that a collider of class 1 is tested against */
struct ColliderSweep {
    u8 up;
    u8 first4;
    u8 last4;
    u8 first3;
    u8 last3;
    u8 unk5[3];
};

struct Colliders {
    /* 000 */ struct ObjCollider pool[40];
    /* BE0 */ struct Collider *list1[8];
    /* C00 */ u8 count1;
    /* C04 */ struct ColliderSweep sweeps[8];
    /* C44 */ struct Collider *list2[8];
    /* C64 */ u8 count2;
    /* C68 */ struct Collider *list3[20];
    /* CB8 */ u8 count3;
    /* CBC */ struct Collider *list4[40];
    /* D5C */ u8 count4;
    /* D60 */ struct Hit hits[12];
    /* DF0 */ u8 hitCount;
};

struct ColliderShape {
    s32 x, y, z;
    s32 radius;
    s32 height;
    u32 class;
};

/* Record of an object in the layout of a course */
struct LayoutRecord {
    u16 flags;
    s16 type;
    s16 x;
    s16 y;
    s16 z;
    s16 unkA;
    s16 id;
};

/* Object.flags */
#define OBJ_PRIORITY 0xFF       /* of the sprites */
#define OBJ_HUD 0x100           /* position on the screen */
#define OBJ_KEEP 0x400
#define OBJ_DEAD 0x800

struct Object {
    /* 00 */ s32 x;             /* 24.8 */
    /* 04 */ s32 z;
    /* 08 */ s32 y;             /* height */
    /* 0C */ s32 viewX;
    /* 10 */ s32 viewZ;
    /* 14 */ s32 viewY;
    /* 18 */ s32 yaw;
    /* 1C */ u16 serial;
    /* 20 */ u32 flags;
    /* 24 */ s32 unk24;
    /* 28 */ struct Piece *pieces;
    /* 2C */ struct LayoutRecord *record;
    /* 30 */ struct Object *next;
    /* 34 */ struct Object *prev;
    /* 38 */ struct Object *drawNext;
    /* 3C */ s32 type;
    /* 40 */ u8 unk40;
    /* 44 */ struct ObjCollider *colliders;
    /* 48 */ struct Hit *hits;
    /* 4C */ u8 moved;          /* the colliders must follow */
    /* 50 */ void *data;
};

struct ObjClass {
    /* 00 */ s32 unk0;
    /* 04 */ s16 sprite;        /* -1: none */
    /* 08 */ s32 collider;      /* 0: none */
    /* 0C */ void (*init)(struct Object *obj);
    /* 10 */ void (*update)(struct Object *obj);
    /* 14 */ void (*free)(struct Object *obj);
    /* 18 */ u8 recordSize;
    /* 1A */ u16 size;
};

extern struct Object *gObjHudHead;
extern struct Object *gObjHudTail;
extern struct Object *gObjWorldHead;
extern struct Object *gObjWorldTail;
extern struct Object *gObjDrawList;
extern struct Object *gObjHiddenList;
extern s32 gObjSerial;
extern struct Colliders *gColliders;
extern const struct ObjClass gObjClasses[];
extern struct LayoutRecord *gObjLayoutRecord;

extern void obj_list_append(struct Object **head, struct Object **tail, struct Object *obj);
extern void obj_list_unlink(struct Object **head, struct Object **tail, struct Object *obj);
extern s32 obj_draw_list_remove(struct Object **head, struct Object *obj);
extern void obj_add_collider(struct Object *obj, s32 kind);
extern void obj_free_colliders(struct Object *obj);
extern void collider_register(struct Collider *c);
extern void collider_unregister(struct Collider *c);
extern s32 collider_overlap(struct Collider *a, struct Collider *b);
extern void obj_add_hit(struct Object *obj, struct Object *other, u32 class);
extern void colliders_update(void);
extern s32 obj_has_hit_class(struct Object *obj, u32 class);
extern struct Object *obj_create_core(s32 type, s32 memflags, u32 flags, s32 x, s32 y, s32 z);
extern struct Object *obj_create_hud(s32 type, s32 memflags, s32 x, s32 y);
extern struct Object *obj_create(s32 type, s32 memflags, s32 x, s32 y, s32 z);
extern void obj_update_world(void);
extern void obj_update_hud(void);
extern void obj_draw_world(void);
extern void obj_draw_hud(void);
extern void obj_kill(struct Object *obj);
extern void obj_destroy(struct Object *obj);
extern void obj_move_colliders(struct Object *obj);

#endif
