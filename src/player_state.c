/* Keys of the players, invincibility, hits, finishing */
#include "racer.h"

#define KEY_BIT_RIGHT 4
#define KEY_BIT_LEFT 5
#define KEY_BIT_UP 6
#define KEY_BIT_DOWN 7

void pad_read_steer(struct Pad *pad)
{
    u16 keys = pad->held;

    if (bit_get(keys, KEY_BIT_LEFT))
        pad->steer = -0x100;
    else if (bit_get(keys, KEY_BIT_RIGHT))
        pad->steer = 0x100;
    else
        pad->steer = 0;
}

void pad_read_pitch(struct Pad *pad)
{
    u16 keys = pad->held;

    if (bit_get(keys, KEY_BIT_UP))
        pad->pitch = -0x100;
    else if (bit_get(keys, KEY_BIT_DOWN))
        pad->pitch = 0x100;
    else
        pad->pitch = 0;
}

void pad_clear(struct Pad *pad)
{
    pad->held = 0;
    pad->pressed = 0;
    pad->steer = 0;
    pad->pitch = 0;
}

void racer_start_invincible(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 index = info->index;
    struct Racer *racer = &gRacerData[index];
    s32 level = racer_item_level(obj);
    s32 bonus = 0x10000 / 7;

    bonus *= level;
    info->invincibleTimer = ((bonus * 300) >> 16) + 300;
    info->flags |= RACER_INVINCIBLE;
    if (index == gLocalPlayerIndex)
        music_play_jingle(16, info->invincibleTimer);
    else
        racer->engineState = 12;
    racer_pal_pulse_reset(obj);
}

void racer_invincible_update(struct Object *obj, struct Racer *racer)
{
    struct RacerInfo *info = RACER_INFO(obj);

    if (!(info->flags & RACER_INVINCIBLE))
        return;
    if ((s16)(info->invincibleTimer - 2) > 0) {
        info->invincibleTimer -= 2;
        racer_pal_pulse_update(obj);
        return;
    }
    info->invincibleTimer = 0;
    info->flags &= ~RACER_INVINCIBLE;
    if (info->index != gLocalPlayerIndex)
        racer->engineState = 1;
    racer_pal_pulse_end(obj);
}

void player_wobble_update(struct Object *obj, struct Racer *racer)
{
    struct RacerInfo *info = RACER_INFO(obj);

    if (!(info->flags & RACER_WOBBLE))
        return;
    if ((s16)(info->wobbleTimer - 2) > 0) {
        info->wobbleTimer -= 2;
        return;
    }
    info->wobbleTimer = 0;
    info->flags &= ~RACER_WOBBLE;
    racer->wobbling = 0;
    racer->engineState = 1;
}

void player_on_hit(struct Object *obj)
{
    struct Racer *racer;

    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        gamesfx_play(0xDF, 0x7F, 0x10000, 1, 4, 0);
    else
        gamesfx_play_at(obj->x, obj->y, obj->z, 0xDF, 0x7F, 0x10000, 2, 4, 0);
    if (RACER_INFO(obj)->flags & RACER_INVINCIBLE)
        return;
    racer_flash_palette(obj);
    if (!(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_WOBBLE))) {
        racer = &gRacerData[RACER_INFO(obj)->index];
        RACER_INFO(obj)->flags |= RACER_SHAKE;
        RACER_INFO(obj)->hitShakeTimer = 20;
        racer->shaking = 0;
        if (racer->speed > racer->hitSpeed)
            racer->speed = racer->hitSpeed;
    }
    if (gGameSetup.mode == 6)
        racer_take_damage(obj, 0xCCC);
}

void free_player(struct Object *obj)
{
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
}

void racer_finish(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];

    racer->engineState = 0;
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
    RACER_INFO(obj)->flags |= RACER_FINISHED;
    RACER_INFO(obj)->state = 2;
    if (racer->boostState)
        racer->boostState = 4;
}

void racer_battle_out(struct Object *obj)
{
    RACER_INFO(obj)->flags |= RACER_OUT;
    RACER_INFO(obj)->item = 0;
    RACER_INFO(obj)->state = 2;
}

void racer_finish_alt(struct Object *obj)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];

    racer->engineState = 0;
    gamesfx_stop(&RACER_INFO(obj)->engineSfx);
    RACER_INFO(obj)->flags |= RACER_REMOVED;
    RACER_INFO(obj)->state = 3;
    RACER_INFO(obj)->item = 0;
    obj_remove_vector_hit(obj);
    obj_destroy_sprite(obj);
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        obj_initialise(obj_new(0x2A), 8);
}
