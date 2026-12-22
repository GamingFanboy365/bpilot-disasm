#ifndef WEAPON_H
#define WEAPON_H

/* Items of the racers and the objects they fire */
#include "types.h"
#include "object.h"
#include "gamesfx.h"

/* No side effects: the compiler may move and merge the calls */
extern s32 sin_fx(s32 angle) __attribute__((long_call, const));
extern s32 cos_fx(s32 angle) __attribute__((long_call, const));

extern s16 ram_atan2(s32 x, s32 y) __attribute__((long_call, const));

/* Position and speed of an object as a vector. With the plain fields the compiler sees that a store to
   another object cannot change them, and loads them earlier than the ROM does. */
struct Vec {
    s32 x;
    s32 y;
    s32 z;
};
#define POS(obj) ((struct Vec *)&(obj)->x)
#define PREV(obj) ((struct Vec *)&(obj)->prevX)
#define SPEED(obj) ((struct Vec *)&(obj)->speedX)

/* RacerItems.item */
#define ITEM_NONE 0
#define ITEM_YELLOW_ZINGER 1
#define ITEM_YELLOW_ZINGERS 2   /* three: 2, 9, 1 */
#define ITEM_RED_ZINGER 3
#define ITEM_RED_ZINGERS 4      /* three: 4, 10, 3 */
#define ITEM_TURBO 5
#define ITEM_INVINCIBLE 6
#define ITEM_LIGHTNING 7
#define ITEM_BLUE_ZINGER 8
#define ITEM_YELLOW_ZINGERS_2 9
#define ITEM_RED_ZINGERS_2 10
#define ITEM_BOSS_SHOT 11
#define ITEM_KINDS 9            /* what a balloon can give */

/* RacerItems.flags */
#define ITEMF_CHANGED 1         /* the icon has to be drawn */
#define ITEMF_USE 2             /* the item button */
#define ITEMF_USED 4            /* until the timer has run down */
#define ITEMF_SPINNING 8

/* Object.data of a racer: what the weapons need of it */
struct RacerItems {
    /* 00 */ u32 flags;
    /* 04 */ s32 index;
    /* 08 */ s32 state;
    /* 0C */ u8 unkC[0x4C];
    /* 58 */ s16 heading;
    /* 5A */ s16 keyTime;
    /* 5C */ s16 useTimer;
    /* 5E */ u8 unk5E[4];
    /* 62 */ s16 pellets;
    /* 64 */ u8 unk64[6];
    /* 6A */ u16 item;
    /* 6C */ u8 unk6C[0x34];
};
#define RACER_ITEMS(obj) ((struct RacerItems *)(obj)->data)

/* Object.data of a boss shot */
struct BossShot {
    /* 00 */ s32 kind;          /* by character */
    /* 04 */ s32 state;         /* 0 grows at the nose of the plane, 1 flies, 2 explodes */
    /* 08 */ s32 safeTimer;     /* cannot hit its own plane */
    /* 0C */ s32 racer;
    /* 10 */ s32 angle;
    /* 14 */ s32 x;             /* centre of the wobbling path */
    /* 18 */ s32 y;
    /* 1C */ s32 z;
    /* 20 */ s32 radius[3];
    /* 2C */ s32 frequency[3];
    /* 38 */ s32 wobble;        /* up to 0x100 */
    /* 3C */ s32 lifetime;
    /* 40 */ s32 id;
    /* 44 */ u32 gridX;
    /* 48 */ u32 gridZ;
    /* 4C */ s32 sfx;           /* handle */
    /* 50 */ u32 distance;      /* square of the distance to the local player */
    /* 54 */ s32 speedX;
    /* 58 */ s32 speedZ;
    /* 5C */ s32 cos;
    /* 60 */ s32 sin;
    /* 64 */ s32 pitchTimer;
};
#define BOSS_SHOT(obj) ((struct BossShot *)(obj)->data)

/* Object.data of a red zinger */
struct RedZinger {
    /* 00 */ s32 state;         /* 0 no target, 1 follows one, 2 has caught someone, 3 explodes */
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;         /* racer who fired it */
    /* 0C */ s32 victim;
    /* 10 */ s32 speed;
    /* 14 */ s32 maxSpeed;
    /* 18 */ s32 accel;
    /* 1C */ s32 victimDistance;         /* 0x800: silent */
    /* 20 */ s32 flySfx;        /* handles */
    /* 24 */ s32 sfx2;
    /* 28 */ s32 catchSfx;
    /* 2C */ s32 buzzSfx;
    /* 30 */ s32 distance;      /* 0x10000: silent */
    /* 34 */ s32 id;
    /* 38 */ u32 gridX;
    /* 3C */ u32 gridZ;
};
#define RED_ZINGER(obj) ((struct RedZinger *)(obj)->data)

/* Object.data of a blue zinger */
struct BlueZinger {
    /* 00 */ s32 state;         /* 4 explodes */
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 victim;
    /* 10 */ s32 speed;
    /* 14 */ s32 maxSpeed;
    /* 18 */ s32 accel;
    /* 1C */ s32 victimDistance;
    /* 20 */ s32 startNode;     /* track node of the racer who fired it */
    /* 24 */ s32 flySfx;
    /* 28 */ s32 sfx2;
    /* 2C */ s32 catchSfx;
    /* 30 */ s32 progress;      /* track nodes passed, as of a racer: to know when it is near the leader */
    /* 34 */ s32 buzzSfx;
    /* 38 */ s32 distance;
    /* 3C */ s32 id;
    /* 40 */ u32 gridX;
    /* 44 */ u32 gridZ;
    /* 48 */ s32 pathX[4];      /* the last four nodes of the track, a ring */
    /* 58 */ s32 pathZ[4];
    /* 68 */ s32 node;
    /* 6C */ s32 pathTime;      /* 0..0xFFF between two nodes */
    /* 70 */ s32 pathFirst;
    /* 74 */ s32 pathSpeed;
};
#define BLUE_ZINGER(obj) ((struct BlueZinger *)(obj)->data)

/* Object.data of a yellow zinger */
struct YellowZinger {
    /* 00 */ s32 state;         /* 2 explodes */
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 angle;
    /* 10 */ s32 x;             /* centre of the wobbling path */
    /* 14 */ s32 y;
    /* 18 */ s32 z;
    /* 1C */ s32 radius[3];
    /* 28 */ s32 frequency[3];
    /* 34 */ s32 wobble;
    /* 38 */ s32 buzzSfx;
    /* 3C */ s32 distance;
    /* 40 */ s32 id;
    /* 44 */ u32 gridX;
    /* 48 */ u32 gridZ;
    /* 4C */ s32 hits;          /* pellets it still takes */
    /* 50 */ s32 lifetime;      /* boss race: 60, else 0 for ever */
};
#define YELLOW_ZINGER(obj) ((struct YellowZinger *)(obj)->data)

extern s32 gRedZingerNextId;
extern s32 gRedZingerBuzzOwner;     /* id of the zinger heard, -1 none */
extern s32 gBlueZingerNextId;
extern s32 gBlueZingerBuzzOwner;
extern struct Object *gYellowZingers[10];   /* oldest first */
extern s32 gYellowZingerCount;
extern s32 gYellowZingerNextId;

/* Chances of the items in percent, [item * 8 + item level of the racer] */
typedef s32 ItemOdds[ITEM_KINDS * 8];

extern const s32 *gItemOdds;
extern const s32 *gBossItemOdds;

extern s32 racer_item_level(struct Object *obj);
extern u32 rng_a_u16(void);
extern u32 rng_b_u16(void);
extern s32 rng_b_range(s32 lo, s32 hi);

extern s32 gBossShotNextId;
extern s32 gBossShotSfxOwner;
extern s32 gBossShotCount;
extern const s32 gBossWeaponSprites[8];
extern const s32 gBossWeaponSprites2[8];
extern s32 gBossShotSpeed[8 * 3];     /* not const: that decides the order of the loads */
extern s32 gBossShotGrowth[8][2];     /* the scale of the grown shot, and the growth per frame / 4 */
extern const s32 gBossShotPitch[8];
extern const s32 gBossShotVolume[8];
extern s32 gBossShotSounds[8];        /* not const either */
extern const s32 gBossShotRadius[8];
extern const s32 gBossShotHitVolume[8];
extern const s32 gBossShotHitPitch[8];
extern const s32 gBossShotHitSounds[8];

void destroy_red_zinger(struct Object *obj, struct Object *other);
void destroy_blue_zinger(struct Object *obj, struct Object *other);
void destroy_yellow_zinger(struct Object *obj, struct Object *other);
void yellow_zinger_reset(void);
void red_zinger_buzz_reset(void);
void blue_zinger_buzz_reset(void);
void bossweapon_reset(void);

s32 weapon_launch(struct Object *obj);
s32 weapon_fire_red_zinger(struct Object *obj);
void weapon_fire_yellow_zinger(struct Object *obj);
s32 weapon_fire_blue_zinger(struct Object *obj);
void weapon_cast_lightning(struct Object *obj);
void weapon_use_turbo(struct Object *obj);
void weaponboss_fire(struct Object *obj);
void bossweapon_explode(struct Object *obj, struct Object *other);
s32 bossweapon_sfx_pitch_cb(struct Object *obj);
s32 bossweapon_sfx_vol_cb(struct Object *obj);
void player_boss_start_invincible(struct Object *obj);
void racer_start_invincible(struct Object *obj);
void comp_start_invincible(struct Object *obj);

#endif
