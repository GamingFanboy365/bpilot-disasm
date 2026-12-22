/* The item a balloon gave flies to its place on the screen */
#include "racer.h"
#include "weapon.h"

extern u16 gPlayerKeysPressed[4];
extern const u16 gWeaponIconSprites[];
extern s32 weapon_icon_random(struct Object *obj);
extern s32 weaponboss_icon_random(struct Object *obj);

/* Object.data */
struct WeaponIcon {
    /* 00 */ s32 state;         /* 0 flies, 1 changes until B is pressed, 2 shows the item, 3 falls down */
    /* 04 */ s32 timer;
    /* 08 */ s32 growth;
    /* 0C */ s32 size;          /* 16.16 */
    /* 10 */ struct Object *racer;
    /* 14 */ s32 item;
    /* 18 */ s32 wait;
};
#define ICON(obj) ((struct WeaponIcon *)(obj)->data)

/* The prototype has no odds */
#define RANDOM_ITEM ((rng_b_u16() >> 13) + 1)

void init_weapon_icon(struct Object *obj)
{
    struct Object *racer = ICON(obj)->racer;

#ifdef VERSION_PROTO
    ICON(obj)->item = RANDOM_ITEM;
#else
    if (gGameSetup.mode == 3)
        ICON(obj)->item = weaponboss_icon_random(racer);
    else
        ICON(obj)->item = weapon_icon_random(racer);
#endif
    obj->flags = 0x1001;
    if (RACER_INFO(racer)->index == gLocalPlayerIndex) {
        obj_setup_sprite(obj, gWeaponIconSprites[ICON(obj)->item], SETUP_PALETTE | SETUP_ANIM);
        gSprites[obj->sprite].scale = 2;
        obj_remove_draw(obj);
        obj_project_to_screen(obj);
        obj_add_draw(obj);
    }
    ICON(obj)->timer = 32;
    ICON(obj)->growth = 0x80000;
    ICON(obj)->size = 0;
    obj->speedX = (0x400 - obj->x) / 32;
    obj->speedY = (0x7C00 - obj->y) / 32;
    ICON(obj)->state = 0;
    RACER_INFO(racer)->flags |= 8;
    ICON(obj)->wait = 8;
}

/* Another item than the one shown */
#ifdef VERSION_PROTO
#define NEXT_ITEM(obj, random) \
    item = ICON(obj)->item; \
    do { \
        ICON(obj)->item = random; \
    } while (ICON(obj)->item == item)
#else
#define NEXT_ITEM(obj, random) \
    item = ICON(obj)->item; \
    do { \
        if (gGameSetup.mode == 3) \
            ICON(obj)->item = weaponboss_icon_random(racer); \
        else \
            ICON(obj)->item = weapon_icon_random(racer); \
    } while (ICON(obj)->item == item)
#endif

void act_weapon_icon(struct Object *obj)
{
    struct Object *racer = ICON(obj)->racer;
    s32 item, sprite;

    if (ICON(obj)->wait > 0) {
        ICON(obj)->wait -= 2;
        if (ICON(obj)->wait < 0)
            ICON(obj)->wait = 0;
    }
    switch (ICON(obj)->state) {
    case 0:
        ICON(obj)->timer -= 2;
        if (ICON(obj)->timer > 0) {
            ICON(obj)->size += ICON(obj)->growth * 2;
            obj->x += obj->speedX * 2;
            obj->y += obj->speedY * 2;
            obj->z += obj->speedZ * 2;
            if (!ICON(obj)->wait) {
                NEXT_ITEM(obj, RANDOM_ITEM);
                if (RACER_INFO(racer)->index == gLocalPlayerIndex) {
                    sprite = obj->sprite;
                    gSprites[sprite].gfx = gSpriteTable[gWeaponIconSprites[ICON(obj)->item]].gfx;
                    gSprites[sprite].palette = gSpriteTable[gWeaponIconSprites[ICON(obj)->item]].palette;
                    gamesfx_play(0xBF, 64, 0x10000, 2, 0, 0);
                }
                ICON(obj)->wait = 8;
            }
            if (RACER_INFO(racer)->index == gLocalPlayerIndex) {
                sprite = obj->sprite;
                gSprites[sprite].scaleY = (u32)ICON(obj)->size >> 16;
                gSprites[sprite].scale = (u32)ICON(obj)->size >> 16;
            }
        } else {
            ICON(obj)->state = 1;
            obj->x = 0x400;
            obj->y = 0x7C00;
            if (RACER_INFO(racer)->index == gLocalPlayerIndex) {
                sprite = obj->sprite;
                gSprites[sprite].scaleY = 0x100;
                gSprites[sprite].scale = 0x100;
            }
            ICON(obj)->timer = 4;
        }
        break;
    case 1:
#ifndef VERSION_PROTO
        if (gPlayerKeysPressed[RACER_INFO(racer)->index] >> 1 & 1) {
            RACER_ITEMS(racer)->item = ICON(obj)->item;
            ICON(obj)->wait = 0;
            ICON(obj)->timer = 0;
        }
#endif
        if (ICON(obj)->wait)
            break;
        if (ICON(obj)->timer > 0)
            ICON(obj)->timer--;
        if (ICON(obj)->timer == 0) {
            ICON(obj)->item = RACER_ITEMS(racer)->item;
            RACER_ITEMS(racer)->flags &= ~ITEMF_CHANGED;
            RACER_ITEMS(racer)->flags &= ~ITEMF_SPINNING;
            ICON(obj)->state = 2;
        } else {
            NEXT_ITEM(obj, rng_b_range(1, 7));
        }
        if (RACER_INFO(racer)->index == gLocalPlayerIndex) {
            sprite = obj->sprite;
            gSprites[sprite].gfx = gSpriteTable[gWeaponIconSprites[ICON(obj)->item]].gfx;
            gSprites[sprite].palette = gSpriteTable[gWeaponIconSprites[ICON(obj)->item]].palette;
            gamesfx_play(0xBF, 64, 0x10000, 2, 0, 0);
        }
        ICON(obj)->wait = 8;
        break;
    case 2:
        if (gGameSetup.phase == 8 || !RACER_ITEMS(racer)->item) {
            ICON(obj)->wait = 40;
            ICON(obj)->state = 3;
            obj->speedX = obj->speedY = obj->speedZ = 0;
            RACER_ITEMS(racer)->flags &= ~ITEMF_CHANGED;
        } else if (RACER_ITEMS(racer)->flags & ITEMF_CHANGED) {
            RACER_ITEMS(racer)->flags &= ~ITEMF_CHANGED;
            if (RACER_INFO(racer)->index == gLocalPlayerIndex) {
                s32 picture;

                sprite = obj->sprite;
                picture = gWeaponIconSprites[RACER_ITEMS(racer)->item];
                gSprites[sprite].gfx = gSpriteTable[picture].gfx;
                gSprites[sprite].palette = gSpriteTable[picture].palette;
            }
        }
        break;
    case 3:
        if (ICON(obj)->wait) {
            obj->y += obj->speedY * 2;
            obj->speedY += 0x40;
        } else {
            obj_free(obj);
        }
        break;
    }
}
