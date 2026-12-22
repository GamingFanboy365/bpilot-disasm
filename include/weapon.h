#ifndef WEAPON_H
#define WEAPON_H

/* Items of the racers and the objects they fire */
#include "types.h"
#include "object.h"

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
    /* 08 */ u8 unk8[0x54];
    /* 5C */ s16 useTimer;
    /* 5E */ u8 unk5E[4];
    /* 62 */ s16 pellets;
    /* 64 */ u8 unk64[6];
    /* 6A */ u16 item;
    /* 6C */ u8 unk6C[0x34];
};
#define RACER_ITEMS(obj) ((struct RacerItems *)(obj)->data)

/* Chances of the items in percent, [item * 8 + item level of the racer] */
typedef s32 ItemOdds[ITEM_KINDS * 8];

extern const s32 *gItemOdds;
extern const s32 *gBossItemOdds;

extern s32 racer_item_level(struct Object *obj);
extern u32 rng_a_u16(void);
extern u32 rng_b_u16(void);
extern s32 rng_b_range(s32 lo, s32 hi);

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
void player_boss_start_invincible(struct Object *obj);
void racer_start_invincible(struct Object *obj);
void comp_start_invincible(struct Object *obj);

#endif
