/* The red zinger follows the racer in front of the one who fired it */
#include "racer.h"
#include "weapon.h"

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
    s32 volume = (0x800 - RED_ZINGER(obj)->unk1C) * 80 >> 11;

    if (volume < 0)
        volume = 0;
    else if (volume > 127)
        volume = 127;
    return volume;
}

s32 red_zinger_sfx_pitch2_cb(struct Object *obj)
{
    s32 pitch = (0x800 - RED_ZINGER(obj)->unk1C) << 15 >> 11;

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

void react_red_zinger(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER) {
        if (RACER_INFO(other)->flags & 0x4000) {
            destroy_red_zinger(obj, other);
            if (player_hit_spin(other, RED_ZINGER(obj)->owner, 0, 0)) {
                voice_hit_victim(gRacerObjects[RED_ZINGER(obj)->owner], other);
                voice_hit_attacker(gRacerObjects[RED_ZINGER(obj)->owner], other);
            }
        } else if (RACER_INFO(other)->flags & 0x4000D80) {
            destroy_red_zinger(obj, other);
        } else {
            RED_ZINGER(obj)->state = 2;
            RED_ZINGER(obj)->victim = RACER_INFO(other)->index;
            RED_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= 0x400;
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
        if (RACER_INFO(other)->flags & 0x4000D80) {
            destroy_red_zinger(obj, other);
        } else {
            RED_ZINGER(obj)->state = 2;
            RED_ZINGER(obj)->victim = RACER_INFO(other)->index;
            RED_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= 0x400;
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
