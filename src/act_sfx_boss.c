/* Measures how far the opponent is, for the volume of its engine */
#include "boss.h"

void act_sfx_boss(struct Object *obj)
{
    struct Object *player = gRacerObjects[gLocalPlayerIndex];
    struct Object *boss = gRacerObjects[1];
    s32 dx = (boss->x - player->x) >> 8;
    s32 dy = (boss->y - player->y) >> 8;
    s32 dz = (boss->z - player->z) >> 8;
    s32 distance = dx * dx + dy * dy + dz * dz;

    if (distance <= 0xFFFF) {
        BOSS_DISTANCE(boss) = distance;
        RACER_INFO(boss)->isAudible = 1;
    }
}

void free_sfx_boss(struct Object *obj)
{
}
