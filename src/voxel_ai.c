/* What a plane does: keys of the player or of the computer, and the way that the computer takes */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_camera.h"
#include "voxel_util.h"

extern struct RaceMode gGameMode;
extern s16 gRaceLevel;
extern u16 *gPalObjBuffer;
extern s32 (*gAtan2Func)(s32 x, s32 y);

extern s32 level_get_ceiling(s32 level);
extern s32 waypoint_type_has_target(u32 type);
extern s32 obj_palette_find_bank(s32 id);
extern void player_get_keys(s32 input, s32 *count, u16 **held, u16 **pressed);
extern void player_view_key_update(struct Player *player, s32 held);
extern void player_roll_key_update(struct Player *player, s32 held);
extern void weapon_key_update(struct Player *player, s32 pressed, s32 held);
extern void player_choose_path_point(struct Object *obj, s32 gate);

s32 ai_guided_egg_keys(struct Object *obj, struct Player *player);
s32 ai_get_keys(struct Object *obj, struct Player *player, s32 free);
u16 angle_from_delta(s32 dx, s32 dz);

/* The keys of all frames since the last one; the egg gets them while it is steered */
void player_read_input(struct Object *obj, struct Player *player)
{
    s32 left = 0, right = 0, up = 0, down = 0, a = 0, b = 0, r = 0;
    s32 count, n;
    u16 *heldList, *pressedList;

    if (player->ai == 0) {
        s32 keys;

        player_get_keys(player->input, &count, &heldList, &pressedList);
        for (n = 0; n < count; n++) {
            s32 held = heldList[n];
            s32 pressed = pressedList[n];

            switch (gRaceState->phase) {
            case 0:
            case 1:
                if (held & 1)
                    player->startKey = 1;
                held = 0;
                pressed = 0;
                break;
            case 2:
                if (player->freezeTimer) {
                    held &= 0x200;
                    pressed &= 0x200;
                }
                break;
            }
            if (held & 1)
                a = 1;
            else
                a = 0;
            if (held & 2)
                b = 2;
            else
                b = 0;
            if (held & 0x100)
                r = 0x100;
            else
                r = 0;
            if (held & 0x20)
                left = 0x20;
            else
                left = 0;
            if (held & 0x10)
                right = 0x10;
            else
                right = 0;
            if (held & 0x40)
                up = 0x40;
            else
                up = 0;
            if (held & 0x80)
                down = 0x80;
            else
                down = 0;
            if (player->finished == 0) {
                player_view_key_update(player, held);
                if (player->roll.left == 0 && player->roll.right == 0)
                    player_roll_key_update(player, held);
                weapon_key_update(player, pressed, held);
            }
        }
        keys = left + right + up + down + a + b + r;
        if (player->guiding) {
            struct Object *egg = player->guidedEgg;

            if (egg && egg->type == 10) {
                egg->u.guided.keys = keys;
                player->keys = ai_get_keys(obj, player, 1);
            }
        } else if (player->finished) {
            player->keys = ai_get_keys(obj, player, 1);
        } else {
            player->keys = keys;
        }
    } else {
        if (player->guiding) {
            struct Object *egg = player->guidedEgg;

            if (egg && egg->type == 10) {
                egg->u.guided.keys = ai_guided_egg_keys(obj, player);
                player->keys = ai_get_keys(obj, player, 1);
            }
        } else if (player->finished) {
            player->keys = ai_get_keys(obj, player, 1);
        } else {
            switch (gRaceState->phase) {
            case 0:
                break;
            case 1:
            case 2:
                player->keys = ai_get_keys(obj, player, 0);
                break;
            }
        }
    }
}

s32 ai_guided_egg_keys(struct Object *obj, struct Player *player)
{
    return 0;
}

/* The keys of a plane that the computer flies */
s32 ai_get_keys(struct Object *obj, struct Player *player, s32 free)
{
    s32 left = 0, right = 0, up = 0, down = 0, a = 0, b = 0, r = 0;
    struct Waypoint *w = player->waypoint;

    switch (gRaceState->phase) {
    case 0:
        break;
    case 1:
    case 2:
        if (player->startWait == -1 && gRaceState->startDelay) {
            s32 n = rand(37) - 5;

            player->startWait = n + gRaceState->startDelay;
        }
        if (player->startWait > 0)
            player->startWait--;
        else if (player->startWait == 0)
            a = 1;
        break;
    }
    if (gRaceState->phase == 1) {
        if (a & 1)
            player->startKey = 1;
        a = 0;
    }
    switch (gRaceState->phase) {
    case 0:
    case 1:
        break;
    case 2: {
        s32 angle, diff, dir, need, dist, dy;

        angle = angle_from_delta((w->x << 8) - obj->x, (w->z << 8) - obj->z);
        diff = (angle - player->yaw) & 0xFFFF;
        if (diff > 0x8000)
            diff = -diff & 0xFFFF;
        dir = angle_turn_dir(player->yaw, angle);
        if (diff >= 0x500) {
            if (dir < 0)
                left = 0x20;
            else if (dir > 0)
                right = 0x10;
            if (diff >= 0x1800) {
                if (diff < 0x2800) {
                    if (dir < 0)
                        r = 0x100;
                    else if (dir > 0)
                        r = 0x100;
                }
                if (diff >= 0x1C00)
                    a = 0;
                if (diff >= 0x2800)
                    b = 2;
            }
        }
        switch (player->ringState) {
        case 2:
        case 3:
            if (rand(100) < 60)
                a = 0;
            break;
        }
        if (player->heightTimer == 0) {
            switch (player->waypoint->heightKind) {
            case 0:
                player->height = rand(level_get_ceiling(gRaceLevel) - 60) + 40;
                player->heightTimer = rand(20) + 20;
                break;
            case 1: {
                s32 n = level_get_ceiling(gRaceLevel) - 20;

                player->height = rand(n - player->waypoint->height);
                player->height += player->waypoint->height;
                player->heightTimer = rand(20) + 20;
                break;
            }
            case 2: {
                s32 n = rand(10) - 5;

                player->height = n + player->waypoint->height;
                if (player->height < 20)
                    player->height = 20;
                if (player->height > level_get_ceiling(gRaceLevel))
                    player->height = level_get_ceiling(gRaceLevel) - 1;
                player->heightTimer = rand(20) + 20;
                break;
            }
            }
            player->height <<= 8;
        } else {
            player->heightTimer--;
        }
        need = 0;
        dist = abs(player->oldY - obj->y);
        do {
            need += dist;
            dist -= player->stats.climbStep;
        } while (dist >= 0);
        dy = player->height - obj->y;
        if (abs(dy) >= need) {
            if (player->invertY) {
                if (dy < 0)
                    up = 0x40;
                else
                    down = 0x80;
            } else {
                if (dy < 0)
                    down = 0x80;
                else
                    up = 0x40;
            }
        }
        if (player->weaponState == 1 && rand(1000) < 30)
            weapon_key_update(player, 0x200, 0);
        break;
    }
    }
    return left + right + up + down + a + b + r;
}

/* After a flight without the keys: goes on from the nearest point of the gate */
void player_nearest_path_point(struct Object *obj, struct Player *player)
{
    s32 best = 0x7FFFFFFF;
    struct Waypoint *found = 0;
    struct Gate *g = &gRaceState->gates[player->gate];
    struct Waypoint *w = g->waypoints;
    s32 i;

    if (g->waypointCount > 1) {
        s32 x = obj->x >> 8;
        s32 z = obj->z >> 8;

        for (i = 0; i < g->waypointCount; w++, i++) {
            s32 dx = x - w->x;
            s32 dz = z - w->z;
            s32 d = dx * dx + dz * dz;

            if (!waypoint_type_has_target(w->kind) && d < best) {
                best = d;
                found = w;
            }
        }
    } else {
        found = w;
    }
    player->waypoint = found;
    player->heightTimer = 0;
    player_choose_path_point(obj, gate_next(player->gate));
}

u16 angle_from_delta(s32 dx, s32 dz)
{
    if (abs(dx) > 0x4000 || abs(dz) > 0x4000) {
        dx >>= 4;
        dz >>= 4;
    }
    return gAtan2Func(-dz, dx);
}

/* Writes straight into the palette memory */
void obj_palettes_pulse(void)
{
    s32 bank, level, r, g, b;

    bank = obj_palette_find_bank(0x4E);
    if (bank != -1) {
        level = gRaceState->pulse;
        if (gRaceState->pulseUp) {
            level += 16;
            if (level >= 0x100) {
                level = 0x200 - level;
                gRaceState->pulseUp = 0;
            }
        } else {
            level -= 16;
            if (gRaceState->pulse <= 0xC0)
                gRaceState->pulseUp = 1;
        }
        gRaceState->pulse = level;
        r = gPalObjBuffer[bank * 16 + 1];
        g = (r >> 5) & 0x1F;
        b = (r >> 10) & 0x1F;
        r &= 0x1F;
        r = r * level >> 8;
        g = g * level >> 8;
        b = b * level >> 8;
        ((u16 *)0x5000200)[bank * 16 + 1] = (b << 10) | (g << 5) | r;
    }
    bank = obj_palette_find_bank(0x4F);
    if (bank != -1) {
        level = gRaceState->pulse2;
        if (gRaceState->pulse2Up) {
            level += 16;
            if (level >= 0x100) {
                level = 0x200 - level;
                gRaceState->pulse2Up = 0;
            }
        } else {
            level -= 16;
            if (gRaceState->pulse2 <= 0xC0)
                gRaceState->pulse2Up = 1;
        }
        gRaceState->pulse2 = level;
        r = gPalObjBuffer[bank * 16 + 2];
        g = (r >> 5) & 0x1F;
        b = (r >> 10) & 0x1F;
        r &= 0x1F;
        r = r * level >> 8;
        g = g * level >> 8;
        b = b * level >> 8;
        ((u16 *)0x5000200)[bank * 16 + 2] = (b << 10) | (g << 5) | r;
        r = gPalObjBuffer[bank * 16 + 4];
        g = (r >> 5) & 0x1F;
        b = (r >> 10) & 0x1F;
        r &= 0x1F;
        r = r * level >> 8;
        g = g * level >> 8;
        b = b * level >> 8;
        ((u16 *)0x5000200)[bank * 16 + 4] = (b << 10) | (g << 5) | r;
    }
}

/* Does the camera follow this plane, or its guided egg? */
s32 player_has_camera(struct Object *obj)
{
    if (gCamera.target == obj || (gCamera.follow == CAM_INSIDE && gGameMode.myLinkId == obj->u.player->id))
        return 1;
    return 0;
}

/* t = 0x100 is a, 0 is b */
void vec3_lerp(s32 *out, const s32 *a, const s32 *b, s32 t)
{
    out[0] = ((a[0] - b[0]) * t >> 8) + b[0];
    out[1] = ((a[1] - b[1]) * t >> 8) + b[1];
    out[2] = ((a[2] - b[2]) * t >> 8) + b[2];
}

#endif
