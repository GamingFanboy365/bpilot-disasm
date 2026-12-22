/* The item a balloon gave flies to its place on the screen */
#include "racer.h"
#include "weapon.h"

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

void init_weapon_icon(struct Object *obj)
{
    struct Object *racer = ICON(obj)->racer;

    if (gGameSetup.mode == 3)
        ICON(obj)->item = weaponboss_icon_random(racer);
    else
        ICON(obj)->item = weapon_icon_random(racer);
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
