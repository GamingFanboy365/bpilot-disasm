#ifndef OBJECT_H
#define OBJECT_H

/* Objects of a race: planes, items, level objects and the pieces of the display */
#include "types.h"

/* functions in IWRAM are too far away for a normal call */
#ifndef IWRAM_CODE    /* src/iwram_*.c define it empty: their calls are near */
#define IWRAM_CODE __attribute__((long_call))
#endif

#define NO_SPRITE 0xFF

struct Object;

/* 16 bytes, one per object of a level */
struct LevelObject {
    s32 x;
    s32 y;
    s32 z;
    const u8 *info;             /* class number, then the settings of the class */
};

struct ObjClass {
    void (*init)(struct Object *obj);
    void (*act)(struct Object *obj);
    void (*react)(struct Object *obj, struct Object *other);
    void (*free)(struct Object *obj);
};

/* Object.flags, numbers of the bits */
#define OBJ_PROCESS 3           /* on gObjProcessList */
#define OBJ_DRAW 4              /* on a draw list */
#define OBJ_SPRITE 5            /* has a sprite */
#define OBJ_HIT 6               /* on one of the two hit lists */
#define OBJ_REACT 7             /* class has a react function */
#define OBJ_STATIC_HIT 8        /* on gObjStaticHitList */
#define OBJ_VECTOR_HIT 9        /* on gObjVectorHitList */
#define OBJ_HIT_SPHERE 10       /* hitbox reaches as far up as to the sides */
#define OBJ_HIT_COLUMN 11       /* hitbox starts at y and is .height high */
#define OBJ_SCREEN 12           /* position is on the screen, drawn from gObjDrawList */
#define OBJ_DELETED 14          /* on gObjDeleteList */

struct Object {
    /* 00 */ u16 flags;
    /* 02 */ u8 class;
    /* 03 */ u8 priority;
    /* 04 */ struct Object *next;
    /* 08 */ struct Object *prev;
    /* 0C */ struct Object *drawNext;
    /* 10 */ struct Object *drawPrev;
    /* 14 */ struct Object *staticNext;
    /* 18 */ struct Object *staticPrev;
    /* 1C */ struct Object *vectorNext;
    /* 20 */ struct Object *vectorPrev;
    /* 24 */ s32 x;             /* 24.8 */
    /* 28 */ s32 y;
    /* 2C */ s32 z;
    /* 30 */ s32 prevX;
    /* 34 */ s32 prevY;
    /* 38 */ s32 prevZ;
    /* 3C */ s32 speedX;
    /* 40 */ s32 speedY;
    /* 44 */ s32 speedZ;
    /* 48 */ s32 sideSpeed;     /* seen from the plane */
    /* 4C */ s32 verticalSpeed;
    /* 50 */ s32 forwardSpeed;
    /* 54 */ s16 yaw;
    /* 56 */ s16 pitch;
    /* 58 */ s16 roll;
    /* 5A */ u16 sprite;        /* index into gSprites, first of a chain */
    /* 5C */ u16 radius;
    /* 5E */ u16 height;
    /* 60 */ u16 unk60;         /* third size of obj_set_hitbox, always 0; nothing reads it */
    /* 62 */ u16 unk62;
    /* 64 */ u32 gridX;         /* bits of the grid columns touched */
    /* 68 */ u32 gridZ;
    /* 6C */ s32 minX;
    /* 70 */ s32 maxX;
    /* 74 */ s32 minY;
    /* 78 */ s32 maxY;
    /* 7C */ s32 minZ;
    /* 80 */ s32 maxZ;
    /* 84 */ s32 startX;        /* where this step began, for the hit test */
    /* 88 */ s32 startY;
    /* 8C */ s32 startZ;
    /* 90 */ s32 touched;       /* object it touched last (a shot: who fired it), no hit test with it */
    /* 94 */ s32 bob;           /* two s16, the second is added to y */
    /* 98 */ s32 unk98;
    /* 9C */ const struct LevelObject *level;
    /* A0 */ void *data;        /* 0xA0 bytes, layout by class */
};

/* Sprite.flags */
#define SPRITE_SHADOW 7

/* obj_setup_sprite */
#define SETUP_PALETTE 0x01
#define SETUP_ANIM 0x02
#define SETUP_SHADOW 0x10
#define SETUP_OWN_ANIM 0x20     /* not shared with other objects */

struct Sprite {
    /* 00 */ s16 x;
    /* 02 */ s16 y;
    /* 04 */ u16 z;
    /* 06 */ u16 flags;         /* bit 7: shadow */
    /* 08 */ s16 anim;          /* index into gAnims, bit 15 set while playing; or a frame */
    /* 0A */ u16 scale;
    /* 0C */ u16 scaleY;
    /* 0E */ u16 unkE;
    /* 10 */ const u16 *palette;
    /* 14 */ const u8 *gfx;
};

struct SpriteInfo {
    const void *gfx;
    const u16 *palette;
    const u8 *anim;
    s32 type;
};

struct Anim {
    /* 00 */ const u8 *script;
    /* 04 */ s32 owner;           /* address of the object or of the script */
    /* 08 */ s32 frame;
    /* 0C */ s32 timer;
    /* 10 */ s32 pos;
    /* 14 */ s32 delay;
    /* 18 */ s32 flags;
    /* 1C */ s32 users;
};

struct GameSetup {
    /* 000 */ s16 mode;
    /* 002 */ s16 variant;     /* of the course: 0 normal, 1 reversed, 2 demo-like, 3 and 4 too */
    /* 004 */ s16 character[8];
    /* 014 */ s16 raceKind;    /* 0-5, set by race_start: row of gCompSpeedByClass, 4 makes the zingers faster */
#ifdef VERSION_PROTO
    u8 unk16[0x24];
    s8 startPlace[8];           /* 0x3A: racer of each starting place */
    u8 unk42[2];
    s32 spread[8];              /* of a computer racer, by character */
    u8 unk64[0x1C];
#else
    /* 016 */ s8 startPlace[8]; /* starting place of each racer */
#endif
    /* 01E */ u16 course;       /* from here on 0x64 more in the prototype */
    /* 020 */ s16 level;
    /* 022 */ s16 racerCount;
    /* 024 */ s32 phase;
    /* 028 */ u8 lap[8];       /* of each racer, from 1 */
    /* 030 */ u8 currentPlace[8];   /* of each racer, 0 leads */
    /* 038 */ u8 place[8];     /* at the end of the race */
    /* 040 */ struct {
        u8 finished : 8;        /* racers in the goal */
        u8 order[3];            /* who is first, second... now; goes on behind this array */
    } ranking;
    /* 044 */ s32 unk44[2];
    /* 04C */ struct {
        s32 battleTime;         /* battle: the clock when it was last still in */
        s32 lapMarks[9];
    } racer[8];
#ifdef VERSION_PROTO
    s32 unk1F0;
#endif
    /* 18C */ s32 clock;
    /* 190 */ s32 coins;          /* silver coins taken; bit 5: the counter is out of date */
    /* 194 */ s32 letters;       /* KONG letters taken, a bit each */
#ifdef VERSION_PROTO
    s32 unk200;
#endif
    /* 198 */ u16 raceRecord;  /* best times of the course */
    /* 19A */ u16 lapRecord;
    /* 19C */ s32 unk19C;
    /* 1A0 */ u8 raceNumber;    /* "RACE n/m" */
    /* 1A1 */ u8 raceCount;
};

/* Object.data of the camera */
struct CameraData {
    s32 swing;                  /* angle beside the plane, camera_chase */
    s32 mode;
    s32 flags;                  /* 1: camera_chase follows at once when the flight is over */
    s32 checkpoint;
};

/* Object.class of a plane in the air */
#define CLASS_PLAYER 1
#define CLASS_COMPUTER 2
#define CLASS_BATTLE_PLAYER 0x32
#define CLASS_BATTLE_COMPUTER 0x35

/* Settings of the race, from the front end */
enum RaceMode {
    RACE_MODE_KEEP,             /* as set before */
    RACE_MODE_1, RACE_MODE_2, RACE_MODE_3, RACE_MODE_4, RACE_MODE_5, RACE_MODE_6
};

struct RaceParams {
    /* 00 */ s32 course;
    /* 04 */ s32 racerCount;
    /* 08 */ s32 character[8];
    /* 28 */ s32 startPlace[8];
    /* 48 */ s32 unk48[2];
    /* 50 */ enum RaceMode mode;
};

/* The type u16 is inferred: it leaves no trace in the code, but the order of the stack slots of act_player_boss needs it.
 * Where a function matches only with a direct test of the flag, that is written there. */
static inline u16 bit_get(u32 flags, s32 bit)
{
    return (flags >> bit) & 1;
}

extern const struct ObjClass gObjClassTable[64];
extern const struct SpriteInfo gSpriteTable[];
extern struct Sprite gSprites[256];
extern u8 gSpriteNext[256];
extern struct Anim gAnims[128];
extern struct GameSetup gGameSetup;
extern struct Object *gCamera;
extern struct Object *gRacerObjects[8];
extern struct RaceParams gRaceParams;
extern s32 gLocalPlayerIndex;
extern s32 gRacePlayerCount;
extern u32 gFrameCount;

extern struct Object *gObjProcessList;
extern struct Object *gObjDrawList;
extern struct Object *gObjDrawList2;
extern struct Object *gObjStaticHitList;
extern struct Object *gObjVectorHitList;

struct Object *obj_find_class(s32 class);
struct Object *obj_find_next_class(s32 class, struct Object *obj);
void obj_add_process(struct Object *obj, s32 priority);
void obj_remove_process(struct Object *obj);
void obj_add_draw(struct Object *obj);
void obj_remove_draw(struct Object *obj);
void obj_add_static_hit(struct Object *obj);
void obj_add_vector_hit(struct Object *obj);
void obj_remove_static_hit(struct Object *obj);
void obj_remove_vector_hit(struct Object *obj);
struct Object *obj_new(s32 class);
void obj_free(struct Object *obj);
void obj_setup_sprite(struct Object *obj, s32 sprite, u16 flags);
void obj_destroy_sprite(struct Object *obj);
void obj_initialise(struct Object *obj, s32 priority);
void obj_set_hitbox(struct Object *obj, s32 radius, s32 a, s32 b, u16 flags);
void obj_project_to_screen(struct Object *obj);
void spr_set_shadow_size(s32 sprite);
void spr_release_anim(s32 sprite);
void anim_get(s32 sprite, s32 owner, const u8 *script);
void spr_hide_shadow(s32 sprite);
extern void obj_check_hits(void) IWRAM_CODE;
extern void obj_update_sweep_box(struct Object *obj) IWRAM_CODE;

s32 spr_get_info(s32 count);
void spr_free_chain(s32 sprite);

/* no side effects: the compiler may move the calls */
#ifndef MATH_CODE
#define MATH_CODE __attribute__((long_call, const))
#endif
extern s32 sin_fx(s32 angle) MATH_CODE;
extern s32 cos_fx(s32 angle) MATH_CODE;

#endif
