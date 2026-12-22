/* A barrel thrown by a racer */
#include "racer.h"
#include "weapon.h"

extern const s32 gTntBlastRange[];
extern void gamesfx_hold(s32 time);
extern s32 boss_take_hit(struct Object *obj, s32 attacker, s32 damage);
extern void player_start_boost(struct Object *obj, s32 a, s32 b, s32 c, s32 d, s32 e);

/* Object.data */
struct TntBarrel {
    /* 00 */ s32 state;
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 fall;          /* speed downwards */
    /* 10 */ struct Object *victim;
};
#define TNT_BARREL(obj) ((struct TntBarrel *)(obj)->data)

/* The shadow shrinks with the height */
void init_tnt_barrel(struct Object *obj)
{
    struct Object *racer;
    s32 scale, i;

    obj->flags = 1;
    obj_setup_sprite(obj, 0x49, SETUP_PALETTE | SETUP_ANIM | SETUP_SHADOW);
    i = obj->sprite;
    gSprites[i].scale = 0x28;
    scale = (0x1320 - obj->y) * 30 >> 12;
    if (scale < 0)
        scale = 0;
    do {
        if (gSprites[i].flags >> 7 & 1)
            gSprites[i].scale = scale;
        i = gSpriteNext[i];
    } while (i != 0xFF);
    racer = gRacerObjects[TNT_BARREL(obj)->owner];
    obj->speedX = racer->speedX * 2;
    obj->speedY = racer->speedY;
    obj->speedZ = racer->speedZ * 2;
    TNT_BARREL(obj)->state = 1;
}

/* It falls to the ground, explodes there and hits everybody near, but boosts its owner */
void act_tnt_barrel(struct Object *obj)
{
    s32 sprite = obj->sprite;
    struct Object *owner = gRacerObjects[TNT_BARREL(obj)->owner];
    struct Object *racer;
    s32 i, speedY, range, frame, dx, dz, distance, hit, done, scale;

    switch (TNT_BARREL(obj)->state) {
    case 1:
        speedY = TNT_BARREL(obj)->fall * 2 - 60;
        TNT_BARREL(obj)->fall -= 60;
        obj->speedY = speedY;
        if (obj->y + speedY <= 799) {
            obj->speedY = 800 - obj->y;
            TNT_BARREL(obj)->state = 2;
            scale = gSprites[obj->sprite].scale;
            obj_destroy_sprite(obj);
            obj_setup_sprite(obj, 0x4A, SETUP_PALETTE | SETUP_ANIM | SETUP_OWN_ANIM);
            gSprites[obj->sprite].scale = scale;
            gamesfx_play_at(obj->x, obj->y, obj->z, 0xBE, 127, 0x10000, 2, 10, 0);
            gamesfx_hold(60);
            if (owner->class == CLASS_PLAYER)
                player_start_boost(owner, 0, 0, 60, 60, 0);
            else if (owner->class == CLASS_COMPUTER)
                comp_start_boost(owner, 60, 60, 0);
        }
        break;
    case 2:
        obj->speedX = 0;
        obj->speedY = 0;
        obj->speedZ = 0;
        gSprites[sprite].scale += 8;
        frame = gSprites[sprite].anim & 0x7FFF;
        range = gTntBlastRange[gAnims[frame].frame];
        if (gGameSetup.mode == 3) {
            racer = gRacerObjects[1];
            if (racer->class == CLASS_BATTLE_COMPUTER && RACER_INFO(racer)->state == 3
                && !(TNT_BARREL(obj)->state & 0x4001180))
                boss_take_hit(racer, TNT_BARREL(obj)->owner, 0x2666);
        } else {
            for (i = 0; i < gGameSetup.racerCount; i++) {
                racer = gRacerObjects[gGameSetup.ranking.order[i]];
                if (RACER_INFO(racer)->index == TNT_BARREL(obj)->owner || RACER_INFO(racer)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE | RACER_BEATEN))
                    continue;
                dx = (racer->x - obj->x) >> 8;
                dz = (racer->z - obj->z) >> 8;
                distance = dx * dx + dz * dz;
                if (distance < range) {
                    if (racer->class == CLASS_PLAYER)
                        hit = player_hit_spin(racer, TNT_BARREL(obj)->owner, 0xA28 - range, 0);
                    else if (racer->class == CLASS_COMPUTER)
                        hit = comp_hit(racer, TNT_BARREL(obj)->owner, 0);
                    else
                        hit = 0;
                    if (hit) {
                        voice_hit_victim(owner, racer);
                        TNT_BARREL(obj)->victim = racer;
                        if (gGameSetup.mode == 6)
                            racer_take_damage(racer, 0x2666);
                    }
                }
            }
        }
        if (gAnims[frame].flags & 1) {
            if (TNT_BARREL(obj)->victim)
                voice_hit_attacker(owner, TNT_BARREL(obj)->victim);
            obj_free(obj);
        }
        break;
    }
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    scale = (0x1320 - obj->y) * 30 >> 12;
    if (scale < 0)
        scale = 0;
    done = 0;
    do {
        sprite = gSpriteNext[sprite];
        if (sprite == 0xFF)
            done = 1;
        else if (gSprites[sprite].flags >> 7 & 1)
            gSprites[sprite].scale = scale;
    } while (!done);
}
