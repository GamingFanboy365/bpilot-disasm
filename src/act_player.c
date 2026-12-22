/* The planes flown by the players */
#include "racer.h"
#include "gba.h"

#ifdef VERSION_PROTO
#define BLUE_VOLUME 0x7F
#define BUMP_SFX 0x8D
#else
#define BLUE_VOLUME 0xC8
#define BUMP_SFX 0x11A
#endif

s32 racer_item_level(struct Object *obj)
{
    s32 level;

    if (gGameSetup.mode == 5) {
        level = gGameSetup.currentPlace[RACER_INFO(obj)->index];
        if (level) {
            level += (RACER_INFO(gRacerObjects[gGameSetup.ranking.order[0]])->score - RACER_INFO(obj)->score) >> 1;
            if (level > 7)
                level = 7;
        }
        return level;
    }
    if (gGameSetup.mode == 1)
        return 0;
    return gGameSetup.currentPlace[RACER_INFO(obj)->index];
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
    racer->edgeTurn = 0;
    while (player_track_edges(obj, racer))
        ;
}

#define EDGE_LIST(n) ((const struct EdgeList *)gLevelHeaders[gGameSetup.level].edgeLists[n])

void playerInit(void)
{
    const struct Edge *edge1, *edge2;
    s32 count1, count2, i;
    u16 zero;

    zero = 0;
    CpuSet(&zero, gRacerData, CPU_FILL | sizeof(gRacerData) / 2);
    if (gGameSetup.variant != 1) {
        count1 = EDGE_LIST(0)->count;
        edge1 = EDGE_LIST(0)->edges;
        count2 = EDGE_LIST(1)->count;
        edge2 = EDGE_LIST(1)->edges;
    } else {
        count1 = EDGE_LIST(2)->count;
        edge1 = EDGE_LIST(2)->edges;
        count2 = EDGE_LIST(3)->count;
        edge2 = EDGE_LIST(3)->edges;
    }
    for (i = 0; i < count1; i++) {
        gTrackEdgeCells[i].x = grid_span_mask_sorted(edge1[i].x1, edge1[i].x2, gAreaMinX, gAreaSizeX);
        gTrackEdgeCells[i].z = grid_span_mask_sorted(edge1[i].z1, edge1[i].z2, gAreaMinZ, gAreaSizeZ);
    }
    for (i = 0; i < count2; i++) {
        gTrackEdgeCells2[i].x = grid_span_mask_sorted(edge2[i].x1, edge2[i].x2, gAreaMinX, gAreaSizeX);
        gTrackEdgeCells2[i].z = grid_span_mask_sorted(edge2[i].z1, edge2[i].z2, gAreaMinZ, gAreaSizeZ);
    }
}

void player_hit(struct Object *obj, struct Racer *racer, s32 pieces)
{
    struct Particle *part;
    s32 sin, cos, x, z, dx, dz, i, angle, heading, c, s;

    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
        if (rng_a_u16() & 1)
            gamesfx_play_voice(obj, 8, 1);
        else
            gamesfx_play_voice(obj, 7, 1);
    }
    if (racer->boostState) {
        racer->unk78 = 0;
        racer->boostState = 4;
    }
    racer->unk5C = racer->unkE8;
    racer->hitState = 3;
    racer->unkE8 = 0;
    racer->engineState = 7;
    racer->unk58 = -5;
    racer->unk60 = 0;
    racer->unk64 = 0;
    RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags | RACER_HIT) & 0xFFBFB3CF;
    if (!pieces) return; {
        heading = RACER_INFO(obj)->heading;
        cos = (s16)cos_fx(heading);
        sin = (s16)sin_fx(heading);
        x = obj->speedX >> 1;
        z = obj->speedZ >> 1;
        for (i = -4; i < 4; i++) {
            part = particle_new_reserved();
            if (part) {
                angle = (s16)(i << 13);
                c = (s16)cos_fx((s16)angle);
                s = (s16)sin_fx((s16)angle);
                dx = (c * 100) >> 12;
                dz = (s * 100) >> 12;
                part->x = obj->x;
                part->y = obj->y;
                part->z = obj->z;
                part->vx = x + ((cos * dx) >> 12);
                part->vy = dz;
                part->vz = z + ((-sin * dx) >> 12);
                part->life = 40;
                part->flags = 0x529;
            }
        }
    }
}

s32 player_hit_spin(struct Object *obj, s32 attacker, s32 weapon, s32 spin)
{
    struct Racer *racer;
    s32 gravity, time, hit;

    hit = 0;
    if (!(RACER_INFO(obj)->flags & (0x800000 | RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE))) {
        racer = &gRacerData[RACER_INFO(obj)->index];
        if (spin) {
            if (racer->boostState) {
                racer->unk78 = 0;
                racer->boostState = 4;
            }
            racer->unk5C = 0;
            racer->unkE8 = 0;
            racer->unk60 = 0;
            racer->hitState = 4;
            racer->unk58 = -10;
            racer->unk68 = 0;
            time = sdiv(isqrt((racer->minY - obj->y) * racer->unk58 * 2) << 8, 10);
            racer->unk6C = sdiv(0x1800000, time);
            if (rng_b_u16() & 1)
                racer->unk6C = -racer->unk6C;
            racer->engineState = 7;
            RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags | RACER_HIT_SPIN) & 0xFFBFB3CF;
#ifndef VERSION_PROTO
            racer->unkDC = 0;
#endif
        } else {
            player_hit(obj, racer, 0);
        }
        if (weapon)
            racer->hitShake = weapon;
        hit = 1;
    }
    return hit;
}

void player_touch_booster_autopilot(struct Object *obj)
{
    struct Racer *racer;
    const struct AutopilotPath *path;
    const struct Checkpoint *p0, *p1, *p2, *p3;
    s32 level, speed;

    if (gGameSetup.mode == 1 && !RACER_INFO(obj)->isGhost)
        ghost_event_add_autopilot();
    racer = &gRacerData[RACER_INFO(obj)->index];
    if (gGameSetup.variant == 1)
        path = (const struct AutopilotPath *)gLevelHeaders[gGameSetup.level].autopilotPaths[1];
    else
        path = (const struct AutopilotPath *)gLevelHeaders[gGameSetup.level].autopilotPaths[0];
    gAutopilotPointCount = path->count;
    gAutopilotPoints = path->points;
    p0 = &path->points[0];
    p1 = &path->points[1];
    p2 = &path->points[2];
    p3 = &path->points[3];
    racer->curveX[0] = p0->x << 8;
    racer->curveX[1] = p1->x << 8;
    racer->curveX[2] = p2->x << 8;
    racer->curveX[3] = p3->x << 8;
    racer->curveY[0] = p0->y << 8;
    racer->curveY[1] = p1->y << 8;
    racer->curveY[2] = p2->y << 8;
    racer->curveY[3] = p3->y << 8;
    racer->curveZ[0] = p0->z << 8;
    racer->curveZ[1] = p1->z << 8;
    racer->curveZ[2] = p2->z << 8;
    racer->curveZ[3] = p3->z << 8;
    racer->unk1D8 = 0;
    racer->curvePoint = 3;
    RACER_INFO(obj)->flags |= 0x800000;
    racer->unk14C = 0;
    racer->unk15C = obj->pitch;
    racer->unk158 = 0;
    racer->unk160 = 0;
    racer->unk164 = 0;
    racer->unk168 = obj->pitch;
    RACER_INFO(obj)->invincibleTimer = 122;
    RACER_INFO(obj)->flags |= RACER_INVINCIBLE;
    if (RACER_INFO(obj)->index == gLocalPlayerIndex)
        music_play_jingle(27, 122);
    else
        racer->engineState = 12;
    racer_pal_pulse_reset(obj);
    level = racer_item_level(obj);
    speed = 0x8000 / 7;
    speed *= level;
    racer->autopilotSpeed = ((speed * 0xE000) >> 15) + 0x16000;
}

void player_touch_booster_blue(struct Object *obj, struct Object *booster)
{
    struct Racer *racer;

    if (gGameSetup.mode == 1 && !RACER_INFO(obj)->isGhost)
        ghost_event_add_blue(((struct BoosterInfo *)booster->data)->owner, ((struct BoosterInfo *)booster->data)->unk14,
                             booster->pitch, ((struct BoosterInfo *)booster->data)->unkC);
    racer = &gRacerData[RACER_INFO(obj)->index];
    if (racer->hitState == 2 || racer->hitState == 3)
        return;
    if (((struct BoosterInfo *)booster->data)->owner == -1)
        racer->unk78 = ((struct BoosterInfo *)booster->data)->unk14;
    if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
        if (((struct BoosterInfo *)booster->data)->owner == -1) {
#ifdef VERSION_PROTO
            sound_set_music_volume(35);
            gamesfx_play_endcb(music_volume_set_70, 0, 0xE5, 0x7F, 0x10000, 1, -1, 0);
#else
            gamesfx_play(0xE5, 0xAA, 0x10000, 1, -1, 0);
#endif
        }
        else
            gamesfx_play(0xE2, BLUE_VOLUME, 0x12000 + (RACER_INFO(obj)->boostCount << 12), 1, -1, 0);
        gamesfx_play(0x8C, 0x7F, 0x10000, 1, 10, 0);
    }
    racer->boostState = 1;
    racer->unk28 = 20;
    racer->unk38 = booster->pitch;
    racer->unk44 = ((struct BoosterInfo *)booster->data)->unkC;
    racer->unk3C = 1;
    racer->unk40 = 1;
    racer->unk4C = 0;
    racer->unk50 = 0;
    RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~0xC00) | 0x1000040;
    RACER_INFO(obj)->unk5A = 0;
}

void init_player(struct Object *obj)
{
    struct Racer *racer;
    const struct CharInfo *character;
    s32 index;
    u16 zero;
    u32 sprite;

    obj->flags = 1;
    obj->class = CLASS_PLAYER;
    index = RACER_INFO(obj)->index;
    racer = &gRacerData[index];
    character = racer_init_character(obj);
    obj->unk84 = obj->x;
    obj->unk88 = obj->y;
    obj->unk8C = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->speedX = 0;
    obj->speedY = 0;
    obj->speedZ = 0;
    RACER_INFO(obj)->flags = 0;
    obj->unk50 = 0;
    obj->unk48 = 0;
    RACER_INFO(obj)->engineSfx = -1;
    RACER_INFO(obj)->cameraShakeY = 0;
    RACER_INFO(obj)->cameraYaw = 0;
    racer->engineSample = character->unkC;
    racer->rollSample = character->unk10;
    racer->engineState = 0;
    racer->maxVolume = character->maxVolume;
    racer->maxVolume2 = character->maxVolume2;
    obj->pitch = RACER_INFO(obj)->heading;
    RACER_INFO(obj)->unk20 = 0;
    RACER_INFO(obj)->unk24 = 0;
    RACER_INFO(obj)->unk14 = 0;
    RACER_INFO(obj)->unk18 = 0;
    RACER_INFO(obj)->letters = 0;
    RACER_INFO(obj)->pellets = 6;
    RACER_INFO(obj)->unk38 = RACER_INFO(obj)->heading;
    RACER_INFO(obj)->unk1C = 0;
    RACER_INFO(obj)->state = -1;
    RACER_INFO(obj)->energy = 0x10000;
    racer->unk4[0] = 0xEFFFFFFF;
    racer->unk4[1] = 0xEFFFFFFF;
    racer->unk200 = character->throttleCurve;
    racer->unk204 = character->brakeCurve;
    zero = 0;
    CpuSet(&zero, &gPlayerPads[index], CPU_FILL | sizeof(struct Pad) / 2);
    for (sprite = obj->sprite; sprite != NO_SPRITE; sprite = gSpriteNext[sprite]) {
        if (bit_get(gSprites[sprite].flags, SPRITE_SHADOW))
            gSprites[sprite].flags |= 0x400;
    }
    racer->hitSpeed = character->hitSpeed;
    racer->unk1F4 = character->topSpeed;
    racer->unk1FC = sdiv(0x10000000, character->topSpeed);
    racer->unk1F8 = character->cruiseSpeed;
    racer->unk1E4 = character->unk24;
    racer->unk1E8 = character->unk28;
    racer->unk1EC = character->unk2C;
    racer->maxY = character->maxY;
    racer->minY = character->minY;
    racer->unkC0[0] = character->unk44;
    racer->unkC0[1] = character->unk50;
    racer->unkC0[2] = character->unk48;
    racer->unkC0[3] = character->unk54;
    racer->unkC0[4] = character->unk4C;
    racer->unkC0[5] = character->unk58;
    if (RACER_INFO(obj)->isGhost)
        racer_pal_pulse_reset(obj);
}

/* The plane has run into something */
void react_player(struct Object *obj, struct Object *other)
{
    struct Racer *racer = &gRacerData[RACER_INFO(obj)->index];
    struct Object *cloud;

    switch (other->class) {
    case CLASS_PLAYER:
#ifndef VERSION_PROTO
        racer->unkD8 = 0;
#endif
        if (obj->unk50 < 0) {
            if (bit_get(RACER_INFO(obj)->flags, 12) && !bit_get(RACER_INFO(other)->flags, 12)) {
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            } else {
                player_hit(obj, racer, 0);
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(BUMP_SFX, 0x7F, 0x10000, 1, 10, 0);
                else
                    gamesfx_play_at(obj->x, obj->y, obj->z, BUMP_SFX, 0x7F, 0x10000, 2, 10, 0);
            }
        } else {
            if (bit_get(RACER_INFO(other)->flags, 12)) {
                if (player_hit_spin(obj, RACER_INFO(other)->index, 0, 0)) {
                    voice_hit_victim(other, obj);
                    voice_hit_attacker(other, obj);
                    if (gGameSetup.mode == 6)
                        racer_take_damage(obj, 0x2666);
                }
            } else if (bit_get(RACER_INFO(obj)->flags, 17)) {
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(0xCE, 0x7F, 0x10000, 1, 10, 0);
                else if (RACER_INFO(other)->index != gLocalPlayerIndex)
                    gamesfx_play_at(obj->x, obj->y, obj->z, 0xCE, 0x7F, 0x10000, 2, 10, 0);
            }
        }
        break;
    case CLASS_COMPUTER:
#ifndef VERSION_PROTO
        racer->unkD8 = 0;
#endif
        if (obj->unk50 < 0) {
            if (bit_get(RACER_INFO(obj)->flags, 12) && !bit_get(RACER_INFO(other)->flags, 12)) {
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            } else {
                player_hit(obj, racer, 0);
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(BUMP_SFX, 0x7F, 0x10000, 1, 10, 0);
            }
        } else {
            if (bit_get(RACER_INFO(other)->flags, 12)) {
                if (player_hit_spin(obj, RACER_INFO(other)->index, 0, 0)) {
                    voice_hit_victim(other, obj);
                    voice_hit_attacker(other, obj);
                }
            } else if (bit_get(RACER_INFO(obj)->flags, 17)) {
                if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                    gamesfx_play(0xCE, 0x7F, 0x10000, 1, 10, 0);
                else
                    gamesfx_play_at(obj->x, obj->y, obj->z, 0xCE, 0x7F, 0x10000, 2, 10, 0);
            }
        }
        break;
    case 4:
        OBJ_TOUCHED(obj) = other;
        if (!(RACER_INFO(obj)->flags & (0x800000 | RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE))) {
            player_hit(obj, racer, 1);
            if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                gamesfx_play(0x8D, 0x7F, 0x10000, 1, 10, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0x8D, 0x7F, 0x10000, 2, 10, 0);
        }
        break;
    case 20:
        OBJ_TOUCHED(obj) = other;
        player_start_boost(obj, 1, other->pitch, ((s32 *)other->data)[0], ((s32 *)other->data)[1], 1);
        break;
    case 15:
        if (weaponAllocate(obj) && (RACER_INFO(obj)->flags & 1)) {
            cloud = obj_new(33);
            cloud->x = other->x;
            cloud->y = other->y;
            cloud->z = other->z;
            ((struct Object **)cloud->data)[4] = obj;
            obj_initialise(cloud, 0);
        }
        break;
    case 21:
        if (player_hit_spin(obj, ((struct WeaponInfo *)other->data)->owner, 0, 0)) {
            voice_hit_victim(gRacerObjects[((struct WeaponInfo *)other->data)->owner], obj);
            voice_hit_attacker(gRacerObjects[((struct WeaponInfo *)other->data)->owner], obj);
            if (gGameSetup.mode == 6)
                racer_take_damage(obj, 0x1999);
        }
        break;
    case 43:
        player_on_hit(obj);
        break;
#ifdef VERSION_PROTO
    case 45:
#endif
    case 46:
        OBJ_TOUCHED(obj) = other;
        break;
#ifndef VERSION_PROTO
    default:
        OBJ_TOUCHED(obj) = other;
        break;
#endif
    }
}
