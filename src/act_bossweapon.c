/* The shot of a boss */
#include "racer.h"
#include "weapon.h"

void init_bossweapon(struct Object *obj)
{
    obj->flags = 1;
    obj_setup_sprite(obj, gBossWeaponSprites[BOSS_SHOT(obj)->kind], SETUP_PALETTE | SETUP_ANIM);
    gSprites[obj->sprite].scale = 0;
    BOSS_SHOT(obj)->state = 0;
    BOSS_SHOT(obj)->safeTimer = 0;
    BOSS_SHOT(obj)->angle = 0;
    BOSS_SHOT(obj)->wobble = 0;
    BOSS_SHOT(obj)->radius[0] = rng_b_u16() >> 12;
    BOSS_SHOT(obj)->radius[1] = rng_b_u16() >> 12;
    BOSS_SHOT(obj)->radius[2] = rng_b_u16() >> 12;
    BOSS_SHOT(obj)->frequency[0] = rng_b_u16() >> 7;
    BOSS_SHOT(obj)->frequency[1] = rng_b_u16() >> 7;
    BOSS_SHOT(obj)->frequency[2] = rng_b_u16() >> 7;
    BOSS_SHOT(obj)->lifetime = 300;
    BOSS_SHOT(obj)->id = gBossShotNextId++;
}

void react_bossweapon(struct Object *obj, struct Object *other)
{
    s32 sfx = gBossShotHitSounds[BOSS_SHOT(obj)->kind];
    s32 pitch = gBossShotHitPitch[BOSS_SHOT(obj)->kind];
    s32 volume = gBossShotHitVolume[BOSS_SHOT(obj)->kind];

    if (other->class == CLASS_BATTLE_PLAYER) {
        bossweapon_explode(obj, other);
        if (RACER_INFO(other)->index == gLocalPlayerIndex && gGameSetup.phase == 7) {
            gamesfx_play(sfx, volume, pitch, 1, 10, 0);
            return;
        }
    } else {
        bossweapon_explode(obj, NULL);
    }
    gamesfx_play_at(obj->x, obj->y, obj->z, sfx, volume, pitch, 2, 10, 0);
}

/* class bossbomb_fire: what is left of an exploded bomb */
void init_bossbomb_fire(struct Object *obj)
{
    obj->flags = 1;
    obj_setup_sprite(obj, 0x86, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = 0x40;
}

void act_bossbomb_fire(struct Object *obj)
{
    s32 sprite = obj->sprite;

    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    if (gAnims[gSprites[sprite].anim & 0x7FFF].flags & 1)
        obj_free(obj);
}
