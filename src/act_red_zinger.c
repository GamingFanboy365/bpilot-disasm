/* The red zinger follows the racer in front of the one who fired it */
#include "racer.h"
#include "weapon.h"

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

/* What it gains in speed in this frame */
static inline s32 red_zinger_accel(struct Object *obj)
{
    if (RED_ZINGER(obj)->speed < RED_ZINGER(obj)->maxSpeed)
        return RED_ZINGER(obj)->accel;
    return 0;
}

/* a and b: how far the victim was in front of it before this frame and is now */
static inline s32 red_zinger_flew_past(s32 a, s32 b)
{
    if (a < 0)
        return 0;
    if (b > 0)
        return 0;
    return 1;
}

void act_red_zinger(struct Object *obj)
{
    struct Object *victim;
    s32 step, dx, dy, dz, length, accel, x, y, z;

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

            accel = red_zinger_accel(obj);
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
        if (red_zinger_flew_past(a, b)) {
            /* flew past */
            RED_ZINGER(obj)->timer = 60;
            RED_ZINGER(obj)->state = 0;
        } else {
            s32 cosPitch, sinPitch, cosYaw, sinYaw;

            accel = red_zinger_accel(obj);
            step = RED_ZINGER(obj)->speed + RED_ZINGER(obj)->speed + accel * 2;
            RED_ZINGER(obj)->speed += accel * 2;
            dx = (victim->x - obj->x) >> 4;
            dy = (victim->y - obj->y) >> 4;
            dz = (victim->z - obj->z) >> 4;
            length = isqrt(dx * dx + dz * dz);
            RED_ZINGER(obj)->victimDistance = length;
            if (length < 0x800) {
                obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 2;
                obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 2;
                obj->yaw -= angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 2;
                obj->yaw -= angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 2;
                if (RACER_INFO(victim)->flags >> BIT_OF(RACER_BOOST_HOLDS) & 1) {
                    destroy_red_zinger(obj, NULL);
                } else if (RED_ZINGER(obj)->sfx2 == -1 && victim->class == CLASS_PLAYER && RACER_INFO(victim)->index == gLocalPlayerIndex) {
                    s32 pitch = red_zinger_sfx_pitch2_cb(obj);
                    s32 volume = red_zinger_sfx_vol2_cb(obj);

                    RED_ZINGER(obj)->sfx2 = gamesfx_play_cb(red_zinger_sfx_vol2_cb, red_zinger_sfx_pitch2_cb, obj, 0xCB,
                                                            volume, pitch, 1, 10, 0);
                }
            } else {
                obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
                obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
                obj->yaw -= angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 3;
                obj->yaw -= angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 3;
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
            x = obj->x - (victim->x + dx);
            y = obj->y - (victim->y + dy);
            z = obj->z - (victim->z + dz);
            obj->speedX = SPEED(victim)->x - (x >> 3);
            obj->speedY = SPEED(victim)->y - (y >> 3);
            obj->speedZ = SPEED(victim)->z - (z >> 3);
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
