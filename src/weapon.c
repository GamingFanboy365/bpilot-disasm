/* The items of a race: who gets which, and using them */
#include "weapon.h"

extern const ItemOdds gItemOddsGrandPrix, gItemOddsQuickRace, gItemOddsMode4;
extern const ItemOdds gItemOddsMode5Players2, gItemOddsMode5Players3, gItemOddsMode5Players4;
extern const ItemOdds gItemOddsMode6Players2, gItemOddsMode6Players3, gItemOddsMode6Players4;

extern void gamesfx_play_voice(struct Object *obj, s32 clip, s32 unk);

void weaponInit(void)
{
    gItemOdds = NULL;
    if (gGameSetup.mode == 0) {
        gItemOdds = gItemOddsGrandPrix;
    } else if (gGameSetup.mode == 2) {
        gItemOdds = gItemOddsQuickRace;
    } else if (gGameSetup.mode == 4) {
        gItemOdds = gItemOddsMode4;
    } else if (gGameSetup.mode == 5) {
        if (gGameSetup.racerCount == 2)
            gItemOdds = gItemOddsMode5Players2;
        else if (gGameSetup.racerCount == 3)
            gItemOdds = gItemOddsMode5Players3;
        else if (gGameSetup.racerCount == 4)
            gItemOdds = gItemOddsMode5Players4;
    } else if (gGameSetup.mode == 6) {
        if (gGameSetup.racerCount == 2)
            gItemOdds = gItemOddsMode6Players2;
        else if (gGameSetup.racerCount == 3)
            gItemOdds = gItemOddsMode6Players3;
        else if (gGameSetup.racerCount == 4)
            gItemOdds = gItemOddsMode6Players4;
    }
    yellow_zinger_reset();
    red_zinger_buzz_reset();
    blue_zinger_buzz_reset();
}

/* What the icon shows while it spins */
s32 weapon_icon_random(struct Object *obj)
{
    s32 level = racer_item_level(obj);
    s32 item;

    do {
        item = rng_b_range(0, ITEM_KINDS);
    } while (gItemOdds[item * 8 + level] == 0 || item == -1);
    return item;
}

#define PLAYER_VOICE(obj) \
    if (RACER_ITEMS(obj)->index == gLocalPlayerIndex) { \
        if (rng_a_u16() & 1) \
            gamesfx_play_voice(obj, 6, 1); \
        else \
            gamesfx_play_voice(obj, 5, 1); \
    }

/* The item button uses the item; without one it fires a pellet */
void weaponManager(struct Object *obj)
{
    if (RACER_ITEMS(obj)->item && RACER_ITEMS(obj)->flags & ITEMF_USE && !(RACER_ITEMS(obj)->flags & 0x0400019C)) {
        switch (RACER_ITEMS(obj)->item) {
        case ITEM_YELLOW_ZINGER:
            weapon_fire_yellow_zinger(obj);
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_YELLOW_ZINGERS:
            weapon_fire_yellow_zinger(obj);
            RACER_ITEMS(obj)->item = ITEM_YELLOW_ZINGERS_2;
            break;
        case ITEM_YELLOW_ZINGERS_2:
            weapon_fire_yellow_zinger(obj);
            RACER_ITEMS(obj)->item = ITEM_YELLOW_ZINGER;
            break;
        case ITEM_RED_ZINGER:
            if (!weapon_fire_red_zinger(obj))
                goto done;
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_RED_ZINGERS:
            if (!weapon_fire_red_zinger(obj))
                goto done;
            RACER_ITEMS(obj)->item = ITEM_RED_ZINGERS_2;
            break;
        case ITEM_RED_ZINGERS_2:
            if (!weapon_fire_red_zinger(obj))
                goto done;
            RACER_ITEMS(obj)->item = ITEM_RED_ZINGER;
            break;
        case ITEM_BLUE_ZINGER:
            if (!weapon_fire_blue_zinger(obj))
                goto done;
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_TURBO:
            weapon_use_turbo(obj);
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_INVINCIBLE:
            PLAYER_VOICE(obj)
            if (obj->class == CLASS_PLAYER)
                racer_start_invincible(obj);
            else if (obj->class == CLASS_COMPUTER)
                comp_start_invincible(obj);
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        case ITEM_LIGHTNING:
            PLAYER_VOICE(obj)
            if (obj->class == CLASS_PLAYER)
                weapon_cast_lightning(obj);
            RACER_ITEMS(obj)->item = ITEM_NONE;
            break;
        default:
            goto done;
        }
        RACER_ITEMS(obj)->flags |= ITEMF_CHANGED | ITEMF_USED;
        if (obj->class == CLASS_PLAYER)
            RACER_ITEMS(obj)->useTimer = 15;
        else
            RACER_ITEMS(obj)->useTimer = 30;
    } else if (!RACER_ITEMS(obj)->item && RACER_ITEMS(obj)->flags & ITEMF_USE && !(RACER_ITEMS(obj)->flags & 0x0400219C)
               && obj->class == CLASS_PLAYER && RACER_ITEMS(obj)->pellets > 0) {
        weapon_launch(obj);
        RACER_ITEMS(obj)->flags |= ITEMF_USED;
        RACER_ITEMS(obj)->useTimer = 15;
    } else if (RACER_ITEMS(obj)->useTimer) {
        RACER_ITEMS(obj)->useTimer -= 2;
        if (RACER_ITEMS(obj)->useTimer <= 0) {
            RACER_ITEMS(obj)->useTimer = 0;
            RACER_ITEMS(obj)->flags &= ~ITEMF_USED;
        }
    }
done:
    RACER_ITEMS(obj)->flags &= ~ITEMF_USE;
}

/* A balloon gives an item by chance; 1 if the racer had none */
s32 weaponAllocate(struct Object *obj)
{
    s32 result = 0;

    if (gGameSetup.mode != 1 && !RACER_ITEMS(obj)->item && !(RACER_ITEMS(obj)->flags & ITEMF_SPINNING)) {
        s32 item = 0;
        s32 level = racer_item_level(obj);
        u32 value = rng_b_u16();
        u32 total = 0;
        s32 i;

        for (i = 0; i <= 8; i++) {
            total += (u32)(gItemOdds[i * 8 + level] * 0x28F5C) >> 8;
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
