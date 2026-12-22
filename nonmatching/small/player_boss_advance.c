/* Moves the plane of the champion fights by its speed. Only the registers differ: the ROM has boss in r4, c in r5 and
 * speed in r6, and loads boss->speed to another register than its double. */
#include "object.h"
#include "act_player_boss.h"

void player_boss_advance(struct Object *obj, struct PlayerBoss *boss)
{
    s32 speed = boss->speed * 2;
    s32 heading, c, s;

    speed *= 1480;
    heading = (s16)boss->heading;
    c = (s16)cos_fx(heading);
    s = (s16)sin_fx(heading);
    speed >>= 16;
    boss->x += s * speed >> 12;
    boss->z += c * speed >> 12;
}
