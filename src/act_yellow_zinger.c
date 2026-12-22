/* The yellow zinger stays where it was dropped */
#include "racer.h"
#include "weapon.h"

extern u32 grid_span_mask_veneer(s32 lo, s32 hi, s32 areaMin, s32 areaSize);
extern void player_start_boost(struct Object *obj, s32 a, s32 b, s32 c, s32 d, s32 e);

void yellow_zinger_reset(void)
{
    s32 i;

    for (i = 0; i < 10; i++)
        gYellowZingers[i] = 0;
    gYellowZingerNextId = 0;
    gYellowZingerCount = 0;
}

s32 yellow_zinger_sfx_pitch_cb(struct Object *obj)
{
    return sfx_doppler(gRacerObjects[gLocalPlayerIndex], obj, 0x10000);
}

s32 zinger_yellow_volume(struct Object *obj)
{
    return (0x10000 - YELLOW_ZINGER(obj)->distance) * 127 >> 16;
}

/* It explodes; with other, a racer it has hit, the explosion moves with it */
void destroy_yellow_zinger(struct Object *obj, struct Object *other)
{
    u16 scale;
    s32 i, j;

    YELLOW_ZINGER(obj)->state = 2;
    scale = gSprites[obj->sprite].scale;
    obj_destroy_sprite(obj);
    obj_setup_sprite(obj, 0x3B, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
    gSprites[obj->sprite].scale = scale;
    if (other) {
        obj->speedX = other->speedX;
        obj->speedY = other->speedY;
        obj->speedZ = other->speedZ;
    } else {
        obj->speedX = 0;
        obj->speedY = 0;
        obj->speedZ = 0;
    }
    obj_remove_vector_hit(obj);
    if (gYellowZingerCount > 0) {
        for (i = 0; i < gYellowZingerCount; i++) {
            if (gYellowZingers[i] == obj) {
                for (j = i; j < gYellowZingerCount - 1; j++)
                    gYellowZingers[j] = gYellowZingers[j + 1];
                gYellowZingers[gYellowZingerCount - 1] = NULL;
                i = gYellowZingerCount;
            }
        }
        gYellowZingerCount--;
    }
}

/* Dropped behind the racer; the oldest one goes when there are ten */
void weapon_fire_yellow_zinger(struct Object *obj)
{
    s32 angle = obj->pitch;
    s32 cos = (s16)cos_fx(angle);
    s32 sin = (s16)sin_fx(angle);
    s32 x = sin * 1000;
    s32 z = cos * 1000;
    struct Object *zinger = obj_new(0x15);

    zinger->x = obj->x - (x >> 12);
    zinger->y = obj->y;
    zinger->z = obj->z - (z >> 12);
    obj_initialise(zinger, 0);
    YELLOW_ZINGER(zinger)->owner = RACER_INFO(obj)->index;
    *(struct Object **)&zinger->touched = obj;
    if (gYellowZingerCount > 9)
        destroy_yellow_zinger(gYellowZingers[0], NULL);
    gYellowZingers[gYellowZingerCount++] = zinger;
    RACER_INFO(obj)->flags &= ~RACER_CAUGHT;
    YELLOW_ZINGER(zinger)->id = gYellowZingerNextId++;
    if (gYellowZingerNextId < 0)
        gYellowZingerNextId = 0;
}

void init_yellow_zinger(struct Object *obj)
{
    obj->flags = 1;
    obj_setup_sprite(obj, 0x32, SETUP_PALETTE | SETUP_ANIM | SETUP_SHADOW);
    gSprites[obj->sprite].scale = 8;
    spr_set_shadow_size(obj->sprite);
    YELLOW_ZINGER(obj)->state = 0;
    YELLOW_ZINGER(obj)->timer = 0;
    YELLOW_ZINGER(obj)->angle = 0;
    YELLOW_ZINGER(obj)->wobble = 0;
    YELLOW_ZINGER(obj)->radius[0] = rng_b_u16() >> 12;
    YELLOW_ZINGER(obj)->radius[1] = rng_b_u16() >> 12;
    YELLOW_ZINGER(obj)->radius[2] = rng_b_u16() >> 12;
    YELLOW_ZINGER(obj)->frequency[0] = rng_b_u16() >> 7;
    YELLOW_ZINGER(obj)->frequency[1] = rng_b_u16() >> 7;
    YELLOW_ZINGER(obj)->frequency[2] = rng_b_u16() >> 7;
    if (gGameSetup.mode != 3)
        YELLOW_ZINGER(obj)->lifetime = 0;
    else
        YELLOW_ZINGER(obj)->lifetime = 60;
    YELLOW_ZINGER(obj)->hits = 3;
}

void act_yellow_zinger(struct Object *obj)
{
    s32 sprite = obj->sprite;
    struct Object *racer;

    switch (YELLOW_ZINGER(obj)->state) {
    case 0:
        gSprites[sprite].scale += 4;
        if (gSprites[sprite].scale < 0x28) {
            racer = gRacerObjects[YELLOW_ZINGER(obj)->owner];
            obj->speedX = racer->speedX;
            obj->speedY = SPEED(racer)->y;
            obj->speedZ = SPEED(racer)->z;
        } else {
            YELLOW_ZINGER(obj)->state = 1;
            YELLOW_ZINGER(obj)->timer = 20;
            obj->speedX = 0;
            obj->speedY = 0;
            obj->speedZ = 0;
            obj->prevX = obj->startX = obj->x;
            obj->prevY = obj->startY = obj->y;
            obj->prevZ = obj->startZ = obj->z;
            YELLOW_ZINGER(obj)->x = obj->x;
            YELLOW_ZINGER(obj)->y = obj->y;
            YELLOW_ZINGER(obj)->z = obj->z;
            obj_set_hitbox(obj, 0x500, 0, 0, 0x400);
            obj_add_vector_hit(obj);
            if (YELLOW_ZINGER(obj)->owner == gLocalPlayerIndex && gGameSetup.phase == 7)
                gamesfx_play(0x89, 127, 0x10000, 1, 10, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0x89, 127, 0x10000, 2, 10, 0);
        }
        break;
    case 1:
        if (YELLOW_ZINGER(obj)->wobble <= 0xFF)
            YELLOW_ZINGER(obj)->wobble += 8;
        YELLOW_ZINGER(obj)->angle += 2;
        if (obj->y + obj->speedY < 600)
            obj->speedY = 600 - obj->y;
        if (YELLOW_ZINGER(obj)->timer) {
            s32 timer = YELLOW_ZINGER(obj)->timer - 2;

            if (timer == 0)
                OBJ_TOUCHED(obj) = NULL;
            YELLOW_ZINGER(obj)->timer = timer;
        }
        if (YELLOW_ZINGER(obj)->lifetime) {
            YELLOW_ZINGER(obj)->lifetime -= 2;
            if (YELLOW_ZINGER(obj)->lifetime <= 0)
                destroy_yellow_zinger(obj, NULL);
        }
        break;
    case 2:
        gSprites[sprite].scale += 8;
        if (gAnims[gSprites[sprite].anim & 0x7FFF].flags & 1) {
            obj_free(obj);
            return;
        }
        break;
    }
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
    spr_set_shadow_size(sprite);
    if (YELLOW_ZINGER(obj)->state == 1 && gGameSetup.phase == 7) {
        YELLOW_ZINGER(obj)->gridX = grid_span_mask_veneer(obj->x - 0x5000, obj->x + 0x5000, gAreaMinX, gAreaSizeX);
        YELLOW_ZINGER(obj)->gridZ = grid_span_mask_veneer(obj->z - 0x5000, obj->z + 0x5000, gAreaMinZ, gAreaSizeZ);
    }
}

#ifdef VERSION_PROTO
#define SFX_HIT 0xB5
#define HIT_VOLUME 127
#else
#define SFX_HIT 0x135
#define HIT_VOLUME 150
#endif

void react_yellow_zinger(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER || other->class == CLASS_COMPUTER) {
        destroy_yellow_zinger(obj, other);
        if (RACER_INFO(other)->index == gLocalPlayerIndex && gGameSetup.phase == 7)
            gamesfx_play(SFX_HIT, HIT_VOLUME, 0x10000, 1, 10, 0);
        else
            gamesfx_play_at(obj->x, obj->y, obj->z, SFX_HIT, HIT_VOLUME, 0x10000, 2, 10, 0);
        return;
    }
    if (other->class == 0x2B) {
        YELLOW_ZINGER(obj)->hits--;
        if (YELLOW_ZINGER(obj)->hits > 0)
            return;
    }
    destroy_yellow_zinger(obj, NULL);
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xD6, 127, 0x10000, 2, 10, 0);
}

void weapon_use_turbo(struct Object *obj)
{
    switch (obj->class) {
    case CLASS_PLAYER:
        player_start_boost(obj, 0, 0, 60, 60, 0);
        break;
    case CLASS_COMPUTER:
        comp_start_boost(obj, 60, 60, 0);
        break;
    }
}
