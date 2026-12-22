/* Moves the plane of the champion fights by its speed. Only the registers differ: the ROM loads boss->speed to another
 * register than its double and extends the cosine later. */
#include "object.h"
#include "act_player_boss.h"

/* as boss_glide in src/act_comp_boss.c */
static inline void glide(struct PlayerBoss *boss, s32 heading, s32 step)
{
    s16 cos = cos_fx((s16)heading);
    s16 sin = sin_fx((s16)heading);

    boss->x += sin * step >> 12;
    boss->z += cos * step >> 12;
}

void player_boss_advance(struct Object *obj, struct PlayerBoss *boss)
{
    glide(boss, boss->heading, boss->speed * 2 * 1480 >> 16);
}
