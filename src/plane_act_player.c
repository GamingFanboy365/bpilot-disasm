/* What a player's plane does in every frame */
#include "racer.h"
#include "weapon.h"

extern vu32 gRaceFlags;
extern const u32 gFloorParticlePictures[10];
extern u16 gPlayerKeysHeld[4];
extern u16 gPlayerKeysPressed[4];

const struct CharInfo *char_info(s32 character);
void racer_setup_sprite(struct Object *obj);
void racer_flash_update(struct Object *obj);
void racer_ai_drive(struct Object *obj);
void weaponManager(struct Object *obj);
void camera_race_start(s32 mode);
void ghost_get_joy(u16 *pressed, u16 *held);
void ghost_set_joy(u16 pressed, u16 held);
void ghost_events_play(struct Object *obj);
void pad_read_steer(struct Pad *pad);
void pad_read_pitch(struct Pad *pad);
void pad_clear(struct Pad *pad);
void racer_invincible_update(struct Object *obj, struct Racer *racer);
void player_wobble_update(struct Object *obj, struct Racer *racer);
void player_engine_sound_local(struct Object *obj, struct Racer *racer);
void player_engine_sound_remote(struct Object *obj, struct Racer *racer);
void player_resolve_edges(struct Object *obj, struct Racer *racer);
void planeControl(struct Object *obj, struct Racer *racer, struct Pad *pad);

/* The prototype does not limit z. A negative z counts as a large one here. */
#ifdef VERSION_PROTO
#define SPRAY_LIMIT(part)
#else
#define SPRAY_LIMIT(part)                                                               \
    if ((u32)part->z > 0x60000) {                                                       \
        part->z = 0x60000;                                                              \
        part->life = 3;                                                                 \
    } else if ((u32)part->z > 0x50000) {                                                \
        part->life = 4;                                                                 \
    } else if ((u32)part->z > 0x40000) {                                                \
        part->life = 5;                                                                 \
    }
#endif

/* One drop of the water, dust, ... that a plane near the ground throws up */
#define SPRAY_DROP(part, x, y, z, speed)                                                \
    part = particle_new_reserved();                                                     \
    if (part) {                                                                         \
        part->x = ((s32)rng_a_u16() >> 6) + x;                                          \
        part->y = 0x100;                                                                \
        part->z = ((s32)rng_a_u16() >> 6) + z;                                          \
        part->vx = 0;                                                                   \
        part->vy = (rng_a_u16() >> 9) + speed;                                          \
        part->vz = 0;                                                                   \
        part->life = 8 - (y >> 8);                                                      \
        part->flags = gFloorParticlePictures[racer->floorType] | 0xD10;                 \
        SPRAY_LIMIT(part)                                                               \
    }

static inline void ground_spray(struct Object *obj, struct Racer *racer)
{
    struct Particle *part;
    s32 x, y, z, dx, dy, dz, speed;

    dx = obj->speedX >> 1;
    dy = obj->speedY >> 1;
    dz = obj->speedZ >> 1;
    x = obj->x + dx;
    y = obj->y + ((s16 *)&obj->bob)[1] + dy;
    z = obj->z + dz;
    if (y <= 0x7FF) {
        speed = (dx * dx + dz * dz) >> 12;
        if (speed > 32) {
            SPRAY_DROP(part, x, y, z, speed);
            SPRAY_DROP(part, x, y, z, speed);
        }
    }
}

static inline void racer_leave_battle(struct Object *obj, struct Racer *racer)
{
    s32 index = RACER_INFO(obj)->index;

    RACER_INFO(obj)->state = 3;
    racer = &gRacerData[index];
    racer->outTimer = 30;
    racer->engineState = 0;
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
}

static inline void racer_level_out(struct Object *obj)
{
    obj->yaw -= obj->yaw >> 3;
    obj->pitch += 0x800;
    obj->roll -= obj->roll >> 3;
}

/* Moves the picture of the plane by a random part of a shake that fades by 0.9 twice a frame */
#define SHAKE(shake)                                                                    \
    if (shake) {                                                                        \
        random = rng_a_u16();                                                           \
        offset = shake * random >> 16;                                                  \
        RACER_INFO(obj)->cameraShakeY += offset;                                        \
        shake = (shake * 0xE666) >> 16;                                                 \
        shake = (shake * 0xE666) >> 16;                                                 \
    }

static inline void plane_falling(struct Object *obj, struct Racer *racer)
{
}

/* A plane that was hit is turned to the camera */
static inline s32 hit_camera_angle(struct Object *obj, struct Racer *racer)
{
    switch (racer->hitState) {
    case 2:
    case 3:
        return ram_atan2(gCamera->y - obj->y, 9000);
    }
    return 0;
}

void act_player(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    struct Pad *pad = &gPlayerPads[RACER_INFO(obj)->index];
    s32 scale, sprite, done;
    s32 angle, offset;
    s16 random;

    switch (gGameSetup.mode) {
    case 1:
        if (RACER_INFO(obj)->isGhost) {
            ghost_get_joy(&pad->pressed, &pad->held);
        } else {
            pad->held = gPlayerKeysHeld[RACER_INFO(obj)->index];
            pad->pressed = gPlayerKeysPressed[RACER_INFO(obj)->index];
            ghost_set_joy(pad->pressed, pad->held);
        }
        break;
    default:
        pad->held = gPlayerKeysHeld[RACER_INFO(obj)->index];
        pad->pressed = gPlayerKeysPressed[RACER_INFO(obj)->index];
        break;
    }

    switch (RACER_INFO(obj)->state) {
    case 0:                     /* before the start: the time A is held decides on a boost */
        if (bit_get(pad->held, 0)) {
            if (RACER_INFO(obj)->keyTime < 0xFF)
                RACER_INFO(obj)->keyTime += 2;
        } else {
            RACER_INFO(obj)->keyTime = 0;
        }
        racer->speed = sdiv(0x2BC0000, racer->topSpeed);
        pad_clear(pad);
        planeControl(obj, racer, pad);
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            player_engine_sound_local(obj, racer);
        else
            player_engine_sound_remote(obj, racer);
        if (bit_get(gRaceFlags, 1)) {
            RACER_INFO(obj)->state = 1;
            if ((u16)(RACER_INFO(obj)->keyTime - 10) <= 30)
                player_start_boost(obj, 0, 0, 60, 30, 0);
        }
        break;
    case 1:                     /* flying */
        pad_read_steer(pad);
        pad_read_pitch(pad);
        if (!(RACER_INFO(obj)->flags & RACER_AUTOPILOT))
            player_resolve_edges(obj, racer);
        planeControl(obj, racer, pad);
        if (RACER_INFO(obj)->index == gLocalPlayerIndex && !(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN)))
            ground_spray(obj, racer);
        racer_invincible_update(obj, racer);
        player_wobble_update(obj, racer);
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            player_engine_sound_local(obj, racer);
        else
            player_engine_sound_remote(obj, racer);
        break;
    case 7:
        plane_falling(obj, racer);
        break;
    case -1:
        racer_setup_sprite(obj);
        racer->engineState = 1;
        RACER_INFO(obj)->state = 0;
        break;
    case 5:
        racer->outTimer -= 2;
        if (racer->outTimer <= 0) {
            RACER_INFO(obj)->state = 6;
            racer->outTimer = 0;
        }
        break;
    case 2:                     /* finished or out */
        pad_clear(pad);
        player_resolve_edges(obj, racer);
        planeControl(obj, racer, pad);
        racer_invincible_update(obj, racer);
        player_wobble_update(obj, racer);
        player_engine_sound_remote(obj, racer);
        if ((RACER_INFO(obj)->flags & RACER_FINISHED) && !(RACER_INFO(obj)->flags & (RACER_LOOP | RACER_ROLL | RACER_BOOST | RACER_HIT | RACER_HIT_SPIN)))
            racer_ai_drive(obj);
        else if ((RACER_INFO(obj)->flags & RACER_OUT) && !(RACER_INFO(obj)->flags & (RACER_LOOP | RACER_ROLL | RACER_BOOST | RACER_HIT | RACER_HIT_SPIN)))
            racer_leave_battle(obj, racer);
        break;
    case 3:                     /* spins away, smaller and smaller */
        obj->speedX = 0;
        obj->speedY = 0;
        obj->speedZ = 0;
        racer->outTimer -= 2;
        if (racer->outTimer >= 0) {
            racer_level_out(obj);
            racer_level_out(obj);
            scale = char_info(gGameSetup.character[RACER_INFO(obj)->index])->scale * ((racer->outTimer * 0x888) >> 8) >> 8;
            sprite = obj->sprite;
            gSprites[sprite].scale = scale;
            done = 0;
            while (!done) {
                sprite = gSpriteNext[sprite];
                if (sprite == NO_SPRITE)
                    done = 1;
                else if (bit_get(gSprites[sprite].flags, SPRITE_SHADOW))
                    gSprites[sprite].scale = scale;
            }
        } else {
            obj_remove_vector_hit(obj);
            obj_destroy_sprite(obj);
            RACER_INFO(obj)->state = 4;
            racer->outTimer = 30;
#ifndef VERSION_PROTO
            if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                camera_race_start(7);
#endif
        }
        break;
    case 6:
        pad_read_steer(pad);
        pad_read_pitch(pad);
        obj->yaw += pad->pitch;
        obj->pitch += pad->steer;
        break;
    }

    RACER_INFO(obj)->isAudible = 0;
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
    RACER_INFO(obj)->flags &= ~(RACER_ON_ROUTE | RACER_AIMED_AT);
    OBJ_TOUCHED(obj) = NULL;
    if (RACER_INFO(obj)->flags & RACER_SHAKE) {
        if ((s16)(RACER_INFO(obj)->hitShakeTimer - 2) <= 0) {
            RACER_INFO(obj)->hitShakeTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_SHAKE;
            racer->shaking = 0;
        } else {
            RACER_INFO(obj)->hitShakeTimer -= 2;
        }
    }
    if (RACER_INFO(obj)->flags & RACER_FLASH)
        racer_flash_update(obj);
    if (RACER_INFO(obj)->state == 1) {
        if (!RACER_INFO(obj)->isGhost) {
            if ((u16)RACER_INFO(obj)->item == 0 && bit_get(pad->held, 1))
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
            else if ((u16)RACER_INFO(obj)->item != 0 && bit_get(pad->pressed, 1))
                RACER_INFO(obj)->flags |= RACER_USE_ITEM;
        }
        weaponManager(obj);
        if (RACER_INFO(obj)->pellets <= 5) {
            if (RACER_INFO(obj)->pelletTimer == 0) {
                RACER_INFO(obj)->pelletTimer = 30;
            } else {
                RACER_INFO(obj)->pelletTimer -= 2;
                if (RACER_INFO(obj)->pelletTimer <= 0) {
                    RACER_INFO(obj)->pelletTimer = 0;
                    RACER_INFO(obj)->pellets++;
                }
            }
        }
        if (racer->hitState == 2 || racer->hitState == 3)
            angle = ram_atan2(gCamera->y - obj->y, 9000);
        else
            angle = 0;
        RACER_INFO(obj)->cameraYaw = racer->noseView + angle;
        RACER_INFO(obj)->cameraShakeY = 0;
        if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
            SHAKE(racer->hitShake);
            SHAKE(racer->floorShake);
        }
    } else if (RACER_INFO(obj)->state == 7) {
        obj->speedY -= 100;
    }
    if (RACER_INFO(obj)->isGhost) {
        racer_pal_pulse_update(obj);
        ghost_events_play(obj);
    }
}
