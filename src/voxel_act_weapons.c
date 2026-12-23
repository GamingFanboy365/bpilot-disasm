/* The weapons of the planes, and what they make: explosion, flames, ice block */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_track.h"
#include "voxel_util.h"

extern struct RaceMode gGameMode;
extern s16 gRaceLevel;
extern const s16 gSinTable256[];
extern s32 (*gAtan2Func)(s32 x, s32 y);

extern s32 snd_play(s32 id, s32 volume, s32 pitch);
extern s32 cos_lerp(s32 angle);
extern s32 sin_lerp(s32 angle);
extern s32 level_get_ceiling(s32 level);
extern s32 line_of_sight_blocked_veneer(struct Object *a, struct Object *b);
extern u16 angle_from_delta(s32 dx, s32 dz);
extern s32 waypoint_type_has_target(s32 type);
extern s32 player_has_camera(struct Object *obj);
extern void camera_return_to_player(void);
extern void piece_anim_loop(struct Piece *piece, s32 speed);
extern s32 obj_anim_once(struct Object *obj, s32 speed);
extern void obj_anim_loop(struct Object *obj, s32 speed);
extern void vec3_scale(const s32 *v, s32 *out, s32 factor);

struct Object *hit_list_find_other(struct Hit *hit, struct Object *obj);
void saucer_choose_path_point(struct Object *obj, s32 gate);
s32 saucer_target_ahead(struct Object *obj, struct Object *target, s32 *angle, s32 *diff);
s32 ice_egg_target_in_cone(struct Object *obj, struct Object *target, s32 *angle, s32 *diff);
s32 fire_egg_target_in_cone(struct Object *obj, struct Object *target, s32 *angle, s32 *diff);
s32 ice_egg_target_in_range(struct Object *obj, struct Object *target);
s32 fire_egg_target_in_range(struct Object *obj, struct Object *target);
void target_list_add(struct Object *missile, struct Object *plane, s32 kind);
void guided_egg_steer(struct Object *obj);
void guided_egg_release(struct Object *obj, struct Player *player);
void boulder_state_held(struct Object *obj);
void boulder_state_roll(struct Object *obj);
void ice_mine_state_drop(struct Object *obj);
void ice_mine_state_wait(struct Object *obj);

/* What a missile can do in a frame, as keys of the joypad */
#define RIGHT 0x10
#define LEFT 0x20
#define UP 0x40
#define DOWN 0x80

void saucer_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
    obj->u.saucer.pitch = 0x4000;
}

/* Flies along the course after the first plane, or the second for the first one */
void saucer_update(struct Object *obj)
{
    s32 angle, diff;
    u16 keys;
    s32 line[6];
    struct Vec3 out;
    s32 sin, cos, sin2, cos2;
    struct BspPoly *poly;
    s32 speed, wanted, step, yaw, climb, dist, rise, ceiling;

    obj->u.saucer.oldX = obj->x;
    obj->u.saucer.oldY = obj->y;
    obj->u.saucer.oldZ = obj->z;
    angle = -1;
    keys = 0;
    if (!obj->u.saucer.lost) {
        struct Object *target;
        s32 dir, dist, need;
        s32 i, rank;

        if (obj->u.saucer.target == 0) {
            rank = 0;
            while (1) {
                for (i = 0; i < gGameMode.racerCount; i++) {
                    if (gGameMode.racers[i].rank == rank) {
                        if (gPlayerObjects[i] != obj->u.saucer.owner)
                            goto found;
                        rank++;
                        break;
                    }
                }
            }
found:
            obj->u.saucer.target = gPlayerObjects[i];
        }
        if (line_of_sight_blocked_veneer(obj, obj->u.saucer.target) || !saucer_target_ahead(obj, obj->u.saucer.target, &angle, &diff))
            angle = angle_from_delta((obj->u.saucer.waypoint->x << 8) - obj->x, (obj->u.saucer.waypoint->z << 8) - obj->z);
        dir = angle_turn_dir(obj->yaw, angle);
        if (diff >= 0x400) {
            if (dir < 0)
                keys |= LEFT;
            else if (dir > 0)
                keys |= RIGHT;
        }
        need = 0;
        dist = abs(obj->u.saucer.oldY - obj->y);
        do {
            need += dist;
            dist -= 0x400;
        } while (dist >= 0);
        dist = obj->u.saucer.target->y - obj->y;
        if (abs(dist) >= need) {
            if (dist < 0)
                keys |= DOWN;
            else
                keys |= UP;
        }
    } else {
        obj->u.saucer.pitch += 0x100;
        if (obj->u.saucer.pitch > 0x8000)
            obj->u.saucer.pitch = 0x8000;
    }
    if (keys & LEFT) {
        obj->u.saucer.turn -= 0x180;
        if (obj->u.saucer.turn < -0x300)
            obj->u.saucer.turn = -0x300;
    } else if (keys & RIGHT) {
        obj->u.saucer.turn += 0x180;
        if (obj->u.saucer.turn > 0x300)
            obj->u.saucer.turn = 0x300;
    } else if (obj->u.saucer.turn >= 0) {
        obj->u.saucer.turn -= 0x180;
        if (obj->u.saucer.turn < 0)
            obj->u.saucer.turn = 0;
    } else {
        obj->u.saucer.turn += 0x180;
        if (obj->u.saucer.turn > 0)
            obj->u.saucer.turn = 0;
    }
    obj->yaw = (obj->yaw + obj->u.saucer.turn) & 0xFFFF;
    if (keys & UP) {
        obj->u.saucer.pitchSpeed -= 0x400;
        if (obj->u.saucer.pitchSpeed < -0x400)
            obj->u.saucer.pitchSpeed = -0x400;
    } else if (keys & DOWN) {
        obj->u.saucer.pitchSpeed += 0x400;
        if (obj->u.saucer.pitchSpeed > 0x400)
            obj->u.saucer.pitchSpeed = 0x400;
    } else if (obj->u.saucer.pitchSpeed >= 0) {
        obj->u.saucer.pitchSpeed -= 0x400;
        if (obj->u.saucer.pitchSpeed < 0)
            obj->u.saucer.pitchSpeed = 0;
    } else {
        obj->u.saucer.pitchSpeed += 0x400;
        if (obj->u.saucer.pitchSpeed > 0)
            obj->u.saucer.pitchSpeed = 0;
    }
    obj->u.saucer.pitch += obj->u.saucer.pitchSpeed;
    if (!obj->u.saucer.lost) {
        if (obj->u.saucer.pitchSpeed < 0) {
            if (obj->u.saucer.pitch < 0x2C00)
                obj->u.saucer.pitch = 0x2C00;
        } else if (obj->u.saucer.pitch > 0x5400) {
            obj->u.saucer.pitch = 0x5400;
        }
    }
    speed = obj->u.saucer.speed;
    wanted = 0x300;
    step = 60;
    if (obj->u.saucer.pitch < 0x4000)
        climb = -(cos_lerp(obj->u.saucer.pitch) * 0x100) >> 8;
    else
        climb = -(cos_lerp(obj->u.saucer.pitch) * 0x100) >> 8;
    wanted += climb;
    if (speed > wanted) {
        speed -= step;
        if (speed < wanted)
            speed = wanted;
    } else {
        speed += step;
        if (speed > wanted)
            speed = wanted;
    }
    obj->u.saucer.speed = speed;
    yaw = obj->yaw;
    sin_cos_lerp(obj->u.saucer.pitch, &sin, &cos);
    dist = sin * obj->u.saucer.speed >> 8;
    rise = cos * obj->u.saucer.speed >> 8;
    obj->yaw = yaw;
    sin_cos_lerp(yaw, &sin2, &cos2);
    obj->x += sin2 * dist >> 8;
    obj->z -= cos2 * dist >> 8;
    rise = rise * 448 >> 8;
    obj->y += rise;
    ceiling = level_get_ceiling(gRaceLevel) << 8;
    if (obj->y > ceiling) {
        obj->y = ceiling;
        obj->u.saucer.pitch = 0x4000;
        obj->u.saucer.pitchSpeed = 0;
    }
    line[0] = obj->u.saucer.oldX;
    line[1] = obj->u.saucer.oldZ;
    line[2] = obj->u.saucer.oldY;
    line[3] = obj->x;
    line[4] = obj->z;
    line[5] = obj->y;
    track_collide_slide((struct Vec3 *)line, &poly, &out);
    if (poly) {
        obj_create(11, 4, out.x >> 8, out.z >> 8, out.y >> 8);
        obj_kill(obj);
    } else {
        s32 gate = gate_next(obj->u.saucer.gate);

        if (gate_side(obj->x, obj->z, gate) >= 0) {
            obj->u.saucer.gate = gate;
            saucer_choose_path_point(obj, gate);
        }
        if (obj->u.saucer.target)
            target_list_add(obj, obj->u.saucer.target, 3);
        obj->moved = 1;
    }
}

void saucer_destroy(struct Object *obj)
{
}

/* The point of the next gate that goes on from the last one; at a fork the way of its target */
void saucer_choose_path_point(struct Object *obj, s32 gate)
{
    s32 id = obj->u.saucer.waypoint->id;
    struct Gate *g = &gRaceState->gates[gate];
    struct Waypoint *w = g->waypoints;
    s32 found[10];
    s32 i, n;

    for (i = 0; i < g->waypointCount; w++, i++) {
        if (w->id == id)
            break;
    }
    if (w->kind == 0) {
        obj->u.saucer.waypoint = w;
    } else if (w->kind == 1) {
        s32 wanted = obj->u.saucer.target->u.player->waypoint->id;
        struct Waypoint *list = g->waypoints;

        s32 pick;

        n = 0;
        for (i = 0; i < g->waypointCount; i++) {
            if (list[i].kind == 1) {
                found[n++] = i;
                if (list[i].id == wanted) {
                    pick = i;
                    goto out;
                }
            }
        }
        pick = rand(n);
out:
        obj->u.saucer.waypoint = &list[found[pick]];
    } else if (waypoint_type_has_target(w->kind)) {
        s32 wanted = w->kind - 2;

        struct Waypoint *list = g->waypoints;

        for (i = 0; i < g->waypointCount; i++) {
            if (list[i].id == wanted)
                break;
        }
        obj->u.saucer.waypoint = &list[i];
    }
}

/* Is a plane further along the course? */
s32 saucer_target_ahead(struct Object *obj, struct Object *target, s32 *angle, s32 *diff)
{
    s32 a = angle_from_delta(target->x - obj->x, target->z - obj->z);
    struct Gate *g = &gRaceState->gates[obj->u.saucer.gate];
    s32 d = (a - gAtan2Func(-(g->dx << 8), -(g->dz << 8))) & 0xFFFF;

    if (d > 0x8000)
        d = -d & 0xFFFF;
    if (angle)
        *angle = a;
    if (diff)
        *diff = d;
    if (d < 0x4000)
        return 1;
    return 0;
}

void player_flames_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4010;
}

void player_flames_update(struct Object *obj)
{
    obj_anim_loop(obj, 0x100);
}

void player_flames_destroy(struct Object *obj)
{
}

void ice_egg_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
    obj->u.egg.pitch = 0x4000;
    obj->u.egg.timer = 60;
}

void ice_egg_update(struct Object *obj)
{
    s32 angle, diff;
    u16 keys;
    s32 line[6];
    struct Vec3 out;
    s32 sin, cos, sin2, cos2;
    struct BspPoly *poly;
    s32 speed, wanted, step, yaw, climb, dist, rise, ceiling;

    obj->u.egg.oldX = obj->x;
    obj->u.egg.oldY = obj->y;
    obj->u.egg.oldZ = obj->z;
    angle = -1;
    keys = 0;
    if (obj->u.egg.timer && --obj->u.egg.timer) {
        struct Object *target;
        s32 dir, dist, need, dy, i;

        if (obj->u.egg.target) {
            if (line_of_sight_blocked_veneer(obj, obj->u.egg.target) || !ice_egg_target_in_cone(obj, obj->u.egg.target, &angle, &diff))
                obj->u.egg.target = 0;
        }
        if (!obj->u.egg.target) {
            s32 bestDiff;

            target = 0;
            bestDiff = 0x7FFF;

            for (i = 0; i < gGameMode.racerCount; i++) {
                struct Object *plane = gPlayerObjects[i];

                if (plane != obj->u.egg.owner && ice_egg_target_in_range(obj, plane)
                    && !line_of_sight_blocked_veneer(obj, plane)
                    && ice_egg_target_in_cone(obj, plane, &angle, &diff) && diff < bestDiff) {
                    target = plane;
                    bestDiff = diff;
                }
            }
            if (target) {
                obj->u.egg.target = target;
            }
        }
        target = obj->u.egg.target;
        if (target) {
            dir = angle_turn_dir(obj->yaw, angle);
            if (diff >= 0x400) {
                if (dir < 0)
                    keys |= LEFT;
                else if (dir > 0)
                    keys |= RIGHT;
            }
            need = 0;
            dist = abs(obj->u.egg.oldY - obj->y);
            do {
                need += dist;
                dist -= 0x300;
            } while (dist >= 0);
            dy = target->y - obj->y;
            dist = abs(dy);
            if (dist >= need) {
                if (dy < 0)
                    keys |= DOWN;
                else
                    keys |= UP;
            }
        }
    } else {
        obj->u.egg.pitch += 0x100;
        if (obj->u.egg.pitch > 0x8000)
            obj->u.egg.pitch = 0x8000;
    }
    if (keys & LEFT) {
        obj->u.egg.turn -= 0x180;
        if (obj->u.egg.turn < -0x300)
            obj->u.egg.turn = -0x300;
    } else if (keys & RIGHT) {
        obj->u.egg.turn += 0x180;
        if (obj->u.egg.turn > 0x300)
            obj->u.egg.turn = 0x300;
    } else if (obj->u.egg.turn >= 0) {
        obj->u.egg.turn -= 0x180;
        if (obj->u.egg.turn < 0)
            obj->u.egg.turn = 0;
    } else {
        obj->u.egg.turn += 0x180;
        if (obj->u.egg.turn > 0)
            obj->u.egg.turn = 0;
    }
    obj->yaw = (obj->yaw + obj->u.egg.turn) & 0xFFFF;
    if (keys & UP) {
        obj->u.egg.pitchSpeed -= 0x300;
        if (obj->u.egg.pitchSpeed < -0x300)
            obj->u.egg.pitchSpeed = -0x300;
    } else if (keys & DOWN) {
        obj->u.egg.pitchSpeed += 0x300;
        if (obj->u.egg.pitchSpeed > 0x300)
            obj->u.egg.pitchSpeed = 0x300;
    } else if (obj->u.egg.pitchSpeed >= 0) {
        obj->u.egg.pitchSpeed -= 0x300;
        if (obj->u.egg.pitchSpeed < 0)
            obj->u.egg.pitchSpeed = 0;
    } else {
        obj->u.egg.pitchSpeed += 0x300;
        if (obj->u.egg.pitchSpeed > 0)
            obj->u.egg.pitchSpeed = 0;
    }
    obj->u.egg.pitch += obj->u.egg.pitchSpeed;
    if (obj->u.egg.timer) {
        if (obj->u.egg.pitchSpeed < 0) {
            if (obj->u.egg.pitch < 0x2C00)
                obj->u.egg.pitch = 0x2C00;
        } else if (obj->u.egg.pitch > 0x5400) {
            obj->u.egg.pitch = 0x5400;
        }
    }
    speed = obj->u.egg.speed;
    wanted = 0x400;
    step = 100;
    if (obj->u.egg.pitch < 0x4000)
        climb = -(cos_lerp(obj->u.egg.pitch) * 0x100) >> 8;
    else
        climb = -(cos_lerp(obj->u.egg.pitch) * 0x100) >> 8;
    wanted += climb;
    if (speed > wanted) {
        speed -= step;
        if (speed < wanted)
            speed = wanted;
    } else {
        speed += step;
        if (speed > wanted)
            speed = wanted;
    }
    obj->u.egg.speed = speed;
    yaw = obj->yaw;
    sin_cos_lerp(obj->u.egg.pitch, &sin, &cos);
    dist = sin * obj->u.egg.speed >> 8;
    rise = cos * obj->u.egg.speed >> 8;
    obj->yaw = yaw;
    sin_cos_lerp(yaw, &sin2, &cos2);
    obj->x += sin2 * dist >> 8;
    obj->z -= cos2 * dist >> 8;
    rise = rise * 768 >> 8;
    obj->y += rise;
    ceiling = level_get_ceiling(gRaceLevel) << 8;
    if (obj->y > ceiling) {
        obj->y = ceiling;
        obj->u.egg.pitch = 0x4000;
        obj->u.egg.pitchSpeed = 0;
    }
    line[0] = obj->u.egg.oldX;
    line[1] = obj->u.egg.oldZ;
    line[2] = obj->u.egg.oldY;
    line[3] = obj->x;
    line[4] = obj->z;
    line[5] = obj->y;
    track_collide_slide((struct Vec3 *)line, &poly, &out);
    if (poly) {
        obj_create(11, 4, out.x >> 8, out.z >> 8, out.y >> 8);
        obj_kill(obj);
    } else {
        if (obj->u.egg.target)
            target_list_add(obj, obj->u.egg.target, 2);
        obj->moved = 1;
    }
}

void ice_egg_destroy(struct Object *obj)
{
}

/* Is a plane in front of the egg? Its direction and how far that is off */
s32 ice_egg_target_in_cone(struct Object *obj, struct Object *target, s32 *angle, s32 *diff)
{
    s32 a = angle_from_delta(target->x - obj->x, target->z - obj->z);
    s32 d = (a - obj->yaw) & 0xFFFF;

    if (d > 0x8000)
        d = -d & 0xFFFF;
    if (angle)
        *angle = a;
    if (diff)
        *diff = d;
    if (d < 0x2000)
        return 1;
    return 0;
}

void fire_egg_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
    obj->u.egg.pitch = 0x4000;
    obj->u.egg.timer = 150;
}

void fire_egg_update(struct Object *obj)
{
    s32 angle, diff;
    u16 keys;
    s32 line[6];
    struct Vec3 out;
    s32 sin, cos, sin2, cos2;
    struct BspPoly *poly;
    s32 speed, wanted, step, yaw, climb, dist, rise, ceiling;

    obj->u.egg.oldX = obj->x;
    obj->u.egg.oldY = obj->y;
    obj->u.egg.oldZ = obj->z;
    angle = -1;
    keys = 0;
    if (obj->u.egg.timer && --obj->u.egg.timer) {
        struct Object *target;
        s32 dir, dist, need, dy, i;

        if (obj->u.egg.target) {
            if (line_of_sight_blocked_veneer(obj, obj->u.egg.target) || !fire_egg_target_in_cone(obj, obj->u.egg.target, &angle, &diff))
                obj->u.egg.target = 0;
        }
        if (!obj->u.egg.target) {
            s32 bestDiff;

            target = 0;
            bestDiff = 0x7FFF;

            for (i = 0; i < gGameMode.racerCount; i++) {
                struct Object *plane = gPlayerObjects[i];

                if (plane != obj->u.egg.owner && fire_egg_target_in_range(obj, plane)
                    && !line_of_sight_blocked_veneer(obj, plane)
                    && fire_egg_target_in_cone(obj, plane, &angle, &diff) && diff < bestDiff) {
                    target = plane;
                    bestDiff = diff;
                }
            }
            if (target) {
                obj->u.egg.target = target;
                if (player_has_camera(target) || player_has_camera(obj->u.egg.owner))
                    target->u.player->lockSound = snd_play(0x2D, 0x7F, 0x10000);
            }
        }
        target = obj->u.egg.target;
        if (target) {
            dir = angle_turn_dir(obj->yaw, angle);
            if (diff >= 0x400) {
                if (dir < 0)
                    keys |= LEFT;
                else if (dir > 0)
                    keys |= RIGHT;
            }
            need = 0;
            dist = abs(obj->u.egg.oldY - obj->y);
            do {
                need += dist;
                dist -= 0x400;
            } while (dist >= 0);
            dy = target->y - obj->y;
            dist = abs(dy);
            if (dist >= need) {
                if (dy < 0)
                    keys |= DOWN;
                else
                    keys |= UP;
            }
        }
    } else {
        obj->u.egg.pitch += 0x100;
        if (obj->u.egg.pitch > 0x8000)
            obj->u.egg.pitch = 0x8000;
    }
    if (keys & LEFT) {
        obj->u.egg.turn -= 0x180;
        if (obj->u.egg.turn < -0x300)
            obj->u.egg.turn = -0x300;
    } else if (keys & RIGHT) {
        obj->u.egg.turn += 0x180;
        if (obj->u.egg.turn > 0x300)
            obj->u.egg.turn = 0x300;
    } else if (obj->u.egg.turn >= 0) {
        obj->u.egg.turn -= 0x180;
        if (obj->u.egg.turn < 0)
            obj->u.egg.turn = 0;
    } else {
        obj->u.egg.turn += 0x180;
        if (obj->u.egg.turn > 0)
            obj->u.egg.turn = 0;
    }
    obj->yaw = (obj->yaw + obj->u.egg.turn) & 0xFFFF;
    if (keys & UP) {
        obj->u.egg.pitchSpeed -= 0x400;
        if (obj->u.egg.pitchSpeed < -0x400)
            obj->u.egg.pitchSpeed = -0x400;
    } else if (keys & DOWN) {
        obj->u.egg.pitchSpeed += 0x400;
        if (obj->u.egg.pitchSpeed > 0x400)
            obj->u.egg.pitchSpeed = 0x400;
    } else if (obj->u.egg.pitchSpeed >= 0) {
        obj->u.egg.pitchSpeed -= 0x400;
        if (obj->u.egg.pitchSpeed < 0)
            obj->u.egg.pitchSpeed = 0;
    } else {
        obj->u.egg.pitchSpeed += 0x400;
        if (obj->u.egg.pitchSpeed > 0)
            obj->u.egg.pitchSpeed = 0;
    }
    obj->u.egg.pitch += obj->u.egg.pitchSpeed;
    if (obj->u.egg.timer) {
        if (obj->u.egg.pitchSpeed < 0) {
            if (obj->u.egg.pitch < 0x2C00)
                obj->u.egg.pitch = 0x2C00;
        } else if (obj->u.egg.pitch > 0x5400) {
            obj->u.egg.pitch = 0x5400;
        }
    }
    speed = obj->u.egg.speed;
    wanted = 0x700;
    step = 60;
    if (obj->u.egg.pitch < 0x4000)
        climb = -(cos_lerp(obj->u.egg.pitch) * 0x100) >> 8;
    else
        climb = -(cos_lerp(obj->u.egg.pitch) * 0x100) >> 8;
    wanted += climb;
    if (speed > wanted) {
        speed -= step;
        if (speed < wanted)
            speed = wanted;
    } else {
        speed += step;
        if (speed > wanted)
            speed = wanted;
    }
    obj->u.egg.speed = speed;
    yaw = obj->yaw;
    sin_cos_lerp(obj->u.egg.pitch, &sin, &cos);
    dist = sin * obj->u.egg.speed >> 8;
    rise = cos * obj->u.egg.speed >> 8;
    obj->yaw = yaw;
    sin_cos_lerp(yaw, &sin2, &cos2);
    obj->x += sin2 * dist >> 8;
    obj->z -= cos2 * dist >> 8;
    rise = rise * 448 >> 8;
    obj->y += rise;
    ceiling = level_get_ceiling(gRaceLevel) << 8;
    if (obj->y > ceiling) {
        obj->y = ceiling;
        obj->u.egg.pitch = 0x4000;
        obj->u.egg.pitchSpeed = 0;
    }
    line[0] = obj->u.egg.oldX;
    line[1] = obj->u.egg.oldZ;
    line[2] = obj->u.egg.oldY;
    line[3] = obj->x;
    line[4] = obj->z;
    line[5] = obj->y;
    track_collide_slide((struct Vec3 *)line, &poly, &out);
    if (poly) {
        obj_create(11, 4, out.x >> 8, out.z >> 8, out.y >> 8);
        obj_kill(obj);
    } else {
        if (obj->u.egg.target)
            target_list_add(obj, obj->u.egg.target, 1);
        obj->moved = 1;
    }
}

void fire_egg_destroy(struct Object *obj)
{
}

/* Is a plane in front of the egg? Its direction and how far that is off */
s32 fire_egg_target_in_cone(struct Object *obj, struct Object *target, s32 *angle, s32 *diff)
{
    s32 a = angle_from_delta(target->x - obj->x, target->z - obj->z);
    s32 d = (a - obj->yaw) & 0xFFFF;

    if (d > 0x8000)
        d = -d & 0xFFFF;
    if (angle)
        *angle = a;
    if (diff)
        *diff = d;
    if (d < 0x2000)
        return 1;
    return 0;
}

void guided_egg_init(struct Object *obj)
{
    obj->viewMargin = 6;
    obj->flags |= 0x4000;
    obj->u.guided.unk72 = 100;
    obj->u.guided.pitch = 0x4000;
}

void guided_egg_update(struct Object *obj)
{
    s32 line[6];
    struct Vec3 out;
    s32 sin, cos;
    struct BspPoly *poly;
    s32 speed, rise, ceiling;

    if (obj->u.guided.guided)
        guided_egg_steer(obj);
    obj->u.guided.oldX = obj->x;
    obj->u.guided.oldY = obj->y;
    obj->u.guided.oldZ = obj->z;
    if (obj->u.guided.speed < 0xA00) {
        obj->u.guided.speed += 0x80;
        if (obj->u.guided.speed > 0xA00)
            obj->u.guided.speed = 0xA00;
    } else {
        obj->u.guided.speed -= 0x80;
        if (obj->u.guided.speed < 0xA00)
            obj->u.guided.speed = 0xA00;
    }
    rise = cos_lerp(obj->u.guided.pitch) * obj->u.guided.speed >> 8;
    rise = rise * 560 >> 8;
    obj->y += rise;
    ceiling = level_get_ceiling(gRaceLevel) << 8;
    if (obj->y > ceiling && obj->u.guided.pitch <= 0x4000) {
        obj->u.guided.pitchSpeed = 0;
        obj->y = ceiling;
        obj->u.guided.pitch = 0x4000;
    }
    speed = sin_lerp(obj->u.guided.pitch) * obj->u.guided.speed >> 8;
    sin_cos_lerp(obj->yaw, &sin, &cos);
    obj->x += sin * speed >> 8;
    obj->z -= cos * speed >> 8;
    line[0] = obj->u.guided.oldX;
    line[1] = obj->u.guided.oldZ;
    line[2] = obj->u.guided.oldY;
    line[3] = obj->x;
    line[4] = obj->z;
    line[5] = obj->y;
    track_collide_slide((struct Vec3 *)line, &poly, &out);
    if (poly) {
        obj_kill(obj);
        obj_create(11, 4, out.x >> 8, out.z >> 8, out.y >> 8);
        guided_egg_release(obj, obj->u.guided.owner->u.player);
    } else {
        obj->moved = 1;
    }
}

void guided_egg_destroy(struct Object *obj)
{
}

void guided_egg_steer(struct Object *obj)
{
    s32 step = 0x80;
    s32 max = 0x200;
    s32 diff;

    if (obj->u.guided.keys & 0x300) {
        step = 0x100;
        max = 0x400;
    }
    if (obj->u.guided.keys & LEFT) {
        obj->u.guided.turn -= step;
        if (obj->u.guided.turn < -max)
            obj->u.guided.turn = -max;
    } else if (obj->u.guided.keys & RIGHT) {
        obj->u.guided.turn += step;
        if (obj->u.guided.turn > max)
            obj->u.guided.turn = max;
    } else if (obj->u.guided.turn < 0) {
        obj->u.guided.turn += 0xB0;
        if (obj->u.guided.turn > 0)
            obj->u.guided.turn = 0;
    } else if (obj->u.guided.turn > 0) {
        obj->u.guided.turn -= 0xB0;
        if (obj->u.guided.turn < 0)
            obj->u.guided.turn = 0;
    }
    obj->yaw += obj->u.guided.turn;
    if (obj->u.guided.keys & UP) {
        obj->u.guided.pitchSpeed = -0x800;
    } else if (obj->u.guided.keys & DOWN) {
        obj->u.guided.pitchSpeed = 0x800;
    } else {
        diff = (0x4000 - obj->u.guided.pitch) * 64 >> 8;
        if (diff == 0)
            obj->u.guided.pitch = 0x4000;
        if (abs(diff) > 0x800) {
            if (diff < 0)
                diff = -0x800;
            else
                diff = 0x800;
        }
        obj->u.guided.pitchSpeed = diff;
    }
    if ((obj->u.guided.keys & (UP | DOWN)) && obj->u.guided.invertY)
        obj->u.guided.pitchSpeed = -obj->u.guided.pitchSpeed;
    obj->u.guided.pitch += obj->u.guided.pitchSpeed;
    if (obj->u.guided.pitchSpeed < 0) {
        if (obj->u.guided.pitch < 0x2000)
            obj->u.guided.pitch = 0x2000;
    } else if (obj->u.guided.pitch > 0x6000) {
        obj->u.guided.pitch = 0x6000;
    }
}

/* The egg flies on alone and the keys steer the plane again */
void guided_egg_release(struct Object *obj, struct Player *player)
{
    obj->u.guided.guided = 0;
    if (player->guidedEgg == obj)
        player->guidedEgg = 0;
    if (player->ai == 0 && player->guiding)
        camera_return_to_player();
    player->guiding = 0;
}

void explosion_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
    obj->u.explosion.speed = 0;
    obj->u.explosion.pitch = 0;
    obj->u.explosion.drag = 0;
    obj->u.explosion.rise = 0;
}

void explosion_update(struct Object *obj)
{
    s32 line[6];
    struct Vec3 out;
    s32 sin, cos, sin2, cos2;
    struct BspPoly *poly;
    s32 speed, rise;

    if (obj_anim_once(obj, 0x40)) {
        obj_kill(obj);
        return;
    }
    obj->u.explosion.speed -= obj->u.explosion.drag;
    if (obj->u.explosion.speed < 0)
        obj->u.explosion.speed = 0;
    if (obj->u.explosion.speed) {
        obj->u.explosion.oldX = obj->x;
        obj->u.explosion.oldY = obj->y;
        obj->u.explosion.oldZ = obj->z;
        sin_cos_lerp(obj->u.explosion.pitch, &sin, &cos);
        speed = sin * obj->u.explosion.speed >> 8;
        rise = cos * obj->u.explosion.speed >> 8;
        sin_cos_lerp(obj->yaw, &sin2, &cos2);
        obj->x += sin2 * speed >> 8;
        obj->z -= cos2 * speed >> 8;
        rise = rise * obj->u.explosion.rise >> 8;
        obj->y += rise;
        line[0] = obj->u.explosion.oldX;
        line[1] = obj->u.explosion.oldZ;
        line[2] = obj->u.explosion.oldY;
        line[3] = obj->x;
        line[4] = obj->z;
        line[5] = obj->y;
        track_collide_slide((struct Vec3 *)line, &poly, &out);
        if (poly) {
            obj->x = out.x;
            obj->z = out.y;
            obj->y = out.z;
            obj->u.explosion.speed = 0;
        }
    }
}

void explosion_destroy(struct Object *obj)
{
}

void boulder_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
    obj->u.boulder.timer = 3;
    obj->u.boulder.state = boulder_state_held;
}

/* Bounces off the walls and the floor */
void boulder_update(struct Object *obj)
{
    struct Vec3 line[2], pos;
    s32 normal[3], bounce[3];
    struct BspPoly *poly;

    obj->u.boulder.oldX = obj->x;
    obj->u.boulder.oldY = obj->y;
    obj->u.boulder.oldZ = obj->z;
    obj->u.boulder.state(obj);
    line[0].x = obj->u.boulder.oldX;
    line[0].y = obj->u.boulder.oldZ;
    line[0].z = obj->u.boulder.oldY;
    line[1].x = obj->x;
    line[1].y = obj->z;
    line[1].z = obj->y;
    track_trace(&line[0], &line[1], &poly, &pos);
    if (poly) {
        obj->x = obj->u.boulder.oldX;
        obj->y = obj->u.boulder.oldY;
        obj->z = obj->u.boulder.oldZ;
        normal[0] = poly->normal[0] >> 6;
        normal[1] = poly->normal[2] >> 6;
        normal[2] = poly->normal[1] >> 6;
        vec3_scale(obj->u.boulder.velocity, obj->u.boulder.velocity, -1);
        vec3_scale(normal, bounce, vec3_dot(normal, obj->u.boulder.velocity) * 2);
        obj->u.boulder.velocity[0] = (bounce[0] >> 8) - obj->u.boulder.velocity[0];
        obj->u.boulder.velocity[1] = (bounce[1] >> 8) - obj->u.boulder.velocity[1];
        obj->u.boulder.velocity[2] = (bounce[2] >> 8) - obj->u.boulder.velocity[2];
    }
    obj->moved = 1;
}

void boulder_destroy(struct Object *obj)
{
}

void boulder_state_held(struct Object *obj)
{
    if (obj->u.boulder.timer == 0) {
        obj->yaw = obj->u.boulder.owner->yaw - 0x8000;
        obj->u.boulder.velocity[0] = gSinTable256[(u8)(obj->yaw >> 8)] * 128 >> 8;
        obj->u.boulder.velocity[2] = -(gSinTable256[(u8)((obj->yaw >> 8) + 64)] * 128) >> 8;
        obj->u.boulder.velocity[1] = 0;
        obj->u.boulder.gravity = -0x50;
        obj->u.boulder.state = boulder_state_roll;
    } else {
        struct Player *player = obj->u.boulder.owner->u.player;

        obj->x = player->oldX;
        obj->y = player->oldY;
        obj->z = player->oldZ;
        obj->u.boulder.timer--;
    }
}

void boulder_state_roll(struct Object *obj)
{
    obj->x += obj->u.boulder.velocity[0];
    obj->z += obj->u.boulder.velocity[2];
    if (obj->u.boulder.velocity[1] > -0x680) {
        obj->u.boulder.velocity[1] += obj->u.boulder.gravity;
        if (obj->u.boulder.velocity[1] < -0x680)
            obj->u.boulder.velocity[1] = -0x680;
    }
    obj->y += obj->u.boulder.velocity[1];
}

void gold_feathers_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x24000;
    obj->pieces->layer = obj->u.feathers.owner->pieces->layer;
    obj->u.feathers.timer = 100;
}

void gold_feathers_update(struct Object *obj)
{
    if (obj->u.feathers.timer == 0) {
        obj_kill(obj);
    } else {
        piece_anim_loop(obj->pieces, 0x100);
        obj->u.feathers.timer--;
    }
    obj->moved = 1;
}

void gold_feathers_destroy(struct Object *obj)
{
    obj->u.feathers.owner->u.player->feathers = 0;
}

void egg_shield_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x24000;
    obj->pieces->layer = obj->u.shield.owner->pieces->layer;
    obj->u.shield.angle = 0;
    obj->u.shield.strength = 3;
}

/* Holds for three hits; the picture shows how many are left */
void egg_shield_check_hits(struct Object *obj)
{
    if (obj_has_hit_class(obj, 1) && hit_list_find_other(obj->hits, obj->u.shield.owner)) {
        if (--obj->u.shield.strength == 0)
            obj_kill(obj);
        else
            obj->pieces->frame = (3 - obj->u.shield.strength) << 8;
    }
}

void egg_shield_update(struct Object *obj)
{
    egg_shield_check_hits(obj);
    obj->u.shield.angle += 0x800;
    obj->pieces->angle = obj->u.shield.angle >> 8;
    obj->moved = 1;
}

void egg_shield_destroy(struct Object *obj)
{
    obj->u.shield.owner->u.player->eggShield = 0;
}

void ice_mine_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
    obj->pieces->layer = obj->u.mine.owner->pieces->layer;
    obj->u.mine.timer = 3;
    obj->u.mine.state = ice_mine_state_drop;
}

void ice_mine_update(struct Object *obj)
{
    obj->u.mine.state(obj);
}

void ice_mine_destroy(struct Object *obj)
{
}

void ice_mine_state_drop(struct Object *obj)
{
    if (obj->u.mine.timer == 0) {
        obj->u.mine.timer = 500;
        obj->u.mine.state = ice_mine_state_wait;
    } else {
        struct Player *player = obj->u.mine.owner->u.player;

        obj->x = player->oldX;
        obj->y = player->oldY;
        obj->z = player->oldZ;
        obj->u.mine.timer--;
    }
}

void ice_mine_state_wait(struct Object *obj)
{
    if (obj->u.mine.timer == 0)
        obj_kill(obj);
    else
        obj->u.mine.timer--;
}

void ice_block_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
}

void ice_block_update(struct Object *obj)
{
}

void ice_block_destroy(struct Object *obj)
{
}

void target_list_add(struct Object *missile, struct Object *plane, s32 kind)
{
    struct RaceState *race = gRaceState;
    s32 n = race->targetCount;
    struct RaceTarget *t = &race->targets[n];

    t->missile = missile;
    t->plane = plane;
    t->kind = kind;
    race->targetCount = n + 1;
}

s32 fire_egg_target_in_range(struct Object *obj, struct Object *target)
{
    s32 dx = (obj->x - target->x) >> 4;
    s32 dz = (obj->z - target->z) >> 4;

    if (dx * dx + dz * dz < 0x132400)
        return 1;
    return 0;
}

s32 ice_egg_target_in_range(struct Object *obj, struct Object *target)
{
    s32 dx = (obj->x - target->x) >> 4;
    s32 dz = (obj->z - target->z) >> 4;

    if (dx * dx + dz * dz < 0x132400)
        return 1;
    return 0;
}

#endif
