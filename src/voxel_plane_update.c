/* The plane itself: turning, height, speed, walls and gates */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_camera.h"
#include "voxel_track.h"
#include "voxel_util.h"

#define KEY_A 1
#define KEY_B 2
#define KEY_RIGHT 0x10
#define KEY_LEFT 0x20
#define KEY_UP 0x40
#define KEY_DOWN 0x80
#define KEY_R 0x100

#define LEVEL 0x4000            /* of the pitch: 0 straight up, 0x8000 straight down */

extern struct RaceMode gGameMode;
extern s16 gRaceLevel;
extern s32 (*gAtan2Func)(s32 x, s32 y);

extern s32 snd_play(s32 id, s32 volume, s32 pitch);
extern s32 snd_is_playing(s32 handle);
extern s32 div(s32 d, s32 n);
extern s32 cos_lerp(s32 angle);
extern void vec3_scale(const s32 *v, s32 *out, s32 factor);
extern s32 level_get_ceiling(s32 level);
extern void camera_start(s32 mode);
extern void sfx3d_stop(s32 id);
extern s32 sfx3d_request(s32 id, s32 x, s32 z, s32 angle, s32 speed, s32 sound, s32 volume, s32 pitch);

extern void player_read_input(struct Object *obj, struct Player *player);
extern s32 debug_free_move(struct Object *obj, struct Player *player);
extern void player_check_hits(struct Object *obj);
extern void player_sparkle_reset(struct Object *obj);
extern void player_sparkle_update(struct Object *obj);
extern void player_lap_done(struct Object *obj, struct Player *player);
extern void player_nearest_path_point(struct Object *obj, struct Player *player);
extern void player_choose_path_point(struct Object *obj, s32 gate);
extern s32 player_has_camera(struct Object *obj);
extern void weapon_use_ammo(struct Player *player);
extern void weapon_update(struct Object *obj, struct Player *player);

static inline s32 abs_s32(s32 x)
{
    if (x < 0)
        return -x;
    return x;
}

#define VEC3_DOT(a, b) (a[0] * b[0] + a[1] * b[1] + a[2] * b[2])

static inline s32 jiggy_won(void)
{
    s32 won;

    if (gGameMode.mode == 8) {
        won = 0;
        if (gGameMode.racers[gGameMode.myLinkId].rank == 0)
            won = 1;
    } else {
        won = 0;
    }
    return won;
}

static inline void obj_follow(struct Object *obj, struct Object *to)
{
    obj->x = to->x;
    obj->y = to->y;
    obj->z = to->z;
}

/* Only to copy one with an assignment */
struct Velocity {
    s32 v[3];
};

/* One frame of a plane, whoever flies it: player_read_input has turned the computer's plan into keys */
void player_update(struct Object *obj)
{
    struct Player *player = obj->u.player;
    struct PlaneStats *stats = &player->stats;
    s32 move[3];
    s32 v[3];
    s32 next;

    player_read_input(obj, player);
    if (obj != gPlayerObjects[gGameMode.myLinkId] || !debug_free_move(obj, player)) {
        s32 speed, now, top, accel, side, yaw, ceiling;
        s32 across, rise, climb;
        struct Vec3 line[2];
        struct Vec3 end;

        player_check_hits(obj);

        /* what other planes and walls have added wears off in 16 frames; A and B look back */
        player->bump -= 0x10;
        if (player->bump < 0)
            player->bump = 0;
        if (player->ai == 0) {
            if (player->viewKeyTimer == 0) {
                if (gCamera.yawOffset != 0x8000) {
                    gCamera.yawOffset = 0x8000;
                    if (gCamera.follow == CAM_BEHIND)
                        camera_start(2);
                }
            } else if (player->viewKeyTimer == 8) {
                if (gCamera.yawOffset == 0x8000) {
                    gCamera.yawOffset = 0;
                    if (gCamera.follow == CAM_BEHIND)
                        camera_start(2);
                }
            }
        }

        if (player->freezeTimer == 0) {
            if (player->boost == 0) {
                player->ringState = 0;
            } else {
                /* a boost ring: stands still while it turns that way, then flies out of it level */
                switch (player->ringState) {
                case 0:
                    break;
                case 1:
                    player->ringState = 2;
                    /* fall through */
                case 2: {
                    s32 dir, d;

                    player->turn = 0;
                    player->turnWanted = 0;
                    dir = angle_turn_dir(player->yaw, player->ringYaw);
                    d = (player->ringYaw - player->yaw) & 0xFFFF;
                    if (d > 0x7FFF)
                        d = -d & 0xFFFF;
                    if (d > 0x800) {
                        s32 step = abs_s32(d * 0x30 >> 8);

                        if (dir < 0)
                            player->yaw -= step;
                        else if (dir > 0)
                            player->yaw += step;
                        break;
                    }
                    if (obj->u.player->id == gGameMode.myLinkId)
                        snd_play(11, 200, 0x10000);
                    player->ringState = 3;
                    player->yaw = player->ringYaw;
                    player->pitchSpeed = 0;
                    player->pitch = LEVEL;
                    if (player->startTimer == 0)
                        player_sparkle_reset(obj);
                }
                    /* fall through */
                case 3:
                    player_sparkle_update(obj);
                    if (player->keys & KEY_A)
                        player->ringY -= 0x200;
                    else
                        player->ringY -= 0x100;
                    if (player->ringY < 0) {
                        player->ringState = 0;
                        player->boost = 0;
                    }
                    break;
                }
            }
        }

        /* A for the first time after the green light; the boost shrinks with each frame */
        if (player->startKey == 0) {
            switch (gRaceState->phase) {
            case 0:
            case 1:
                break;
            case 2:
                if (player->keys & KEY_A) {
                    if (player->speed < gRaceState->startBoost) {
                        player->speed = gRaceState->startBoost;
                        if (gRaceState->startBoost > stats->topSpeed) {
                            player->startTimer = 20;
                            player->startSpeed = gRaceState->startBoost;
                            player_sparkle_reset(obj);
                        }
                        player->startKey = 1;
                    }
                }
                break;
            }
        }

        if (player->freezeTimer == 0) {
            s32 step, change, gain, max, wanted, turnDir, dir, d, yaw;

            if ((player->keys & (KEY_R | KEY_LEFT)) == (KEY_R | KEY_LEFT)
                || (player->keys & (KEY_R | KEY_RIGHT)) == (KEY_R | KEY_RIGHT)) {
                step = stats->tight.step;
                change = stats->tight.accel;
                gain = stats->tight.gain;
                max = stats->tight.max;
                wanted = max;
            } else {
                step = stats->normal.step;
                change = stats->normal.accel;
                gain = stats->normal.gain;
                max = stats->normal.max;
                wanted = max;
            }
            if (player->keys & KEY_LEFT) {
                wanted = -wanted;
            } else if (!(player->keys & KEY_RIGHT)) {
                wanted = 0;
                step = stats->turnReturn;
            }
            turnDir = angle_turn_dir(player->turnWanted & 0xFFFF, wanted & 0xFFFF);
            if (turnDir < 0) {
                player->turnWanted -= step;
                if (player->turnWanted < wanted)
                    player->turnWanted = wanted;
            } else if (turnDir > 0) {
                player->turnWanted += step;
                if (player->turnWanted > wanted)
                    player->turnWanted = wanted;
            }
            dir = angle_turn_dir(player->turn & 0xFFFF, player->turnWanted & 0xFFFF);
            d = player->turnWanted - player->turn;
            change += abs_s32(d * gain >> 8);
            if (dir < 0) {
                player->turn -= change;
                if (player->turn < -max)
                    player->turn = -max;
            } else if (dir > 0) {
                player->turn += change;
                if (player->turn > max)
                    player->turn = max;
            }
            if ((d ^ (player->turnWanted - player->turn)) < 0)
                player->turn = player->turnWanted;
            yaw = player->turn + player->yaw;
            player->yaw = yaw;
        }

        if (player->freezeTimer == 0) {
            if (player->keys & KEY_UP) {
                player->pitchSpeed = -stats->pitchStep;
            } else if (player->keys & KEY_DOWN) {
                player->pitchSpeed = stats->pitchStep;
            } else {
                s32 d = (LEVEL - player->pitch) * 0x40 >> 8;

                if (d == 0)
                    player->pitch = LEVEL;
                if (abs_s32(d) > stats->pitchStep) {
                    if (d < 0)
                        d = -stats->pitchStep;
                    else
                        d = stats->pitchStep;
                }
                player->pitchSpeed = d;
            }
            if ((player->keys & (KEY_UP | KEY_DOWN)) && player->invertY)
                player->pitchSpeed = -player->pitchSpeed;
            player->pitch += player->pitchSpeed;
            if (player->pitchSpeed < 0) {
                if (player->pitch < LEVEL - stats->pitchMax)
                    player->pitch = LEVEL - stats->pitchMax;
            } else {
                if (player->pitch > LEVEL + stats->pitchMax)
                    player->pitch = LEVEL + stats->pitchMax;
            }
        }

        side = 0;
        if (player->freezeTimer == 0) {
            if (player->rollStep == 0 && (player->roll.left || player->roll.right))
                player->rollStep = 1;
            switch (player->rollStep) {
            case 0:
                break;
            case 1:
                player->rollTimer = stats->rollTime;
                player->rollAngle = 0;
                player->rollStep = 2;
                player->spinTimer = stats->spinFrames;
                /* fall through */
            case 2:
                side = stats->rollSpeed;
                if (--player->rollTimer == 0) {
                    player->rollAngle = 0x8000;
                    player->rollStep = 3;
                }
                break;
            case 3: {
                s32 cos;

                player->rollAngle -= stats->rollSlow;
                cos = cos_lerp(player->rollAngle);
                if (player->rollAngle < 0x4000)
                    cos = 0x100 - cos;
                else
                    cos = -cos + 0x100;
                cos /= 2;
                side = cos * stats->rollSpeed >> 8;
                if (side == 0) {
                    player->roll.left = 0;
                    player->roll.right = 0;
                    player->rollStep = 0;
                }
                break;
            }
            }
            if (player->spinTimer) {
                if (player->roll.left)
                    player->spin -= player->spinStep;
                else if (player->roll.right)
                    player->spin += player->spinStep;
                if (--player->spinTimer == 0)
                    player->spin = 0;
            }
        }

        if (player->freezeTimer == 0) {
            speed = player->speed;
            top = stats->topSpeed;
            accel = stats->accel;
            if (player->keys & KEY_A) {
                if (player->turboTimer) {
                    top = 0x800;
                    accel = 100;
                }
            } else if (player->keys & KEY_B) {
                top = stats->speed;
                accel = player->turboTimer ? 100 : 80;
            } else {
                top = stats->speed;
                accel = player->turboTimer ? 100 : stats->brake;
            }
            if (player->startTimer) {
                player->startTimer--;
                speed = player->startSpeed;
                top = speed;
                player->speed = speed;
            }
            if (player->guiding)
                top = ((stats->topSpeed - stats->speed) >> 1) + stats->speed;
            if (player->boost) {
                if (player->ringState == 2) {
                    top = 0;
                    accel = 0;
                    speed = 0;
                    player->speed = 0;
                    side = 0;
                } else if (player->ringState == 3) {
                    top = 0x900;
                    accel = 0x2000;
                }
            }
            if (player->pitch < LEVEL)
                top += cos_lerp(player->pitch) * stats->climbSlow >> 8;
            else
                top += -(cos_lerp(player->pitch) * stats->diveFast) >> 8;
            if ((player->keys & KEY_A) && speed > top && speed <= stats->diveFast + stats->topSpeed)
                accel = stats->diveAccel;
            if (speed > top && speed > stats->diveFast + stats->topSpeed)
                accel = 0x80;
        } else {
            top = 0;
            accel = 0;
            speed = 0;
            player->speed = 0;
            side = 0;
        }
        if (speed > top) {
            speed -= accel;
            if (speed < top)
                speed = top;
        } else {
            speed += accel;
            if (speed > top)
                speed = top;
        }
        player->speed = speed;
        now = speed;
        if (player->fireTimer) {
            now *= 0x80;
            now >>= 8;
        }
        player->speedNow = now;

        player->oldX = obj->x;
        player->oldY = obj->y;
        player->oldZ = obj->z;
        yaw = player->yaw;
        {
            s32 sin, cos;

            sin_cos_lerp(player->pitch, &sin, &cos);
            across = sin * player->speedNow >> 8;
            rise = cos * player->speedNow >> 8;
        }
        obj->yaw = yaw;
        {
            s32 sin, cos;

            sin_cos_lerp(yaw, &sin, &cos);
            v[0] = across * sin >> 8;
            v[2] = -(across * cos) >> 8;
            v[1] = rise;
        }
        if (player->roll.left) {
            s32 sin, cos;

            sin_cos_lerp(yaw - 0x4000, &sin, &cos);
            v[0] += sin * side >> 8;
            v[2] -= cos * side >> 8;
        } else if (player->roll.right) {
            s32 sin, cos;

            sin_cos_lerp(yaw + 0x4000, &sin, &cos);
            v[0] += sin * side >> 8;
            v[2] -= cos * side >> 8;
        }
        *(struct Velocity *)player->velocity = *(struct Velocity *)v;
        move[0] = ((player->bumpVelocity[0] - v[0]) * player->bump >> 8) + v[0];
        move[2] = ((player->bumpVelocity[2] - v[2]) * player->bump >> 8) + v[2];
        obj->x += move[0];
        obj->z += move[2];
        climb = v[1] * stats->climbScale >> 8;
        obj->y += ((player->bumpVelocity[1] - climb) * player->bump >> 8) + climb;
        ceiling = level_get_ceiling(gRaceLevel) << 8;
        if (obj->y > ceiling) {
            player->pitch = LEVEL;
            obj->y = ceiling - (obj->y - ceiling);
        }

        line[0].x = player->oldX;
        line[0].y = player->oldZ;
        line[0].z = player->oldY;
        line[1].x = obj->x;
        line[1].y = obj->z;
        line[1].z = obj->y;
        {
            struct BspPoly *poly;
            s32 n[3], back[3], p[3];

            track_collide_slide(line, &poly, &end);
            if (poly) {
                s32 dot, len, bounced, factor, depth;

                player->turboTimer = 0;
                obj->x = end.x;
                obj->z = end.y;
                obj->y = end.z;
                if (player->ai == 0)
                    snd_play(0x2C, 0x7F, 0x10000);
                obj_create(12, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);
                back[0] = -v[0];
                back[2] = -v[2];
                back[1] = -v[1];
                n[0] = poly->normal[0];
                n[1] = poly->normal[2];
                n[2] = poly->normal[1];
                depth = vec3_dot(n, back);
                vec3_scale(n, p, depth);
                player->bumpVelocity[0] = (p[0] - (back[0] << 19)) >> 19;
                player->bumpVelocity[1] = (p[1] - (back[1] << 19)) >> 19;
                player->bumpVelocity[2] = (p[2] - (back[2] << 19)) >> 19;
                player->bump = 0x100;
                dot = VEC3_DOT(v, player->bumpVelocity);
                len = VEC3_DOT(v, v);
                bounced = VEC3_DOT(player->bumpVelocity, player->bumpVelocity);
                len = sqrt_abs(len);
                bounced = sqrt_abs(bounced);
                /* by the angle between the old and the mirrored way: along a wall all
                   the speed is left, straight into it none */
                factor = div(len * bounced >> 8, dot << 8);
                factor += 0x10000;
                factor >>= 1;
                dot = factor * player->speed;
                dot >>= 16;
                player->speed = dot;
                if (n[1] > 0x2000) {
                    player->pitch -= 0x1800;
                } else {
                    s32 wall = gAtan2Func(-n[2], n[0]) & 0xFFFF;
                    s32 way = gAtan2Func(-v[2], v[0]) & 0xFFFF;

                    if (angle_turn_dir(wall, way) >= 0) {
                        player->turn -= 0x200;
                        player->turnWanted -= 0x100;
                    } else {
                        player->turn += 0x200;
                        player->turnWanted += 0x100;
                    }
                }
                player->bumpVelocity[0] >>= 1;
                player->bumpVelocity[2] >>= 1;
                player->bumpVelocity[1] >>= 1;
            }
        }
        player->bank = div(stats->tight.max, player->turnWanted << 8) * 64 + player->spin;
    }

    if (gGameMode.mode != 2) {
        next = gate_next(player->gate);
        if (gate_side(obj->x, obj->z, next) >= 0) {
            s16 newLap = 0;

            if (next < player->gate)
                newLap = 1;
            player->gate = next;
            next = gate_next(next);
            if (newLap) {
                if (player->forward) {
                    if (player->finished == 0)
                        player_lap_done(obj, player);
                    if (player->lap == gGameMode.lapCount && player->finished == 0) {
                        weapon_use_ammo(player);
                        player->weaponState = 0;
                        if (player->ai == 0) {
                            if (jiggy_won())
                                gGameMode.feReturn = 1;
                            else
                                gGameMode.feReturn = 2;
                            player_nearest_path_point(obj, player);
                        }
                        player->finished = 1;
                        player->time = gGameMode.raceTime;
                        if (player_has_camera(obj))
                            player->placeStep = 2;
                    }
                } else {
                    player->forward = 1;
                }
            }
            if (player->ai == 0) {
                if (player->guiding || player->finished)
                    player_choose_path_point(obj, next);
            } else {
                player_choose_path_point(obj, next);
            }
        } else if (gate_side(obj->x, obj->z, player->gate) < 0) {
            s32 prev = gate_prev(player->gate);

            if (prev > player->gate)
                player->forward = 0;
            player->gate = prev;
            gate_prev(player->gate);        /* the result is lost: the point stays the one ahead */
            if (player->ai == 0) {
                if (player->guiding || player->finished)
                    player_choose_path_point(obj, next);
            } else {
                player_choose_path_point(obj, next);
            }
        }
    }

    weapon_update(obj, player);
    if (player->feathers)
        obj_follow(player->feathers, obj);
    if (player->eggShield)
        obj_follow(player->eggShield, obj);
    if (player->turboTimer && --player->turboTimer == 0)
        weapon_use_ammo(player);
    if (player->flames) {
        if (--player->fireTimer == 0) {
            obj_destroy(player->flames);
            player->flames = NULL;
            obj->flags &= ~8;
        } else {
            player->flames->x = obj->x;
            player->flames->y = obj->y;
            player->flames->z = obj->z;
            obj->flags |= 8;
        }
    }
    if (player->iceBlock) {
        if (--player->freezeTimer == 0) {
            obj_destroy(player->iceBlock);
            player->iceBlock = NULL;
            obj->flags &= ~0x40;
        } else {
            if (player->freezeTimer <= 24) {
                if (player->iceShake >= 0)
                    player->iceShake += 30;
                else
                    player->iceShake -= 30;
                player->iceShake = -player->iceShake;
            }
            player->iceBlock->pieces->offsetX = player->iceShake >> 8;
            player->iceBlock->x = obj->x;
            player->iceBlock->y = obj->y + 0x800;
            player->iceBlock->z = obj->z;
            obj->flags |= 0x40;
        }
    }
    obj->moved = 1;

    switch (player->placeStep) {
    case 1:
        break;
    case 2: {
        s32 sound = snd_play(0x19, 200, 0x10000);

        player->placeSound = sound;
        if (sound == -1) {
            sfx3d_stop(player->sfx);
            player->placeSound = snd_play(0x19, 200, 0x10000);
            if (player->placeSound == sound)
                break;
        }
        if (gGameMode.racers[player->id].rank <= 2)
            player->placeStep = 3;
        else
            player->placeStep = 1;
        break;
    }
    case 3:
        if (snd_is_playing(player->placeSound))
            break;
        player->placeStep = 4;
        /* fall through */
    case 4: {
        s32 id, sound;

        switch (gGameMode.racers[player->id].rank) {
        case 0:
            id = 0x1A;
            break;
        case 1:
            id = 0x1B;
            break;
        case 2:
            id = 0x1C;
            break;
        default:
            id = -1;
            break;
        }
        sound = snd_play(id, 200, 0x10000);
        player->placeSound = sound;
        if (sound == -1) {
            sfx3d_stop(player->sfx);
            player->placeSound = snd_play(id, 200, 0x10000);
            if (player->placeSound == sound)
                break;
        }
        player->placeStep = 1;
        break;
    }
    }

    {
        s32 pitch = player->speedNow - stats->speed;
        s32 sound = -1;

        switch (obj->pieces->res) {
        case 0:
            sound = 13;
            pitch *= 0x1000;
            pitch -= 0x500000;
            break;
        case 1:
            sound = 14;
            pitch *= 0x1200;
            pitch -= 0x4A0000;
            break;
        case 2:
            sound = 15;
            pitch *= 0x1400;
            pitch -= 0x300000;
            break;
        }
        pitch = (pitch >> 8) + 0x10000;
        player->sfx = sfx3d_request(player->sfx, obj->x, obj->z, player->yaw, player->speedNow, sound, 0, pitch);
    }
}
#endif
