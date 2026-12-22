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
