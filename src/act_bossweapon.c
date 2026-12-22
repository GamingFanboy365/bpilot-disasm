/* The shot of a boss */
#include "racer.h"
#include "weapon.h"

extern u32 grid_span_mask_veneer(s32 lo, s32 hi, s32 areaMin, s32 areaSize);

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

void act_bossweapon(struct Object *obj)
{
    s32 sprite = obj->sprite;
    struct Object *racer;

    switch (BOSS_SHOT(obj)->state) {
    case 0:         /* growing in front of the boss */
        gSprites[sprite].scale += gBossShotGrowth[BOSS_SHOT(obj)->kind][1] * 4;
        racer = gRacerObjects[BOSS_SHOT(obj)->racer];
        obj->speedX = racer->speedX;
        obj->speedY = SPEED(racer)->y;
        obj->speedZ = SPEED(racer)->z;
        if (gSprites[sprite].scale >= gBossShotGrowth[BOSS_SHOT(obj)->kind][0]) {
            BOSS_SHOT(obj)->state = 1;
            BOSS_SHOT(obj)->safeTimer = 20;
            BOSS_SHOT(obj)->x = obj->x;
            BOSS_SHOT(obj)->y = obj->y;
            BOSS_SHOT(obj)->z = obj->z;
            obj->prevX = obj->startX = obj->x;
            obj->prevY = obj->startY = obj->y;
            obj->prevZ = obj->startZ = obj->z;
            obj_set_hitbox(obj, gBossShotRadius[BOSS_SHOT(obj)->kind], 0, 0, 0x400);
            obj_add_vector_hit(obj);
            if (BOSS_SHOT(obj)->racer == gLocalPlayerIndex && gGameSetup.phase == 7)
                gamesfx_play(0x89, 127, 0x10000, 1, 10, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0x89, 127, 0x10000, 2, 10, 0);
        }
        break;
    case 1: {       /* flying, with a wobble around the straight line */
        s32 wx, wy, wz;

        if (BOSS_SHOT(obj)->wobble <= 0xFF)
            BOSS_SHOT(obj)->wobble += 8;
        BOSS_SHOT(obj)->x += BOSS_SHOT(obj)->speedX;
        BOSS_SHOT(obj)->z += BOSS_SHOT(obj)->speedZ;
        wx = BOSS_SHOT(obj)->radius[0] * (s16)sin_fx((s16)(BOSS_SHOT(obj)->angle * BOSS_SHOT(obj)->frequency[0])) >> 4;
        wy = BOSS_SHOT(obj)->radius[1] * (s16)sin_fx((s16)(BOSS_SHOT(obj)->angle * BOSS_SHOT(obj)->frequency[1])) >> 4;
        wz = BOSS_SHOT(obj)->radius[2] * (s16)cos_fx((s16)(BOSS_SHOT(obj)->angle * BOSS_SHOT(obj)->frequency[2])) >> 4;
        wx = wx * BOSS_SHOT(obj)->wobble >> 8;
        wy = wy * BOSS_SHOT(obj)->wobble >> 8;
        wz = wz * BOSS_SHOT(obj)->wobble >> 8;
        wx = wx * BOSS_SHOT(obj)->cos >> 12;
        wz = wz * BOSS_SHOT(obj)->sin >> 12;
        obj->speedX = BOSS_SHOT(obj)->x + wx - obj->x;
        obj->speedY = BOSS_SHOT(obj)->y + wy - obj->y;
        obj->speedZ = BOSS_SHOT(obj)->z + wz - obj->z;
        BOSS_SHOT(obj)->angle += 2;
        if (obj->y + obj->speedY < 600)
            obj->speedY = 600 - obj->y;
        if (BOSS_SHOT(obj)->safeTimer) {
            s32 timer = BOSS_SHOT(obj)->safeTimer - 2;

            if (timer == 0)
                OBJ_TOUCHED(obj) = NULL;
            BOSS_SHOT(obj)->safeTimer = timer;
        }
        if (BOSS_SHOT(obj)->lifetime > 0) {
            BOSS_SHOT(obj)->lifetime -= 2;
            if (BOSS_SHOT(obj)->lifetime <= 0)
                bossweapon_explode(obj, NULL);
        }
        break;
    }
    case 2:         /* exploded */
        if (gAnims[gSprites[sprite].anim & 0x7FFF].flags & 1) {
            obj_free(obj);
            gBossShotCount--;
            return;
        }
        break;
    }
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = *(s32 *)&obj->z;      /* the cast keeps the order of the ROM */
    obj->prevX = obj->startX;
    obj->prevY = obj->startY;
    obj->prevZ = obj->startZ;
    obj->x = obj->prevX + obj->speedX;
    obj->y = obj->prevY + obj->speedY;
    obj->z = obj->prevZ + obj->speedZ;
    obj_update_sweep_box(obj);
    if (BOSS_SHOT(obj)->state == 1) {
        if (gGameSetup.phase == 7) {
            if (gBossShotSounds[BOSS_SHOT(obj)->kind] != -1) {
                struct Object *player;
                s32 dx, dy, dz;
                u32 distance;

                BOSS_SHOT(obj)->gridX = grid_span_mask_veneer(obj->x - 0x5000, obj->x + 0x5000, gAreaMinX, gAreaSizeX);
                BOSS_SHOT(obj)->gridZ = grid_span_mask_veneer(obj->z - 0x5000, obj->z + 0x5000, gAreaMinZ, gAreaSizeZ);
                player = gRacerObjects[gLocalPlayerIndex];
                if (BOSS_SHOT(obj)->gridX & player->gridX && BOSS_SHOT(obj)->gridZ & player->gridZ) {
                    dx = player->x - obj->x;
                    dy = player->y - obj->y;
                    dz = player->z - obj->z;
                    distance = (dx * dx + dy * dy + dz * dz) >> 12;
                    BOSS_SHOT(obj)->distance = distance;
                    if (distance <= 0x8000 && gBossShotSfxOwner == -1) {
                        s32 sound = gBossShotSounds[BOSS_SHOT(obj)->kind];
                        gBossShotSfxOwner = BOSS_SHOT(obj)->id;
                        BOSS_SHOT(obj)->sfx = gamesfx_play_cb(bossweapon_sfx_vol_cb, bossweapon_sfx_pitch_cb, obj, sound,
                                                              gBossShotVolume[BOSS_SHOT(obj)->kind], gBossShotPitch[BOSS_SHOT(obj)->kind], 2, 10, 0);
                    } else if (distance > 0x8000) {
                        if (BOSS_SHOT(obj)->id == gBossShotSfxOwner) {
                            gBossShotSfxOwner = -1;
                            gamesfx_stop(&BOSS_SHOT(obj)->sfx);
                        }
                    }
                } else {
                    if (BOSS_SHOT(obj)->id == gBossShotSfxOwner) {
                        gBossShotSfxOwner = -1;
                        gamesfx_stop(&BOSS_SHOT(obj)->sfx);
                    }
                }
            }
        } else if (BOSS_SHOT(obj)->id == gBossShotSfxOwner) {
            gBossShotSfxOwner = -1;
            gamesfx_stop(&BOSS_SHOT(obj)->sfx);
        }
        if (RACER_INFO(gRacerObjects[BOSS_SHOT(obj)->racer])->state != 3)
            bossweapon_explode(obj, NULL);
    }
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
