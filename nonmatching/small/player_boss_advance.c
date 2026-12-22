#include "object.h"
#include "act_player_boss.h"
#define DO(x) do { x; } while (0)
void player_boss_advance(struct Object *obj, struct PlayerBoss *boss)
{
    s16 speed;
    s32 d;
    s32 heading;
    s32 c, s;

    d = boss->speed * 2;
    DO(d = d * 1480);
    heading = (s16)boss->heading;
    c = (s16)cos_fx(heading);
    s = (s16)sin_fx(heading);
    speed = d >> 16;
    DO(boss->x += speed * s >> 12);
    DO(boss->z += speed * c >> 12);

}
