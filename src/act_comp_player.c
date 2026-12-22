/* The computer racers */
#include "racer.h"

void comp_start_invincible(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 index = info->index;
    struct AiRacer *ai;
    s32 bonus = 0x10000 / 7;

    bonus *= gGameSetup.currentPlace[index];
    info->invincibleTimer = ((bonus * 300) >> 16) + 300;
    info->flags |= RACER_INVINCIBLE;
    ai = &gAiRacers[index];
    ai->engineState = 6;
    racer_pal_pulse_reset(obj);
}

void comp_start_boost(struct Object *obj, s32 a, s32 b, s32 c)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];

    ai->boostState = 1;
    RACER_INFO(obj)->flags |= RACER_BOOST | RACER_BOOST_HOLDS;
    ai->trailTimer = 0;
    ai->boostBase = a;
    ai->boostExtra = b;
    ai->boostShort = c;
    ai->trailKind = 0;
}

void comp_on_hit(struct Object *obj)
{
    struct AiRacer *ai;

#ifdef VERSION_PROTO
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 0x7F, 0x10000, 2, 4, 0);
#else
    gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 0x3F, 0x10000, 2, 4, 0);
#endif
    if (RACER_INFO(obj)->flags & RACER_INVINCIBLE)
        return;
    racer_flash_palette(obj);
    if (!(RACER_INFO(obj)->flags & (RACER_BEATEN | RACER_HIT | RACER_HIT_SPIN | RACER_WOBBLE))) {
        ai = &gAiRacers[RACER_INFO(obj)->index];
        RACER_INFO(obj)->flags |= RACER_SHAKE;
        RACER_INFO(obj)->hitShakeTimer = 20;
        ai->shaking = 0;
        if (ai->speed > ai->hitSpeed)
            ai->speed = ai->hitSpeed;
    }
}

void free_comp_player(struct Object *obj)
{
    gAiRacers[RACER_INFO(obj)->index].engineState = 0;
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
}

void comp_finish(struct Object *obj)
{
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
    RACER_INFO(obj)->flags |= RACER_FINISHED;
}

s32 comp_hit(struct Object *obj, s32 attacker, s32 spin)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    s32 hit = 0;
    s32 gravity, time;

    if (!(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE))) {
        if (!spin) {
            RACER_INFO(obj)->flags |= RACER_HIT;
            ai->hitStage = 0;
        } else {
            RACER_INFO(obj)->flags |= RACER_HIT_SPIN;
            gravity = -10;
            time = (ai->minY - obj->y) * gravity;
            time = sdiv(isqrt(time * 2) << 8, 10);
            ai->spinPitchSpeed = sdiv(0x1800000, time);
            if (rng_b_u16() & 1)
                ai->spinPitchSpeed = -ai->spinPitchSpeed;
        }
        ai->engineState = 3;
        hit = 1;
    }
    if (ai->boostState)
        ai->boostState = 3;
    return hit;
}
