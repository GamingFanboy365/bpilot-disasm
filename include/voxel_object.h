#ifndef VOXEL_OBJECT_H
#define VOXEL_OBJECT_H

#include "voxel_piece.h"

struct Object;
struct Player;
struct StartLights;
struct Waypoint;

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
    s16 yaw;                    /* the arrow sign: its height, and z is its yaw */
    s16 id;
};

/* Object.flags */
#define OBJ_PRIORITY 0xFF       /* of the sprites */
#define OBJ_HUD 0x100           /* position on the screen */
#define OBJ_KEEP 0x400
#define OBJ_DEAD 0x800

/* What the classes keep behind the common part */
struct NoteData {               /* 0x3F, 0x40: a red or blue note of the first duel */
    /* 50 */ s32 touched;
    /* 54 */ void (*update)(struct Object *obj);
    /* 58 */ struct Object *carrier;
    /* 5C */ struct Object *centre;
    /* 60 */ struct Object *marker;
};

struct MarkerData {             /* radar marker, and the centre, which has one */
    /* 50 */ struct Object *obj;
};

struct HoopData {
    /* 50 */ s32 touched;
    /* 54 */ struct Object *player;
    /* 58 */ struct Object *marker;
    /* 5C */ s32 state[2];      /* by player: 1 the next one, 2 done */
    /* 64 */ u8 number;
};

struct PageData {               /* Cheato page */
    /* 50 */ s32 floor;
    /* 54 */ s32 timer;
    /* 58 */ s32 touched;
    /* 5C */ void (*update)(struct Object *obj);
};

struct HoneycombData {
    /* 50 */ s32 touched;
    /* 54 */ s16 timer;
    /* 56 */ u8 there;
};

struct SparkleData {
    /* 50 */ s16 speed;
    /* 52 */ s16 gravity;
    /* 54 */ u8 timer;
};

struct ShadowData {
    /* 50 */ struct Object *obj;
    /* 54 */ s32 serial;
};

struct RockData {               /* flies up and falls back */
    /* 50 */ u8 unk50[0xC];
    /* 5C */ s16 speedX;
    /* 5E */ s16 speedY;
    /* 60 */ s16 speedZ;
    /* 62 */ s16 timer;
    /* 64 */ s16 startX;
    /* 66 */ s16 startY;
    /* 68 */ s16 startZ;
};

struct SnowflakeData {
    /* 50 */ s32 floor;
    /* 54 */ s32 speed;
};

/* The fire, ice and guided egg and the saucer share the first half */
struct EggData {                /* 9 fire egg, 0x11 ice egg */
    /* 50 */ s32 oldX;
    /* 54 */ s32 oldY;
    /* 58 */ s32 oldZ;
    /* 5C */ s32 speed;
    /* 60 */ s32 turn;
    /* 64 */ s32 pitch;         /* 0x4000 level */
    /* 68 */ s32 pitchSpeed;
    /* 6C */ s32 timer;         /* no longer looks for a plane at 0 */
    /* 70 */ struct Object *target;
    /* 74 */ struct Object *owner;
};

struct SaucerData {
    /* 50 */ s32 oldX;
    /* 54 */ s32 oldY;
    /* 58 */ s32 oldZ;
    /* 5C */ s32 speed;
    /* 60 */ s32 turn;
    /* 64 */ s32 pitch;
    /* 68 */ s32 pitchSpeed;
    /* 6C */ s32 gate;
    /* 70 */ struct Waypoint *waypoint;
    /* 74 */ u8 lost;
    /* 78 */ struct Object *target;
    /* 7C */ struct Object *owner;
};

struct GuidedEggData {
    /* 50 */ s32 oldX;
    /* 54 */ s32 oldY;
    /* 58 */ s32 oldZ;
    /* 5C */ s32 speed;
    /* 60 */ s32 turn;
    /* 64 */ s32 pitch;
    /* 68 */ s32 pitchSpeed;
    /* 6C */ struct Object *owner;
    /* 70 */ u8 guided;
    /* 72 */ s16 unk72;         /* only set, to 100 */
    /* 74 */ vu16 keys;
    /* 76 */ u8 invertY;
};

struct ExplosionData {
    /* 50 */ s32 oldX;
    /* 54 */ s32 oldY;
    /* 58 */ s32 oldZ;
    /* 5C */ s32 speed;
    /* 60 */ s32 pitch;
    /* 64 */ s32 drag;
    /* 68 */ s32 rise;          /* 8.8 factor */
};

struct BoulderData {
    /* 50 */ void (*state)(struct Object *obj);
    /* 54 */ s32 timer;
    /* 58 */ struct Object *owner;
    /* 5C */ s32 velocity[3];   /* x, height, z */
    /* 68 */ s32 gravity;
    /* 6C */ s32 oldX;
    /* 70 */ s32 oldY;
    /* 74 */ s32 oldZ;
};

struct IceMineData {
    /* 50 */ void (*state)(struct Object *obj);
    /* 54 */ s32 timer;
    /* 58 */ struct Object *owner;
};

struct FeathersData {
    /* 50 */ s32 timer;
    /* 54 */ struct Object *owner;
};

struct EggShieldData {
    /* 50 */ u8 strength;
    /* 54 */ s32 angle;
    /* 58 */ struct Object *owner;
};

struct TargetCursorData {
    /* 50 */ u32 angle;
    /* 54 */ s32 unk54;
    /* 58 */ s32 beep;
};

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
    /* 24 */ s16 viewMargin;    /* drawn up to this far outside the left and right edge of the view (obj_list_frustum_split) */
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
    union {
        void *data;
        struct Player *player;
        struct NoteData note;   /* also a jiggy */
        struct MarkerData marker;
        struct HoopData hoop;
        struct PageData page;
        struct HoneycombData honeycomb;
        struct SparkleData sparkle;
        struct ShadowData shadow;
        struct RockData rock;
        struct SnowflakeData snowflake;
        struct EggData egg;
        struct SaucerData saucer;
        struct GuidedEggData guided;
        struct ExplosionData explosion;
        struct BoulderData boulder;
        struct IceMineData mine;
        struct FeathersData feathers;
        struct EggShieldData shield;
        struct TargetCursorData cursor;
        struct StartLights *lights;
    } u;
};

/*
 * The same object as a type of its own. A member of a union may overlap
 * anything for the compiler, these may not: duel_hoop_update only matches so.
 */
struct PlayerObject {
    u8 base[0x50];
    struct Player *player;
};

struct HoopObject {
    u8 base[0x50];
    struct HoopData hoop;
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
