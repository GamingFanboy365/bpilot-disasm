/* Weapon balloons of the battle modes: pop when touched and come back */
#include "object.h"
#include "main.h"
#include "animation.h"
#include "gamesfx.h"

/* LevelObject.info */
struct PowerupInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 radius;
    /* 04 */ s32 present;
    /* 08 */ s32 present2;      /* mode 1 */
};

struct PowerupData {
    /* 00 */ u8 state;          /* 0 there, 1 falling, 2 gone, 3 growing */
    /* 02 */ s16 timer;
};

void init_powerup(struct Object *obj)
{
    if (!race_flag_get(RACE_FADING)
        && (gGameSetup.mode == 0 || gGameSetup.mode == 2 || gGameSetup.mode == 3
            || gGameSetup.mode == 4 || gGameSetup.mode == 5 || gGameSetup.mode == 6)
        && ((gGameSetup.variant == 0 && ((const struct PowerupInfo *)obj->level->info)->present == 1)
            || (gGameSetup.variant == 1 && ((const struct PowerupInfo *)obj->level->info)->present2 == 1))) {
        obj->flags = 1;
        obj_setup_sprite(obj, 43, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
        gSprites[obj->sprite].scale = 50;
        spr_set_shadow_size(obj->sprite);
        ((struct PowerupData *)obj->data)->state = 0;
        obj_set_hitbox(obj, ((const struct PowerupInfo *)obj->level->info)->radius << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
        obj_add_static_hit(obj);
    } else {
        obj_free(obj);
    }
}

void act_powerup(struct Object *obj)
{
    s32 sprite, anim;

    switch (((struct PowerupData *)obj->data)->state) {
    case 1:
        obj->x += obj->speedX;
        obj->y += obj->speedY;
        obj->z += obj->speedZ;
        if (obj->speedY > -0x300) {
            if (obj->speedY - 8 < -0x300)
                obj->speedY = -0x300;
            else
                obj->speedY -= 8;
        }
        if (obj->y < 0)
            obj->speedY = -obj->y;
        sprite = obj->sprite;
        anim = gSprites[sprite].anim & 0x7FFF;
        gSprites[sprite].scale += 12;
        if (gAnims[anim].flags & 1) {
            obj_destroy_sprite(obj);
            ((struct PowerupData *)obj->data)->state = 2;
            obj->x = obj->level->x << 8;
            obj->y = obj->level->y << 8;
            obj->z = obj->level->z << 8;
            obj->speedZ = 0;
            obj->speedY = 0;
            obj->speedX = 0;
        }
        break;
    case 2:
        if (((struct PowerupData *)obj->data)->timer != 0) {
            if ((s16)(((struct PowerupData *)obj->data)->timer - 2) > 0)
                ((struct PowerupData *)obj->data)->timer -= 2;
            else
                ((struct PowerupData *)obj->data)->timer = 0;
        } else {
            ((struct PowerupData *)obj->data)->timer = 10;
            ((struct PowerupData *)obj->data)->state = 3;
            obj_setup_sprite(obj, 43, SETUP_OWN_ANIM | SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
            gSprites[obj->sprite].scale = 0;
            spr_set_shadow_size(obj->sprite);
        }
        break;
    case 3:
        if (((struct PowerupData *)obj->data)->timer != 0) {
            if ((s16)(((struct PowerupData *)obj->data)->timer - 2) > 0)
                ((struct PowerupData *)obj->data)->timer -= 2;
            else
                ((struct PowerupData *)obj->data)->timer = 0;
        } else {
            ((struct PowerupData *)obj->data)->state = 0;
            obj_add_static_hit(obj);
        }
        gSprites[obj->sprite].scale = 50 - ((struct PowerupData *)obj->data)->timer;
        spr_set_shadow_size(obj->sprite);
        break;
    }
}

void react_powerup(struct Object *obj, struct Object *other)
{
    u16 scale;

    if (other->class == CLASS_PLAYER || other->class == CLASS_COMPUTER || other->class == CLASS_BATTLE_PLAYER || other->class == CLASS_BATTLE_COMPUTER) {
        if (((struct RacerData *)other->data)->racer == gLocalPlayerIndex && gGameSetup.phase == 7)
            gamesfx_play(238, 0x7F, 0x10000, 1, 10, 0);
        else
            gamesfx_play_at(obj->x, obj->y, obj->z, 238, 0x7F, 0x10000, 2, 10, 0);
        ((struct PowerupData *)obj->data)->state = 1;
        ((struct PowerupData *)obj->data)->timer = 60;
        scale = gSprites[obj->sprite].scale;
        obj_destroy_sprite(obj);
        obj_setup_sprite(obj, 44, SETUP_OWN_ANIM | SETUP_ANIM | SETUP_PALETTE);
        gSprites[obj->sprite].scale = scale;
        obj_remove_static_hit(obj);
        obj->speedX = other->speedX;
        obj->speedY = other->speedY;
        obj->speedZ = other->speedZ;
    }
}
