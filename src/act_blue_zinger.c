/* The blue zinger flies to the leader */
#include "racer.h"
#include "weapon.h"

extern u32 grid_span_mask_veneer(s32 lo, s32 hi, s32 areaMin, s32 areaSize);
extern void blue_zinger_steer(struct Object *obj);
extern s32 racemonitorBlueZingerProgress(struct Object *obj);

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
    s32 volume = (0x800 - BLUE_ZINGER(obj)->victimDistance) * 80 >> 11;

    if (volume < 0)
        volume = 0;
    else if (volume > 127)
        volume = 127;
    return volume;
}

s32 blue_zinger_sfx_pitch2_cb(struct Object *obj)
{
    s32 pitch = (0x800 - BLUE_ZINGER(obj)->victimDistance) << 15 >> 11;

    if (pitch < 0)
        pitch = 0;
    else if (pitch > 0x8000)
        pitch = 0x8000;
    return pitch + 0x8000;
}

#ifdef VERSION_PROTO
#define EXPLODE_SOUND 0xDC
#else
#define EXPLODE_SOUND 0x11B
#endif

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
            gamesfx_play(EXPLODE_SOUND, 127, 0x10000, 1, 10, 0);
        else
            gamesfx_play_at(obj->x, obj->y, obj->z, EXPLODE_SOUND, 127, 0x10000, 2, 10, 0);
    } else {
        gamesfx_play_at(obj->x, obj->y, obj->z, EXPLODE_SOUND, 127, 0x10000, 2, 10, 0);
    }
    if (BLUE_ZINGER(obj)->state != 3)
        obj_remove_vector_hit(obj);
    BLUE_ZINGER(obj)->state = 4;
}

extern void blue_zinger_set_velocity(struct Object *obj);

s32 weapon_fire_blue_zinger(struct Object *obj)
{
    s32 index = RACER_INFO(obj)->index;
    s32 leader = gGameSetup.ranking.order[0];
    s32 state;
    s32 fired = 0;
    struct Object *zinger;

    if (index == leader) {
        state = 0;
        fired = 1;
    } else {
        struct Object *target = gRacerObjects[leader];

        if (RACER_INFO(target)->progress - RACER_INFO(obj)->progress > 0) {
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
        BLUE_ZINGER(zinger)->startNode = RACER_INFO(obj)->trackNode;
        obj_initialise(zinger, 0);
        BLUE_ZINGER(zinger)->owner = index;
        OBJ_TOUCHED(zinger) = obj;
        BLUE_ZINGER(zinger)->speed = obj->forwardSpeed;
        BLUE_ZINGER(zinger)->progress = RACER_INFO(obj)->progress;
        BLUE_ZINGER(zinger)->state = state;
        BLUE_ZINGER(zinger)->timer = 150;
        if (state == 2)
            BLUE_ZINGER(zinger)->victim = leader;
        else
            BLUE_ZINGER(zinger)->victim = -1;
        BLUE_ZINGER(zinger)->maxSpeed = 0x898;
        BLUE_ZINGER(zinger)->accel = 10;
        if (gGameSetup.raceKind == 4) {
            BLUE_ZINGER(zinger)->maxSpeed = 0x684;
            BLUE_ZINGER(zinger)->accel = 14;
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

void act_blue_zinger(struct Object *obj)
{
    struct Object *victim;
    s32 step, dx, dy, dz, length, accel;

    if (BLUE_ZINGER(obj)->timer != 0) {
        BLUE_ZINGER(obj)->timer -= 2;
        if (BLUE_ZINGER(obj)->timer < 0)
            BLUE_ZINGER(obj)->timer = 0;
    }
    switch (BLUE_ZINGER(obj)->state) {
    case 0:
        if (BLUE_ZINGER(obj)->timer == 0) {
            destroy_blue_zinger(obj, NULL);
        } else {
            accel = BLUE_ZINGER(obj)->speed < BLUE_ZINGER(obj)->maxSpeed ? BLUE_ZINGER(obj)->accel : 0;
            step = BLUE_ZINGER(obj)->speed + BLUE_ZINGER(obj)->speed + accel * 2;
            BLUE_ZINGER(obj)->speed += accel * 2;
            obj->speedX = step * (s16)sin_fx(obj->pitch) >> 12;
            obj->speedY = 0;
            obj->speedZ = step * (s16)cos_fx(obj->pitch) >> 12;
        }
        break;
    case 1: {
        s32 cosYaw, sinPitch;

        accel = BLUE_ZINGER(obj)->speed < BLUE_ZINGER(obj)->maxSpeed ? BLUE_ZINGER(obj)->accel : 0;
        step = BLUE_ZINGER(obj)->speed + BLUE_ZINGER(obj)->speed + accel * 2;
        BLUE_ZINGER(obj)->speed += accel * 2;
        blue_zinger_steer(obj);
        if (obj->y < 4000) {
            obj->yaw -= angle_diff_iwram(obj->yaw, 0xF000) >> 4;
            obj->yaw -= angle_diff_iwram(obj->yaw, 0xF000) >> 4;
        } else {
            obj->yaw -= angle_diff_iwram(obj->yaw, 0) >> 4;
            obj->yaw -= angle_diff_iwram(obj->yaw, 0) >> 4;
        }
        sinPitch = (s16)sin_fx(obj->pitch);
        cosYaw = (s16)cos_fx(obj->yaw);
        obj->speedX = (sinPitch * cosYaw >> 12) * step >> 12;
        obj->speedY = -(step * (s16)sin_fx(obj->yaw) >> 12);
        obj->speedZ = ((s16)cos_fx(obj->pitch) * cosYaw >> 12) * step >> 12;
        if (racemonitorBlueZingerProgress(obj))
            BLUE_ZINGER(obj)->state = 2;
        break;
    }
    case 2: {
        s32 pitch;
        s32 cosYaw, sinPitch;

        accel = BLUE_ZINGER(obj)->speed < BLUE_ZINGER(obj)->maxSpeed ? BLUE_ZINGER(obj)->accel : 0;
        step = BLUE_ZINGER(obj)->speed + BLUE_ZINGER(obj)->speed + accel * 2;
        BLUE_ZINGER(obj)->speed += accel * 2;
        victim = gRacerObjects[BLUE_ZINGER(obj)->victim];
        dx = (victim->x - obj->x) >> 4;
        dy = (victim->y - obj->y) >> 4;
        dz = (victim->z - obj->z) >> 4;
        length = isqrt(dx * dx + dz * dz);
        BLUE_ZINGER(obj)->victimDistance = length;
        obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;
        obj->pitch -= angle_diff_iwram(obj->pitch, ram_atan2(dx, dz)) >> 3;

        if (length < 1000) {
            obj->yaw -= angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 3;
            obj->yaw -= angle_diff_iwram(obj->yaw, -ram_atan2(dy, length)) >> 3;
        } else if (obj->y < 4000) {
            obj->yaw -= angle_diff_iwram(obj->yaw, 0xF000) >> 4;
            obj->yaw -= angle_diff_iwram(obj->yaw, 0xF000) >> 4;
        } else {
            obj->yaw -= angle_diff_iwram(obj->yaw, 0) >> 4;
            obj->yaw -= angle_diff_iwram(obj->yaw, 0) >> 4;
        }
        sinPitch = (s16)sin_fx(obj->pitch);
        cosYaw = (s16)cos_fx(obj->yaw);
        obj->speedX = (sinPitch * cosYaw >> 12) * step >> 12;
        obj->speedY = -(step * (s16)sin_fx(obj->yaw) >> 12);
        obj->speedZ = ((s16)cos_fx(obj->pitch) * cosYaw >> 12) * step >> 12;
        if (length < 0x800 && RACER_INFO(victim)->flags >> BIT_OF(RACER_BOOST_HOLDS) & 1) {
            destroy_blue_zinger(obj, NULL);
        } else if (BLUE_ZINGER(obj)->sfx2 == -1 && length < 0x800 && victim->class == CLASS_PLAYER && RACER_INFO(victim)->index == gLocalPlayerIndex) {
            s32 sfxPitch = blue_zinger_sfx_pitch2_cb(obj);
            s32 volume = blue_zinger_sfx_vol2_cb(obj);

            BLUE_ZINGER(obj)->sfx2 = gamesfx_play_cb(blue_zinger_sfx_vol2_cb, blue_zinger_sfx_pitch2_cb, obj, 0xFB,
                                                     volume, sfxPitch, 1, 10, 0);
        }
        break;
    }
    case 3:
        victim = gRacerObjects[BLUE_ZINGER(obj)->victim];
        if (!(RACER_INFO(victim)->flags & RACER_CAUGHT_BLUE) || RACER_INFO(victim)->flags >> BIT_OF(RACER_INVINCIBLE) & 1) {
#ifndef VERSION_PROTO
            RACER_INFO(victim)->flags &= ~RACER_CAUGHT_BLUE;
#endif
            destroy_blue_zinger(obj, victim);
            if (RACER_INFO(victim)->flags >> BIT_OF(RACER_LOOP_ESCAPE) & 1) {
                if (BLUE_ZINGER(obj)->timer < 15)
                    RACER_INFO(victim)->flags |= RACER_LOOP_REWARD;
            }
        } else if (BLUE_ZINGER(obj)->timer == 0) {
            s32 hit = 0;

            RACER_INFO(victim)->flags &= ~RACER_CAUGHT_BLUE;
            destroy_blue_zinger(obj, victim);
            if (victim->class == CLASS_PLAYER)
                hit = player_hit_spin(victim, BLUE_ZINGER(obj)->owner, 0, 0);
            else if (victim->class == CLASS_COMPUTER)
                hit = comp_hit(victim, BLUE_ZINGER(obj)->owner, 0);
            if (hit) {
                voice_hit_victim(gRacerObjects[BLUE_ZINGER(obj)->owner], victim);
                voice_hit_attacker(gRacerObjects[BLUE_ZINGER(obj)->owner], victim);
                RACER_INFO(victim)->flags |= RACER_WOBBLE;
                RACER_INFO(victim)->wobbleTimer = 200;
            }
        } else {
            s32 cosPitch, sinPitch, cosYaw, sinYaw, x, y, z;

            cosPitch = (s16)cos_fx(victim->pitch);
            sinPitch = (s16)sin_fx(victim->pitch);
            cosYaw = (s16)cos_fx(victim->yaw);
            sinYaw = -(s16)sin_fx(victim->yaw);
            dx = (cosYaw * sinPitch >> 12) * -800 >> 12;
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
    case 4: {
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
    if (BLUE_ZINGER(obj)->state == 0 || BLUE_ZINGER(obj)->state == 1 || BLUE_ZINGER(obj)->state == 2) {
        if (gGameSetup.phase == 7 && BLUE_ZINGER(obj)->victim != gLocalPlayerIndex && BLUE_ZINGER(obj)->owner != gLocalPlayerIndex) {
            struct Object *player;

            BLUE_ZINGER(obj)->gridX = grid_span_mask_veneer(obj->x - 0x5000, obj->x + 0x5000, gAreaMinX, gAreaSizeX);
            BLUE_ZINGER(obj)->gridZ = grid_span_mask_veneer(obj->z - 0x5000, obj->z + 0x5000, gAreaMinZ, gAreaSizeZ);
            player = gRacerObjects[gLocalPlayerIndex];
            if (BLUE_ZINGER(obj)->gridX & player->gridX && BLUE_ZINGER(obj)->gridZ & player->gridZ) {
                dx = player->x - obj->x;
                dy = player->y - obj->y;
                dz = player->z - obj->z;
                step = (dx * dx + dy * dy + dz * dz) >> 12;
                BLUE_ZINGER(obj)->distance = step;
                if (step <= 0x10000 && gBlueZingerBuzzOwner == -1) {
                    gBlueZingerBuzzOwner = BLUE_ZINGER(obj)->id;
                    BLUE_ZINGER(obj)->buzzSfx = gamesfx_play_cb(blue_zinger_sfx_vol_cb, blue_zinger_sfx_pitch_cb, obj, 0xFB, 127, 0x10000, 2, 10, 0);
                } else if (step > 0x10000) {
                    if (BLUE_ZINGER(obj)->id == gBlueZingerBuzzOwner) {
                        gBlueZingerBuzzOwner = -1;
                        gamesfx_stop(&BLUE_ZINGER(obj)->buzzSfx);
                    }
                }
            } else {
                if (BLUE_ZINGER(obj)->id == gBlueZingerBuzzOwner) {
                    gBlueZingerBuzzOwner = -1;
                    gamesfx_stop(&BLUE_ZINGER(obj)->buzzSfx);
                }
            }
        } else if (BLUE_ZINGER(obj)->id == gBlueZingerBuzzOwner) {
            gBlueZingerBuzzOwner = -1;
            gamesfx_stop(&BLUE_ZINGER(obj)->buzzSfx);
        }
    }
    if (BLUE_ZINGER(obj)->state != 3 && BLUE_ZINGER(obj)->state != 4) {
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

void react_blue_zinger(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER) {
        if (RACER_INFO(other)->flags & RACER_LOOP_ESCAPE) {
            destroy_blue_zinger(obj, other);
            if (player_hit_spin(other, BLUE_ZINGER(obj)->owner, 0, 0)) {
                RACER_INFO(other)->flags |= RACER_WOBBLE;
                RACER_INFO(other)->wobbleTimer = 200;
                voice_hit_victim(gRacerObjects[BLUE_ZINGER(obj)->owner], other);
                voice_hit_attacker(gRacerObjects[BLUE_ZINGER(obj)->owner], other);
            }
        } else if (RACER_INFO(other)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_CAUGHT)) {
            destroy_blue_zinger(obj, other);
        } else {
            BLUE_ZINGER(obj)->state = 3;
            BLUE_ZINGER(obj)->victim = RACER_INFO(other)->index;
            BLUE_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= RACER_CAUGHT_BLUE;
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
        if (!(RACER_INFO(other)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_CAUGHT))) {
            BLUE_ZINGER(obj)->state = 3;
            BLUE_ZINGER(obj)->victim = RACER_INFO(other)->index;
            BLUE_ZINGER(obj)->timer = 60;
            obj_remove_vector_hit(obj);
            RACER_INFO(other)->flags |= RACER_CAUGHT_BLUE;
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
