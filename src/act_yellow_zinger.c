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
    *(struct Object **)&zinger->unk90 = obj;
    if (gYellowZingerCount > 9)
        destroy_yellow_zinger(gYellowZingers[0], NULL);
    gYellowZingers[gYellowZingerCount++] = zinger;
    RACER_INFO(obj)->flags &= ~0xC00;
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
        YELLOW_ZINGER(obj)->unk50 = 0;
    else
        YELLOW_ZINGER(obj)->unk50 = 60;
    YELLOW_ZINGER(obj)->hits = 3;
}

void react_yellow_zinger(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER || other->class == CLASS_COMPUTER) {
        destroy_yellow_zinger(obj, other);
        if (RACER_INFO(other)->index == gLocalPlayerIndex && gGameSetup.phase == 7)
            gamesfx_play(0x135, 150, 0x10000, 1, 10, 0);
        else
            gamesfx_play_at(obj->x, obj->y, obj->z, 0x135, 150, 0x10000, 2, 10, 0);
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
