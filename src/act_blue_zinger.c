/* The blue zinger flies to the leader */
#include "racer.h"
#include "weapon.h"

void blue_zinger_buzz_reset(void)
{
    gBlueZingerNextId = 0;
    gBlueZingerBuzzOwner = -1;
}

s32 blue_zinger_sfx_pitch_cb(struct Object *obj)
{
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, 0x10000);
}

s32 blue_zinger_sfx_vol_cb(struct Object *obj)
{
    return (0x10000 - BLUE_ZINGER(obj)->distance) * 80 >> 16;
}

s32 blue_zinger_sfx_cb2(struct Object *obj)
{
    s32 volume = BLUE_ZINGER(obj)->timer * 0x133 >> 8;

    if (volume > 180)
        volume = 180;
    else if (volume < 0)
        volume = -1;
    else if (volume == 0)
        volume = -1;
    return volume;
}

s32 blue_zinger_sfx_vol2_cb(struct Object *obj)
{
    s32 volume = (0x800 - BLUE_ZINGER(obj)->unk1C) * 80 >> 11;

    if (volume < 0)
        volume = 0;
    else if (volume > 127)
        volume = 127;
    return volume;
}

s32 blue_zinger_sfx_pitch2_cb(struct Object *obj)
{
    s32 pitch = (0x800 - BLUE_ZINGER(obj)->unk1C) << 15 >> 11;

    if (pitch < 0)
        pitch = 0;
    else if (pitch > 0x8000)
        pitch = 0x8000;
    return pitch + 0x8000;
}

/* It explodes; with other, a racer it has hit, the explosion moves with it */
void destroy_blue_zinger(struct Object *obj, struct Object *other)
{
    u16 scale = gSprites[obj->sprite].scale;

    obj_destroy_sprite(obj);
    obj_setup_sprite(obj, 0x3D, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = scale;
    gamesfx_stop(&BLUE_ZINGER(obj)->flySfx);
    gamesfx_stop(&BLUE_ZINGER(obj)->sfx2);
    gamesfx_stop(&BLUE_ZINGER(obj)->catchSfx);
    if (BLUE_ZINGER(obj)->id == gBlueZingerBuzzOwner) {
        gBlueZingerBuzzOwner = -1;
        gamesfx_stop(&BLUE_ZINGER(obj)->buzzSfx);
    }
    if (other) {
        obj->speedX = other->speedX;
        obj->speedY = other->speedY;
        obj->speedZ = other->speedZ;
        if (RACER_INFO(other)->index == gLocalPlayerIndex && gGameSetup.phase == 7)
            gamesfx_play(0x11B, 127, 0x10000, 1, 10, 0);
        else
            gamesfx_play_at(obj->x, obj->y, obj->z, 0x11B, 127, 0x10000, 2, 10, 0);
    } else {
        gamesfx_play_at(obj->x, obj->y, obj->z, 0x11B, 127, 0x10000, 2, 10, 0);
    }
    if (BLUE_ZINGER(obj)->state != 3)
        obj_remove_vector_hit(obj);
    BLUE_ZINGER(obj)->state = 4;
}

extern void blue_zinger_set_velocity(struct Object *obj);

s32 weapon_fire_blue_zinger(struct Object *obj)
{
    s32 index = RACER_INFO(obj)->index;
    s32 leader = gGameSetup.unk40[1];
    s32 state;
    s32 fired = 0;
    struct Object *zinger;

    if (index == leader) {
        state = 0;
        fired = 1;
    } else {
        struct Object *target = gRacerObjects[leader];

        if (RACER_INFO(target)->score - RACER_INFO(obj)->score > 0) {
            state = 1;
            fired = 1;
        } else {
            s32 angle = ram_atan2(target->x - obj->x, target->z - obj->z);

            if (obj->pitch - angle >= -0x3000 && obj->pitch - angle <= 0x3000) {
                state = 2;
                fired = 1;
            } else if (obj->class == 1) {
                state = 0;
                fired = 1;
            }
        }
    }
    if (fired) {
        zinger = obj_new(0x17);
        zinger->x = obj->x + SPEED(obj)->x * 2;
        zinger->y = obj->y;
        zinger->z = obj->z + SPEED(obj)->z * 2;
        zinger->pitch = obj->pitch;
        BLUE_ZINGER(zinger)->unk20 = *(u16 *)RACER_INFO(obj)->unk76;
        obj_initialise(zinger, 0);
        BLUE_ZINGER(zinger)->owner = index;
        OBJ_TOUCHED(zinger) = obj;
        BLUE_ZINGER(zinger)->speed = obj->unk50;
        BLUE_ZINGER(zinger)->unk30 = RACER_INFO(obj)->score;
        BLUE_ZINGER(zinger)->state = state;
        BLUE_ZINGER(zinger)->timer = 150;
        if (state == 2)
            BLUE_ZINGER(zinger)->victim = leader;
        else
            BLUE_ZINGER(zinger)->victim = -1;
        BLUE_ZINGER(zinger)->unk14[0] = 0x898;
        BLUE_ZINGER(zinger)->unk14[1] = 10;
        if (RACE_KIND == 4) {
            BLUE_ZINGER(zinger)->unk14[0] = 0x684;
            BLUE_ZINGER(zinger)->unk14[1] = 14;
        }
        if (index == gLocalPlayerIndex && gGameSetup.phase == 7)
            BLUE_ZINGER(zinger)->flySfx = gamesfx_play_cb(blue_zinger_sfx_cb2, NULL, zinger, 0xFB, 180, 0x10000, 1, 10, 0);
        BLUE_ZINGER(zinger)->id = gBlueZingerNextId++;
        if (gBlueZingerNextId < 0)
            gBlueZingerNextId = 0;
    }
    return fired;
}

void init_blue_zinger(struct Object *obj)
{
    obj->flags = 1;
    obj_setup_sprite(obj, 0x34, SETUP_PALETTE | SETUP_ANIM | SETUP_SHADOW);
    gSprites[obj->sprite].scale = 0x18;
    spr_set_shadow_size(obj->sprite);
    BLUE_ZINGER(obj)->sfx2 = -1;
    BLUE_ZINGER(obj)->flySfx = -1;
    BLUE_ZINGER(obj)->catchSfx = -1;
    blue_zinger_set_velocity(obj);
    obj_set_hitbox(obj, 0x500, 0, 0, 0x400);
    obj_add_vector_hit(obj);
}

void react_blue_zinger(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER) {
        if (RACER_INFO(other)->flags & 0x4000) {
            destroy_blue_zinger(obj, other);
            if (player_hit_spin(other, BLUE_ZINGER(obj)->owner, 0, 0)) {
                RACER_INFO(other)->flags |= 0x2000;
                RACER_INFO(other)->wobbleTimer = 200;
                voice_hit_victim(gRacerObjects[BLUE_ZINGER(obj)->owner], other);
                voice_hit_attacker(gRacerObjects[BLUE_ZINGER(obj)->owner], other);
            }
        } else if (RACER_INFO(other)->flags & 0xD80) {
            destroy_blue_zinger(obj, other);
        } else {
            BLUE_ZINGER(obj)->state = 3;
            BLUE_ZINGER(obj)->victim = RACER_INFO(other)->index;
            BLUE_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= 0x800;
            gamesfx_stop(&BLUE_ZINGER(obj)->flySfx);
            gamesfx_stop(&BLUE_ZINGER(obj)->sfx2);
            if (BLUE_ZINGER(obj)->id == gBlueZingerBuzzOwner) {
                gBlueZingerBuzzOwner = -1;
                gamesfx_stop(&BLUE_ZINGER(obj)->buzzSfx);
            }
            if (RACER_INFO(other)->index == gLocalPlayerIndex)
                BLUE_ZINGER(obj)->catchSfx = gamesfx_play(0xFB, 180, 0x10000, 1, 10, 0);
        }
    } else if (other->class == CLASS_COMPUTER) {
        if (!(RACER_INFO(other)->flags & 0xD80)) {
            BLUE_ZINGER(obj)->state = 3;
            BLUE_ZINGER(obj)->victim = RACER_INFO(other)->index;
            BLUE_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= 0x800;
            gamesfx_stop(&BLUE_ZINGER(obj)->flySfx);
            if (BLUE_ZINGER(obj)->id == gBlueZingerBuzzOwner) {
                gBlueZingerBuzzOwner = -1;
                gamesfx_stop(&BLUE_ZINGER(obj)->buzzSfx);
            }
        } else {
            destroy_blue_zinger(obj, other);
        }
    } else {
        destroy_blue_zinger(obj, NULL);
    }
}
