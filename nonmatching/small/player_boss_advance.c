/* Moves the plane of the champion fights by its speed. The instructions are those of the ROM; three variables are in
 * other registers (boss r4, cosine r5, step r6 in the ROM), and the speed is doubled a little earlier there. */
#include "object.h"
#include "act_player_boss.h"

/* as boss_glide in src/act_comp_boss.c */
static inline void glide(struct PlayerBoss *boss, s32 heading, s32 step)
{
    s32 cos, sin;

    step = step * 1480 >> 16;
    cos = (s16)cos_fx((s16)heading);
    sin = (s16)sin_fx((s16)heading);
    boss->x += sin * step >> 12;
    boss->z += cos * step >> 12;
}

void player_boss_advance(struct Object *obj, struct PlayerBoss *boss)
{
    glide(boss, boss->heading, boss->speed * 2);
}
