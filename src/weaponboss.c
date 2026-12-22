/* Boss races: the items, and the shots of the bosses */
#include "weapon.h"

extern const ItemOdds gBossItemOddsA, gBossItemOddsB, gBossItemOddsC, gBossItemOddsD;

/* The first words of gCharInfo's entries, up to the kind of boss shot */
struct BossInfo {
    u8 unk0[0x68];
    s32 shotKind;
};
extern const struct BossInfo *char_info(s32 character);

/* By the character of the opponent */
void weaponbossInit(void)
{
    s32 character;

    gBossItemOdds = NULL;
    character = gGameSetup.character[1];
    if (character == 0 || character == 4)
        gBossItemOdds = gBossItemOddsA;
    else if (character == 2 || character == 3)
        gBossItemOdds = gBossItemOddsB;
    else if (character == 6 || character == 8)
        gBossItemOdds = gBossItemOddsC;
    else if (character == 7 || character == 5)
        gBossItemOdds = gBossItemOddsD;
    yellow_zinger_reset();
    red_zinger_buzz_reset();
    bossweapon_reset();
}

s32 weaponboss_icon_random(struct Object *obj)
{
    s32 level = racer_item_level(obj);
    s32 item;

    do {
        item = rng_b_range(0, ITEM_KINDS);
    } while (gBossItemOdds[item * 8 + level] == 0 || item == -1);
    return item;
}

/* 1 when something was fired */
s32 weaponbossManager(struct Object *obj)
{
    s32 used = 0;

    if (RACER_ITEMS(obj)->item && RACER_ITEMS(obj)->flags & ITEMF_USE && !(RACER_ITEMS(obj)->flags & 0x0400019C)) {
        switch (RACER_ITEMS(obj)->item) {
        case ITEM_YELLOW_ZINGER:
            used = 1;
            weapon_fire_yellow_zinger(obj);
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_YELLOW_ZINGERS:
            weapon_fire_yellow_zinger(obj);
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_YELLOW_ZINGERS_2;
            break;
        case ITEM_RED_ZINGER:
            if (weapon_fire_red_zinger(obj))
                goto fired;
            goto done;
            break;
        case ITEM_RED_ZINGERS:
            if (!weapon_fire_red_zinger(obj))
                goto done;
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_RED_ZINGERS_2;
            break;
        case ITEM_TURBO:
            weapon_use_turbo(obj);
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_INVINCIBLE:
            if (obj->class == CLASS_BATTLE_PLAYER)
                player_boss_start_invincible(obj);
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_LIGHTNING:
            if (obj->class == CLASS_BATTLE_PLAYER)
                weapon_cast_lightning(obj);
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_YELLOW_ZINGERS_2:
            weapon_fire_yellow_zinger(obj);
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_YELLOW_ZINGER;
            break;
        case ITEM_RED_ZINGERS_2:
            if (!weapon_fire_red_zinger(obj))
                goto done;
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_RED_ZINGER;
            break;
        case ITEM_BOSS_SHOT:
            weaponboss_fire(obj);
fired:
            used = 1;
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        default:
            goto done;
        }
        RACER_ITEMS(obj)->flags |= ITEMF_CHANGED | ITEMF_USED;
        RACER_ITEMS(obj)->useTimer = 15;
    } else if (!RACER_ITEMS(obj)->item && RACER_ITEMS(obj)->flags & ITEMF_USE && !(RACER_ITEMS(obj)->flags & 0x0400219C)
               && RACER_ITEMS(obj)->pellets > 0) {
        if (weapon_launch(obj)) {
            RACER_ITEMS(obj)->flags |= ITEMF_USED;
            RACER_ITEMS(obj)->pellets--;
            RACER_ITEMS(obj)->useTimer = 10;
            used = 1;
        }
    } else if (RACER_ITEMS(obj)->useTimer) {
        RACER_ITEMS(obj)->useTimer -= 2;
        if (RACER_ITEMS(obj)->useTimer <= 0) {
            RACER_ITEMS(obj)->useTimer = 0;
            RACER_ITEMS(obj)->flags &= ~ITEMF_USED;
        }
    }
done:
    RACER_ITEMS(obj)->flags &= ~ITEMF_USE;
    return used;
}

extern u32 grid_span_mask(s32 lo, s32 hi, s32 areaMin, s32 areaSize) IWRAM_CODE;

u32 grid_span_mask_veneer(s32 lo, s32 hi, s32 areaMin, s32 areaSize)
{
    return grid_span_mask(lo, hi, areaMin, areaSize);
}

void bossweapon_reset(void)
{
    gBossShotNextId = 0;
    gBossShotSfxOwner = -1;
    gBossShotCount = 0;
}

void weaponboss_fire(struct Object *obj)
{
    struct Object *shot;
    const struct BossInfo *info;
    struct BossShot *data;
    s32 x, y, z, dx, dz, sin, cos, angle, column, speed;

    if (gBossShotCount >= 20)
        return;
    shot = obj_new(0x38);
    if (!shot)
        return;
    angle = obj->pitch;
    cos = (s16)cos_fx(angle);
    sin = (s16)sin_fx(angle);
    dx = 1000 * sin >> 12;
    dz = 1000 * cos >> 12;
    x = POS(obj)->x - dx;
    y = POS(obj)->y;
    z = POS(obj)->z - dz;
    shot->x = x;
    shot->y = y;
    shot->z = z;
    info = char_info(gGameSetup.character[RACER_ITEMS(obj)->index]);
    BOSS_SHOT(shot)->kind = info->shotKind;
    obj_initialise(shot, 0);
    *(struct Object **)&shot->touched = obj;
    BOSS_SHOT(shot)->racer = RACER_ITEMS(obj)->index;
    column = -1;
    switch (gGameSetup.raceKind) {
    case 0:
        column = 0;
        break;
    case 1:
        column = 1;
        break;
    }
    speed = gBossShotSpeed[info->shotKind * 3 + column] * 2;
    data = BOSS_SHOT(shot);
    data->speedX = speed * (s16)sin_fx(RACER_ITEMS(obj)->heading) >> 12;
    data->speedZ = speed * (s16)cos_fx(RACER_ITEMS(obj)->heading) >> 12;
    data->cos = (s16)cos_fx(RACER_ITEMS(obj)->heading);
    data->sin = -(s16)sin_fx(RACER_ITEMS(obj)->heading);
    gBossShotCount++;
}

s32 bossweapon_sfx_pitch_cb(struct Object *obj)
{
    s32 kind;

    if (BOSS_SHOT(obj)->kind == 2 || BOSS_SHOT(obj)->kind == 4 || BOSS_SHOT(obj)->kind == 1)
        return gBossShotPitch[BOSS_SHOT(obj)->kind];
    if (BOSS_SHOT(obj)->kind == 6) {
        if (BOSS_SHOT(obj)->pitchTimer < 64) {
            BOSS_SHOT(obj)->pitchTimer += 2;
            if (BOSS_SHOT(obj)->pitchTimer > 64)
                BOSS_SHOT(obj)->pitchTimer = 64;
        }
        kind = BOSS_SHOT(obj)->pitchTimer * BOSS_SHOT(obj)->pitchTimer >> 6;
        return gBossShotPitch[BOSS_SHOT(obj)->kind] + (kind << 17 >> 6);
    }
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, gBossShotPitch[BOSS_SHOT(obj)->kind]);
}

s32 bossweapon_sfx_vol_cb(struct Object *obj)
{
    return (s32)(0x8000 - BOSS_SHOT(obj)->distance) * gBossShotVolume[BOSS_SHOT(obj)->kind] >> 15;
}

/* With other, the explosion moves with it */
void bossweapon_explode(struct Object *obj, struct Object *other)
{
    struct Object *fire;
    s32 sprite;
    u16 scale;

    BOSS_SHOT(obj)->state = 2;
    sprite = gBossWeaponSprites2[BOSS_SHOT(obj)->kind];
    scale = gSprites[obj->sprite].scale;
    obj_destroy_sprite(obj);
    obj_setup_sprite(obj, sprite, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = scale;
    if (other) {
        obj->speedX = other->speedX;
        obj->speedY = other->speedY;
        obj->speedZ = other->speedZ;
    }
    if (BOSS_SHOT(obj)->kind == 2) {
        fire = obj_new(0x31);
        fire->x = obj->x;
        fire->y = obj->y - 100;
        fire->z = obj->z;
        fire->speedX = obj->speedX;
        fire->speedY = obj->speedY;
        fire->speedZ = obj->speedZ;
        obj_initialise(fire, 0);
    }
    obj_remove_vector_hit(obj);
    if (BOSS_SHOT(obj)->id == gBossShotSfxOwner) {
        gBossShotSfxOwner = -1;
        gamesfx_stop(&BOSS_SHOT(obj)->sfx);
    }
}

/* A balloon gives an item by chance; 1 if the racer had none */
s32 weaponbossAllocate(struct Object *obj)
{
    s32 result = 0;

    if (gGameSetup.mode != 1 && (!RACER_ITEMS(obj)->item || RACER_ITEMS(obj)->item == ITEM_BOSS_SHOT) && !(RACER_ITEMS(obj)->flags & ITEMF_SPINNING)) {
        s32 item = 0;
        s32 level = racer_item_level(obj);
        u32 value = rng_b_u16();
        u32 total = 0;
        s32 i;

        for (i = 0; i <= 8; i++) {
            total += (u32)(gBossItemOdds[i * 8 + level] * 0x28F5C) >> 8;
            if (value < total) {
                item = i;
                i = 9;
            }
        }
        RACER_ITEMS(obj)->flags |= ITEMF_CHANGED;
        RACER_ITEMS(obj)->item = item;
        result = 1;
    }
    return result;
}
