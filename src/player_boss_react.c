/* The player as a boss: invincible for five seconds, and what the plane touches */
#include "racer.h"
#include "weapon.h"
#include "act_player_boss.h"
#include "boss.h"

/* The energy lost to a shot of the boss */
#define BOSS_SHOT_DAMAGE 0x2666

extern s32 weaponbossAllocate(struct Object *obj);
extern void player_boss_on_hit(struct Object *obj, struct Object *other);

void react_player_boss(struct Object *obj, struct Object *other)
{
    struct Object *icon;
#ifndef VERSION_PROTO
    u32 flags;
    struct RacerItems *items;
#endif

    switch (other->class) {
    case 0xF:
        if (weaponbossAllocate(obj) && RACER_ITEMS(obj)->flags & 1) {
            icon = obj_new(0x21);
            icon->x = other->x;
            icon->y = other->y;
            icon->z = other->z;
            ((struct Object **)icon->data)[4] = obj;
            obj_initialise(icon, 0);
        }
        break;
    case 0x2B:
        player_boss_on_hit(obj, other);
        break;
    case 0x38:
#ifdef VERSION_PROTO
        if (!(RACER_INFO(obj)->flags >> BIT_OF(RACER_INVINCIBLE) & 1)) {
            gPlayerBossAi.hitSpeed = gPlayerBossAi.climb;
            gPlayerBossAi.engineState = 5;
            gPlayerBossAi.hit = 1;
            gPlayerBossAi.hitPhase = 0;
            gPlayerBossAi.climb = 0;
            gPlayerBossAi.hitAccel = -5;
            RACER_INFO(obj)->flags |= RACER_HIT;
            RACER_INFO(obj)->energy -= BOSS_SHOT_DAMAGE;     /* BOSS_HEALTH */
        }
#else
        items = RACER_ITEMS(obj);
        flags = items->flags;
        if (!(flags & 0x1000)) {
            BOSS_HEALTH(obj) -= BOSS_SHOT_DAMAGE;
            if (BOSS_HEALTH(obj) <= 0) {
                struct PlayerBoss *boss = &gPlayerBossAi;

                items->flags = flags | 0x4000000;
                boss->fallAccel = 0;
                boss->fallSpeed = 0;
                boss->fallTimer = 0;
                boss->climb = 0;
                boss->engineState = 5;
            } else {
                gPlayerBossAi.hitSpeed = gPlayerBossAi.climb;
                gPlayerBossAi.engineState = 5;
                gPlayerBossAi.hit = 1;
                gPlayerBossAi.hitPhase = 0;
                gPlayerBossAi.climb = 0;
                gPlayerBossAi.hitAccel = -5;
                items->flags |= 0x80;
            }
        }
#endif
        break;
    }
}

void player_boss_start_invincible(struct Object *obj)
{
    RACER_INFO(obj)->invincibleTimer = 300;
    RACER_INFO(obj)->flags |= RACER_INVINCIBLE;
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        music_play_jingle(0x10, 300);
    racer_pal_pulse_reset(obj);
}
