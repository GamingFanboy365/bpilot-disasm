/* The player as a boss: invincible for five seconds */
#include "racer.h"
#include "weapon.h"

void player_boss_start_invincible(struct Object *obj)
{
    RACER_INFO(obj)->invincibleTimer = 300;
    RACER_INFO(obj)->flags |= 0x1000;
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        music_play_jingle(0x10, 300);
    racer_pal_pulse_reset(obj);
}
