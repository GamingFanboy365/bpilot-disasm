/* Lightning strikes the other racers */
#include "racer.h"
#include "weapon.h"

extern vu32 gRaceFlags;         /* bit 12: the palette is white */
extern vu32 gPalDirty;
extern s32 boss_take_hit(struct Object *obj, s32 attacker, s32 damage);

/* Object.data */
struct Lightning {
    /* 00 */ s32 state;
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 struck[3];     /* sounds of the three flashes started */
};
#define LIGHTNING(obj) ((struct Lightning *)(obj)->data)

void weapon_cast_lightning(struct Object *obj)
{
    struct Object *lightning = obj_new(0x24);

    LIGHTNING(lightning)->owner = RACER_INFO(obj)->index;
    obj_initialise(lightning, 0);
}

void init_lightning(struct Object *obj)
{
    obj->flags = 1;
}

#ifdef VERSION_PROTO
#define LIGHTNING_DAMAGE 0x2666
#else
#define LIGHTNING_DAMAGE 3000
#endif

/* Three flashes, then everybody but the owner is hit */
void act_lightning(struct Object *obj)
{
    struct Object *owner = gRacerObjects[LIGHTNING(obj)->owner];
    struct Object *racer, *spark, *victim;
    vu32 *flags;
    s32 i, hit;

    if (LIGHTNING(obj)->timer >= 0 && LIGHTNING(obj)->timer <= 8) {
        if (!LIGHTNING(obj)->struck[0]) {
            gamesfx_play(0xC2, 127, 0x10000, 1, 8, 0);
            LIGHTNING(obj)->struck[0] = 1;
        }
        flags = &gRaceFlags;
        *flags |= 0x1000;
    } else if (LIGHTNING(obj)->timer >= 16 && LIGHTNING(obj)->timer <= 20) {
        if (!LIGHTNING(obj)->struck[1]) {
            gamesfx_play(0xC3, 127, 0x10000, 1, 4, 0);
            LIGHTNING(obj)->struck[1] = 1;
        }
        flags = &gRaceFlags;
        *flags |= 0x1000;
    } else if (LIGHTNING(obj)->timer >= 24 && LIGHTNING(obj)->timer <= 26) {
        if (!LIGHTNING(obj)->struck[2]) {
            gamesfx_play(0xC4, 127, 0x10000, 1, 2, 0);
            LIGHTNING(obj)->struck[2] = 1;
        }
        flags = &gRaceFlags;
        *flags |= 0x1000;
    } else {
        flags = &gRaceFlags;
        *flags &= ~0x1000;
    }
    gPalDirty = 0xFFFF;
    LIGHTNING(obj)->timer += 2;
    if (LIGHTNING(obj)->timer < 30)
        return;
    if (gGameSetup.mode == 3) {
        racer = gRacerObjects[1];
        spark = obj_new(0x26);
        ((s32 *)spark->data)[1] = RACER_INFO(racer)->index;
        obj_initialise(spark, 0);
        gamesfx_play_at(racer->x, racer->y, racer->z, 0xC1, 127, 0x10000, 1, 10, 0);
        boss_take_hit(racer, LIGHTNING(obj)->owner, 0x4000);
        obj_free(obj);
    } else {
        victim = NULL;
        for (i = 0; i < gGameSetup.racerCount; i++) {
            racer = gRacerObjects[gGameSetup.ranking.order[i]];
            if (RACER_INFO(racer)->index != LIGHTNING(obj)->owner && !(RACER_INFO(racer)->flags & RACER_INVINCIBLE)) {
                if (racer->class == CLASS_PLAYER) {
                    hit = player_hit_spin(racer, LIGHTNING(obj)->owner, 0, 1);
                    if (hit && RACER_INFO(racer)->index == gLocalPlayerIndex) {
                        spark = obj_new(0x26);
                        ((s32 *)spark->data)[1] = RACER_INFO(racer)->index;
                        obj_initialise(spark, 0);
                        gamesfx_play(0xC1, 127, 0x10000, 1, 10, 0);
                    }
                    if (gGameSetup.mode == 6 && hit)
                        racer_take_damage(racer, LIGHTNING_DAMAGE);
                } else if (racer->class == CLASS_COMPUTER) {
                    hit = comp_hit(racer, LIGHTNING(obj)->owner, 1);
                } else {
                    hit = 0;
                }
                if (hit)
                    voice_hit_victim(owner, racer);
                RACER_INFO(racer)->flags |= RACER_WOBBLE;
                RACER_INFO(racer)->wobbleTimer = 300;
                victim = racer;
            }
        }
        if (RACER_INFO(owner)->index == gLocalPlayerIndex)
            music_play_jingle(0x14, 300);
        if (victim)
            voice_hit_attacker(owner, victim);
        obj_free(obj);
    }
}
