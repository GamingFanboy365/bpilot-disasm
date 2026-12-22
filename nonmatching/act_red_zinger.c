/* act_red_zinger (usa, 2276 bytes): NOT matching, only registers and the place of two loads differ.
   Tested with test/red_zinger.py: no difference from the ROM on random states.
   The scratch registers are one step out of turn from the second turn towards the victim on; reading
   obj->z into a variable before "flew past" puts them right, but moves that load.
   The ROM uses exactly one more reload register between the test of length (0x24a) and the first
   use of &obj->pitch (0x258), which leaves no trace in the code. */
/* The red zinger follows the racer in front of the one who fired it */
#include "racer.h"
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
    /* 14 */ s32 unk14[2];
    /* 1C */ s32 victimDistance;
    /* 20 */ s32 startNode;
    /* 24 */ s32 flySfx;
    /* 28 */ s32 sfx2;
    /* 2C */ s32 catchSfx;
    /* 30 */ s32 progress;
    /* 34 */ s32 buzzSfx;
    /* 38 */ s32 distance;
    /* 3C */ s32 id;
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
    /* 50 */ s32 lifetime;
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

extern u32 grid_span_mask_veneer(s32 lo, s32 hi, s32 areaMin, s32 areaSize);
extern s32 boss_take_hit(struct Object *obj, s32 attacker, s32 damage);

void red_zinger_buzz_reset(void)
{
    gRedZingerNextId = 0;
    gRedZingerBuzzOwner = -1;
}

s32 red_zinger_sfx_pitch_cb(struct Object *obj)
{
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, 0x10000);
}

s32 red_zinger_sfx_vol_cb(struct Object *obj)
{
    return (0x10000 - RED_ZINGER(obj)->distance) * 80 >> 16;
}

s32 red_zinger_sfx_cb2(struct Object *obj)
{
    s32 volume = RED_ZINGER(obj)->timer * 0x133 >> 8;

    if (volume > 180)
        volume = 180;
    else if (volume < 0)
        volume = -1;
    else if (volume == 0)
        volume = -1;
    return volume;
}

s32 red_zinger_sfx_vol2_cb(struct Object *obj)
{
    s32 volume = (0x800 - RED_ZINGER(obj)->victimDistance) * 80 >> 11;

    if (volume < 0)
        volume = 0;
    else if (volume > 127)
        volume = 127;
    return volume;
}

s32 red_zinger_sfx_pitch2_cb(struct Object *obj)
{
    s32 pitch = (0x800 - RED_ZINGER(obj)->victimDistance) << 15 >> 11;

    if (pitch < 0)
        pitch = 0;
    else if (pitch > 0x8000)
        pitch = 0x8000;
    return pitch + 0x8000;
}

/* It explodes; with other, a racer it has hit, the explosion moves with it */
void destroy_red_zinger(struct Object *obj, struct Object *other)
{
    u16 scale = gSprites[obj->sprite].scale;

    obj_destroy_sprite(obj);
    obj_setup_sprite(obj, 0x3C, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = scale;
    gamesfx_stop(&RED_ZINGER(obj)->flySfx);
    gamesfx_stop(&RED_ZINGER(obj)->sfx2);
    gamesfx_stop(&RED_ZINGER(obj)->catchSfx);
    if (RED_ZINGER(obj)->id == gRedZingerBuzzOwner) {
        gRedZingerBuzzOwner = -1;
        gamesfx_stop(&RED_ZINGER(obj)->buzzSfx);
    }
    if (other) {
        obj->speedX = other->speedX;
        obj->speedY = other->speedY;
        obj->speedZ = other->speedZ;
        if (RACER_INFO(other)->index == gLocalPlayerIndex && gGameSetup.phase == 7)
            gamesfx_play(0x9A, 127, 0x10000, 1, 10, 0);
        else
            gamesfx_play_at(obj->x, obj->y, obj->z, 0x9A, 127, 0x10000, 2, 10, 0);
    } else {
        gamesfx_play_at(obj->x, obj->y, obj->z, 0x9A, 127, 0x10000, 2, 10, 0);
    }
    if (RED_ZINGER(obj)->state != 2)
        obj_remove_vector_hit(obj);
    RED_ZINGER(obj)->state = 3;
}

/* The racer straightest ahead; more than 45 degrees away does not count */
#define FIND_TARGET() \
    best = 0xB50; \
    for (i = 0; i < gGameSetup.racerCount; i++) { \
        cos = (s16)cos_fx((s16)(ram_atan2(gRacerObjects[i]->x - obj->x, gRacerObjects[i]->z - obj->z) - obj->pitch)); \
        if (cos > best) { \
            best = cos; \
            target = i; \
        } \
    }

s32 weapon_fire_red_zinger(struct Object *obj)
{
    s32 best;
    s32 i;
    s32 cos;
    s32 target;
    s32 index = RACER_INFO(obj)->index;
    s32 place;
    s32 fired;
    struct Object *zinger;

    target = -1;
    fired = 0;

    if (obj->class == CLASS_PLAYER) {
        if (gGameSetup.mode == 6) {
            FIND_TARGET();
        } else {
            place = gGameSetup.currentPlace[index];
            if (place > 0) {
                FIND_TARGET();
            }
        }
        fired = 1;
    } else if (CLASS_COMPUTER == obj->class) {
        place = gGameSetup.currentPlace[index];
        if (place > 0) {
            FIND_TARGET();
            if (-1 != target)
                fired = 1;
        }
    } else if (CLASS_BATTLE_PLAYER == obj->class) {
        if (RACER_INFO(obj)->state == 1) {
            fired = 1;
            target = 1;
        } else if (RACER_INFO(obj)->state == 3) {
            fired = 1;
        }
    }
    if (fired) {
        zinger = obj_new(0x16);
        zinger->x = obj->x + SPEED(obj)->x * 2;
        zinger->y = obj->y;
        zinger->z = obj->z + SPEED(obj)->z * 2;
        zinger->pitch = obj->pitch;
        zinger->yaw = obj->yaw;
        RED_ZINGER(zinger)->owner = index;
        OBJ_TOUCHED(zinger) = obj;
        RED_ZINGER(zinger)->victim = target;
        RED_ZINGER(zinger)->speed = obj->forwardSpeed;
        obj_initialise(zinger, 0);
        if (target != -1) {
            RED_ZINGER(zinger)->state = 1;
            RED_ZINGER(zinger)->timer = 150;
        } else {
            RED_ZINGER(zinger)->state = 0;
            RED_ZINGER(zinger)->timer = 150;
        }
        RED_ZINGER(zinger)->maxSpeed = 0x708;
        RED_ZINGER(zinger)->accel = 10;
        if (gGameSetup.raceKind == 4) {
            RED_ZINGER(zinger)->maxSpeed = 0x825;
            RED_ZINGER(zinger)->accel = 14;
        } else if (gGameSetup.mode == 3) {
            RED_ZINGER(zinger)->maxSpeed = 0x62C;
            RED_ZINGER(zinger)->accel = 4;
        }
        if (index == gLocalPlayerIndex && gGameSetup.phase == 7)
            RED_ZINGER(zinger)->flySfx = gamesfx_play_cb(red_zinger_sfx_cb2, NULL, zinger, 0xC9, 180, 0x10000, 1, 10, 0);
        RED_ZINGER(zinger)->id = gRedZingerNextId++;
        if (gRedZingerNextId < 0)
            gRedZingerNextId = 0;
    }
    return fired;
}

void init_red_zinger(struct Object *obj)
{
    s32 speed;

    obj->flags = 1;
    obj_setup_sprite(obj, 0x33, SETUP_PALETTE | SETUP_ANIM | SETUP_SHADOW);
    gSprites[obj->sprite].scale = 0x18;
    spr_set_shadow_size(obj->sprite);
    RED_ZINGER(obj)->flySfx = -1;
    RED_ZINGER(obj)->sfx2 = -1;
    RED_ZINGER(obj)->catchSfx = -1;
    speed = RED_ZINGER(obj)->speed * 2;
    obj->speedX = speed * ((s16)sin_fx(obj->pitch) * (s16)cos_fx(obj->yaw) >> 12) >> 12;
    obj->speedY = -(speed * (s16)sin_fx(obj->yaw) >> 12);
    obj->speedZ = speed * ((s16)cos_fx(obj->pitch) * (s16)cos_fx(obj->yaw) >> 12) >> 12;
    obj_set_hitbox(obj, 0x500, 0, 0, 0x400);
    obj_add_vector_hit(obj);
}

void act_red_zinger(struct Object *obj)
{
    struct Object *victim;
    s32 step, dx, dy, dz, length, accel, change, x, y, z;

    if (RED_ZINGER(obj)->timer != 0) {
        RED_ZINGER(obj)->timer -= 2;
        if (RED_ZINGER(obj)->timer < 0)
            RED_ZINGER(obj)->timer = 0;
    }
    switch (RED_ZINGER(obj)->state) {
    case 0:
        if (RED_ZINGER(obj)->timer == 0) {
            destroy_red_zinger(obj, NULL);
        } else {
            s32 cosPitch, sinPitch, cosYaw, sinYaw;

            accel = RED_ZINGER(obj)->speed < RED_ZINGER(obj)->maxSpeed ? RED_ZINGER(obj)->accel : 0;
            step = RED_ZINGER(obj)->speed + RED_ZINGER(obj)->speed + accel * 2;
            RED_ZINGER(obj)->speed += accel * 2;
            sinPitch = (s16)sin_fx(obj->pitch);
            cosYaw = (s16)cos_fx(obj->yaw);
            obj->speedX = (sinPitch * cosYaw >> 12) * step >> 12;
            obj->speedY = -(step * (s16)sin_fx(obj->yaw) >> 12);
            obj->speedZ = ((s16)cos_fx(obj->pitch) * cosYaw >> 12) * step >> 12;
            obj->yaw -= angle_diff_iwram(obj->yaw, 0) >> 3;
            obj->yaw -= angle_diff_iwram(obj->yaw, 0) >> 3;
        }
        break;
    case 1: {
        s32 a, b;

        victim = gRacerObjects[RED_ZINGER(obj)->victim];
        dx = (victim->prevX - obj->prevX) >> 4;
        dy = (victim->prevY - obj->prevY) >> 4;
        dz = (victim->prevZ - obj->prevZ) >> 4;
        a = (dx * obj->speedX >> 8) + (dy * obj->speedY >> 8) + (dz * obj->speedZ >> 8);
        dx = (victim->x - obj->x) >> 4;
        dy = (victim->y - obj->y) >> 4;
        dz = (victim->z - obj->z) >> 4;
        b = (dx * obj->speedX >> 8) + (dy * obj->speedY >> 8) + (dz * obj->speedZ >> 8);
        if (a >= 0 && b <= 0) {
            /* flew past */
            RED_ZINGER(obj)->timer = 60;
            RED_ZINGER(obj)->state = 0;
        } else {
            s32 cosPitch, sinPitch, cosYaw, sinYaw;

            accel = RED_ZINGER(obj)->speed < RED_ZINGER(obj)->maxSpeed ? RED_ZINGER(obj)->accel : 0;
            step = RED_ZINGER(obj)->speed + RED_ZINGER(obj)->speed + accel * 2;
            RED_ZINGER(obj)->speed += accel * 2;
            dx = (victim->x - obj->x) >> 4;
            dy = (victim->y - obj->y) >> 4;
            dz = (victim->z - obj->z) >> 4;
            length = isqrt(dx * dx + dz * dz);
            RED_ZINGER(obj)->victimDistance = length;
            if (length < 0x800) {
                change = angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 2;
                obj->pitch -= change;
                change = angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 2;
                obj->pitch -= change;
                change = angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 2;
                obj->yaw -= change;
                change = angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 2;
                obj->yaw -= change;
                if (RACER_INFO(victim)->flags >> BIT_OF(RACER_BOOST_HOLDS) & 1) {
                    destroy_red_zinger(obj, NULL);
                } else if (RED_ZINGER(obj)->sfx2 == -1 && victim->class == CLASS_PLAYER && RACER_INFO(victim)->index == gLocalPlayerIndex) {
                    s32 pitch = red_zinger_sfx_pitch2_cb(obj);
                    s32 volume = red_zinger_sfx_vol2_cb(obj);

                    RED_ZINGER(obj)->sfx2 = gamesfx_play_cb(red_zinger_sfx_vol2_cb, red_zinger_sfx_pitch2_cb, obj, 0xCB,
                                                            volume, pitch, 1, 10, 0);
                }
            } else {
                change = angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
                obj->pitch -= change;
                change = angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
                obj->pitch -= change;
                change = angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 3;
                obj->yaw -= change;
                change = angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 3;
                obj->yaw -= change;
            }
            sinPitch = (s16)sin_fx(obj->pitch);
            cosYaw = (s16)cos_fx(obj->yaw);
            obj->speedX = (sinPitch * cosYaw >> 12) * step >> 12;
            obj->speedY = -(step * (s16)sin_fx(obj->yaw) >> 12);
            obj->speedZ = ((s16)cos_fx(obj->pitch) * cosYaw >> 12) * step >> 12;
        }
        break;
    }
    case 2:
        victim = gRacerObjects[RED_ZINGER(obj)->victim];
        if (!(RACER_INFO(victim)->flags & RACER_CAUGHT_RED) || RACER_INFO(victim)->flags >> BIT_OF(RACER_INVINCIBLE) & 1) {
#ifndef VERSION_PROTO /* there an invincible plane stays marked as caught */
            RACER_INFO(victim)->flags &= ~RACER_CAUGHT_RED;
#endif
            destroy_red_zinger(obj, victim);
            if (RACER_INFO(victim)->flags >> BIT_OF(RACER_LOOP_ESCAPE) & 1) {
                if (RED_ZINGER(obj)->timer < 15)
                    RACER_INFO(victim)->flags |= RACER_LOOP_REWARD;
            }
        } else if (RED_ZINGER(obj)->timer == 0) {
            s32 hit = 0;

            RACER_INFO(victim)->flags &= ~RACER_CAUGHT_RED;
            destroy_red_zinger(obj, victim);
            if (victim->class == CLASS_PLAYER)
                hit = player_hit_spin(victim, RED_ZINGER(obj)->owner, 0, 0);
            else if (victim->class == CLASS_COMPUTER)
                hit = comp_hit(victim, RED_ZINGER(obj)->owner, 0);
            else if (victim->class == CLASS_BATTLE_COMPUTER)
                hit = boss_take_hit(victim, RED_ZINGER(obj)->owner, 0);
            if (hit) {
                voice_hit_victim(gRacerObjects[RED_ZINGER(obj)->owner], victim);
                voice_hit_attacker(gRacerObjects[RED_ZINGER(obj)->owner], victim);
                if (gGameSetup.mode == 6)
                    racer_take_damage(victim, 0x1999);
            }
        } else {
            s32 cosPitch, sinPitch, cosYaw, sinYaw;

            cosPitch = (s16)cos_fx(victim->pitch);
            sinPitch = (s16)sin_fx(victim->pitch);
            cosYaw = (s16)cos_fx(victim->yaw);
            sinYaw = (s16)sin_fx(victim->yaw);
            dx = (cosYaw * sinPitch >> 12) * -800 >> 12;
            sinYaw = -sinYaw;

            dy = sinYaw * -800 >> 12;
            dz = (cosYaw * cosPitch >> 12) * -800 >> 12;
            x = obj->x;
            x -= victim->x + dx;
            y = obj->y;
            y -= victim->y + dy;
            z = obj->z;
            z -= victim->z + dz;
            SPEED(obj)->x = victim->speedX - (x >> 3);
            SPEED(obj)->y = victim->speedY - (y >> 3);
            SPEED(obj)->z = victim->speedZ - (z >> 3);
        }
        break;
    case 3: {
        s32 sprite = obj->sprite;

        gSprites[sprite].scale += 8;
        if (gAnims[gSprites[sprite].anim & 0x7FFF].flags & 1)
            obj_free(obj);
        break;
    }
    }
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
    spr_set_shadow_size(obj->sprite);
    if (RED_ZINGER(obj)->state == 0 || RED_ZINGER(obj)->state == 1) {
        if (gGameSetup.phase == 7 && RED_ZINGER(obj)->victim != gLocalPlayerIndex && RED_ZINGER(obj)->owner != gLocalPlayerIndex) {
            struct Object *player;

            RED_ZINGER(obj)->gridX = grid_span_mask_veneer(obj->x - 0x5000, obj->x + 0x5000, gAreaMinX, gAreaSizeX);
            RED_ZINGER(obj)->gridZ = grid_span_mask_veneer(obj->z - 0x5000, obj->z + 0x5000, gAreaMinZ, gAreaSizeZ);
            player = gRacerObjects[gLocalPlayerIndex];
            if (RED_ZINGER(obj)->gridX & player->gridX && RED_ZINGER(obj)->gridZ & player->gridZ) {
                dx = player->x - obj->x;
                dy = player->y - obj->y;
                dz = player->z - obj->z;
                step = (dx * dx + dy * dy + dz * dz) >> 12;
                RED_ZINGER(obj)->distance = step;
                if (step <= 0x10000 && gRedZingerBuzzOwner == -1) {
                    gRedZingerBuzzOwner = RED_ZINGER(obj)->id;
                    RED_ZINGER(obj)->buzzSfx = gamesfx_play_cb(red_zinger_sfx_vol_cb, red_zinger_sfx_pitch_cb, obj, 0xCB, 127, 0x10000, 2, 10, 0);
                } else if (step > 0x10000) {
                    if (RED_ZINGER(obj)->id == gRedZingerBuzzOwner) {
                        gRedZingerBuzzOwner = -1;
                        gamesfx_stop(&RED_ZINGER(obj)->buzzSfx);
                    }
                }
            } else {
                if (RED_ZINGER(obj)->id == gRedZingerBuzzOwner) {
                    gRedZingerBuzzOwner = -1;
                    gamesfx_stop(&RED_ZINGER(obj)->buzzSfx);
                }
            }
        } else if (RED_ZINGER(obj)->id == gRedZingerBuzzOwner) {
            gRedZingerBuzzOwner = -1;
            gamesfx_stop(&RED_ZINGER(obj)->buzzSfx);
        }
        if (gGameSetup.mode == 3 && obj->y <= 0)
            destroy_red_zinger(obj, NULL);
    }
    if (RED_ZINGER(obj)->state != 2 && RED_ZINGER(obj)->state != 3) {
        struct Particle *particle;
        s32 vx, vy, vz;

        vx = obj->speedX >> 2;
        vy = obj->speedY >> 2;
        vz = obj->speedZ >> 2;
        particle = particle_new_reserved();
        if (particle != NULL) {
            particle->x = obj->x;
            particle->y = obj->y;
            particle->z = obj->z;
            particle->vx = ((s32)rng_a_u16() >> 9) + vx;
            particle->vy = ((s32)rng_a_u16() >> 9) + vy;
            particle->vz = ((s32)rng_a_u16() >> 9) + vz;
            particle->life = 10;
            particle->flags = 0x513;
        }
        particle = particle_new_reserved();
        if (particle != NULL) {
            particle->x = obj->x + vx;
            particle->y = obj->y + vy;
            particle->z = obj->z + vz;
            particle->vx = ((s32)rng_a_u16() >> 9) + vx;
            particle->vy = ((s32)rng_a_u16() >> 9) + vy;
            particle->vz = ((s32)rng_a_u16() >> 9) + vz;
            particle->life = 10;
            particle->flags = 0x513;
        }
    }
}

void react_red_zinger(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER) {
        if (RACER_INFO(other)->flags & RACER_LOOP_ESCAPE) {
            destroy_red_zinger(obj, other);
            if (player_hit_spin(other, RED_ZINGER(obj)->owner, 0, 0)) {
                voice_hit_victim(gRacerObjects[RED_ZINGER(obj)->owner], other);
                voice_hit_attacker(gRacerObjects[RED_ZINGER(obj)->owner], other);
            }
        } else if (RACER_INFO(other)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_CAUGHT | RACER_BEATEN)) {
            destroy_red_zinger(obj, other);
        } else {
            RED_ZINGER(obj)->state = 2;
            RED_ZINGER(obj)->victim = RACER_INFO(other)->index;
            RED_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= RACER_CAUGHT_RED;
            gamesfx_stop(&RED_ZINGER(obj)->flySfx);
            gamesfx_stop(&RED_ZINGER(obj)->sfx2);
            if (RED_ZINGER(obj)->id == gRedZingerBuzzOwner) {
                gRedZingerBuzzOwner = -1;
                gamesfx_stop(&RED_ZINGER(obj)->buzzSfx);
            }
            if (RACER_INFO(other)->index == gLocalPlayerIndex)
                RED_ZINGER(obj)->catchSfx = gamesfx_play(0xCA, 180, 0x10000, 1, 10, 0);
        }
    } else if (other->class == CLASS_COMPUTER) {
        if (RACER_INFO(other)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_CAUGHT | RACER_BEATEN)) {
            destroy_red_zinger(obj, other);
        } else {
            RED_ZINGER(obj)->state = 2;
            RED_ZINGER(obj)->victim = RACER_INFO(other)->index;
            RED_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= RACER_CAUGHT_RED;
            gamesfx_stop(&RED_ZINGER(obj)->flySfx);
            if (RED_ZINGER(obj)->id == gRedZingerBuzzOwner) {
                gRedZingerBuzzOwner = -1;
                gamesfx_stop(&RED_ZINGER(obj)->buzzSfx);
            }
        }
    } else if (other->class == CLASS_BATTLE_COMPUTER) {
        destroy_red_zinger(obj, other);
    } else if (other->class != 0x16 || RED_ZINGER(other)->owner != RED_ZINGER(obj)->owner) {
        destroy_red_zinger(obj, NULL);
    }
}
