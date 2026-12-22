/* The planes flown by the players */
#include "racer.h"

s32 racer_item_level(struct Object *obj)
{
    s32 level;

    if (gGameSetup.mode == 5) {
        level = gGameSetup.unk30[RACER_INFO(obj)->index];
        if (level) {
            level += (RACER_INFO(gRacerObjects[gGameSetup.unk40[1]])->score - RACER_INFO(obj)->score) >> 1;
            if (level > 7)
                level = 7;
        }
        return level;
    }
    if (gGameSetup.mode == 1)
        return 0;
    return gGameSetup.unk30[RACER_INFO(obj)->index];
}

void player_start_boost(struct Object *obj, s32 a, s32 b, s32 c, s32 d, s32 e)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct Racer *racer = &gRacerData[info->index];
    struct Pad *pad;

    if (racer->hitState == 2 || racer->hitState == 3 || racer->boostState == 1)
        return;
    if (info->index == gLocalPlayerIndex)
        gamesfx_play(0x8C, 0xB4, 0x10000, 1, 10, 0);
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        gamesfx_play_voice(obj, 11, 1);
    racer->boostState = 1;
    racer->unk28 = 20;
    racer->unk38 = b;
    racer->unk3C = a;
    racer->unk40 = 0;
    racer->unk44 = c;
    racer->unk48 = d;
    racer->unk50 = 0;
#ifndef VERSION_PROTO
    racer->engineState = 1;
#endif
    info = RACER_INFO(obj);
    info->flags = (info->flags & ~0xC00) | 0x1000040;
    info->unk5A = 0;
    pad = &gPlayerPads[info->index];
    if (e) {
        if (pad->held & 1)
            racer->unk4C = 2;
        else
            racer->unk4C = 1;
    } else {
        racer->unk4C = 0;
    }
}

void music_volume_set_70(void)
{
    sound_set_music_volume(70);
}

void ghost_booster_blue(struct Object *obj, s32 a, s32 b, s32 c, s32 d)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];

    if (racer->hitState == 2 || racer->hitState == 3)
        return;
    if (a == -1)
        racer->unk78 = b;
    racer->boostState = 1;
    racer->unk28 = 20;
    racer->unk38 = c;
    racer->unk44 = d;
    racer->unk3C = 1;
    racer->unk40 = 1;
    racer->unk4C = 0;
    racer->unk50 = 0;
    RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~0xC00) | 0x1000040;
    RACER_INFO(obj)->unk5A = 0;
}

s32 point_line_distance(s32 x, s32 z, s32 lineX, s32 lineZ, s32 dirX, s32 dirZ)
{
    s32 square, scale, nx, nz;

    square = dirX * dirX + dirZ * dirZ; square <<= 8;
    if (square < 0)
        square = -square;
    scale = div(isqrt(square), 0x1000000);
nx = dirX * scale >> 8; nz = dirZ * scale >> 8;
    return (nx * z - nz * x + lineX * nz - lineZ * nx) >> 12;
}

void player_resolve_edges(struct Object *obj, struct Racer *racer)
{
    racer->unk14 = 0;
    while (player_track_edges(obj, racer))
        ;
}
