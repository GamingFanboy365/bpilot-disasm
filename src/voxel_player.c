/* The player object: its weapons, collisions and the way along the course */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_camera.h"
#include "voxel_util.h"

extern struct RaceMode gGameMode;
extern struct PlayerInit gPlayerInit;
extern const struct PlaneStatsRange gAiPlaneStats[3];
extern const struct PlaneStats gCharPlaneStats[9][3];
extern const s32 gCharRacerSprites[9];
extern u8 gLinkActive;
extern s32 (*gAtan2Func)(s32 x, s32 y);
extern u32 (*gIsqrtFunc)(u32 x);
extern vu16 gJoyHeld;
extern const s16 gSinTable256[];

extern s32 snd_play(s32 id, s32 volume, s32 pitch);
extern s32 snd_is_playing(s32 handle);
extern s32 div(s32 d, s32 n);
extern void *heap_alloc(s32 size, u8 flags);
extern void sfx3d_stop(s32 id);
extern s32 line_side(s32 x, s32 z, s32 px, s32 pz, s32 dx, s32 dz);
extern s32 waypoint_type_has_target(s32 type);
extern void vec3_scale(const s32 *v, s32 *out, s32 factor);
extern void hud_split_time_show(s32 time, s32 character, s32 kind, s32 frames);
extern void hud_hide(void);
extern void hud_show(void);
extern s32 wipe_lines_start(void);
extern void camera_set_target(struct Object *obj);
extern void camera_set_mode2(s32 mode);
extern void camera_start(s32 mode);
extern void camera_spectate_update(void);
extern void guided_egg_release(struct Object *obj, struct Player *player);
extern void obj_colliders_enable(struct Object *obj);

void weapon_use_ammo(struct Player *player);
s32 player_has_camera(struct Object *obj);
struct Object *camera_get_player(void);
void vec3_lerp(s32 *out, const s32 *a, const s32 *b, s32 t);
void player_choose_path_point(struct Object *obj, s32 gate);
void player_nearest_path_point(struct Object *obj, struct Player *player);
void double_tap_update(s32 key, struct DoubleTap *tap, s32 direction);

struct RingTouch {
    u8 touched;
    struct Object *ring;
};

void player_handle_hits(struct Object *obj, struct RingTouch *touch);
void player_find_path_segment(struct Object *obj);

/* The AI's plane gets values of its own, between two limits; the players' ones go by character and plane */
void player_init(struct Object *obj)
{
    struct Player *player;
    struct LayoutRecord *record;
    struct PlaneStats *stats;
    s32 res;

    player = obj->u.player = heap_alloc(sizeof(struct Player), 8);
    record = obj->record;
    res = -1;
    switch (gPlayerInit.plane) {
    case 0:
        res = 0;
        break;
    case 1:
        res = 1;
        break;
    case 2:
        res = 2;
        break;
    }
    piece_add(&obj->pieces, res, 0);
    player->character = gPlayerInit.character;
    piece_add(&obj->pieces, gCharRacerSprites[gPlayerInit.character], 0);
    player->input = gPlayerInit.input;
    switch ((u32)player->input) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        break;
    case 6:
        player->ai = 1;
        break;
    }
    obj->viewMargin = 8;
    obj->pieces->anim = 0;
    obj->pieces->frame = 0;
    obj->flags |= 0x200;
    obj->flags |= 0x10000;
    player->yaw = record->yaw;
    player->pitch = 0x4000;
    stats = &player->stats;
    if (player->ai) {
        const struct PlaneStatsRange *range;

        switch (gPlayerInit.plane) {
        case 0:
            range = &gAiPlaneStats[0];
            break;
        case 1:
            range = &gAiPlaneStats[1];
            break;
        case 2:
            range = &gAiPlaneStats[2];
            break;
        default:
            range = NULL;
            break;
        }
        stats->turnReturn = range->values[0][0] + rand(range->values[0][1] - range->values[0][0]);
        stats->speed = range->values[1][0] + rand(range->values[1][1] - range->values[1][0]);
        stats->topSpeed = range->values[2][0] + rand(range->values[2][1] - range->values[2][0]);
        stats->accel = range->values[3][0] + rand(range->values[3][1] - range->values[3][0]);
        stats->brake = range->values[4][0] + rand(range->values[4][1] - range->values[4][0]);
        stats->diveAccel = range->values[5][0] + rand(range->values[5][1] - range->values[5][0]);
        stats->climbSlow = range->values2[0][0] + rand(range->values2[0][1] - range->values2[0][0]);
        stats->diveFast = range->values2[1][0] + rand(range->values2[1][1] - range->values2[1][0]);
        stats->climbScale = range->values3[0][0] + rand(range->values3[0][1] - range->values3[0][0]);
        stats->climbStep = range->values3[1][0] + rand(range->values3[1][1] - range->values3[1][0]);
        stats->pitchStep = range->values3[2][0] + rand(range->values3[2][1] - range->values3[2][0]);
        stats->pitchMax = range->values3[3][0] + rand(range->values3[3][1] - range->values3[3][0]);
        stats->normal.step = range->values3[4][0] + rand(range->values3[4][1] - range->values3[4][0]);
        stats->normal.accel = range->values3[5][0] + rand(range->values3[5][1] - range->values3[5][0]);
        stats->normal.gain = range->values3[6][0] + rand(range->values3[6][1] - range->values3[6][0]);
        stats->normal.max = range->values3[7][0] + rand(range->values3[7][1] - range->values3[7][0]);
        stats->tight.step = range->values3[8][0] + rand(range->values3[8][1] - range->values3[8][0]);
        stats->tight.accel = range->values3[9][0] + rand(range->values3[9][1] - range->values3[9][0]);
        stats->tight.gain = range->values3[10][0] + rand(range->values3[10][1] - range->values3[10][0]);
        stats->tight.max = range->values3[11][0] + rand(range->values3[11][1] - range->values3[11][0]);
        stats->rollSpeed = range->values3[12][0] + rand(range->values3[12][1] - range->values3[12][0]);
        stats->rollTime = range->values3[13][0] + rand(range->values3[13][1] - range->values3[13][0]);
        stats->rollSlow = range->values3[14][0] + rand(range->values3[14][1] - range->values3[14][0]);
        stats->spinFrames = range->spinFrames[0] + rand(range->spinFrames[1] - range->spinFrames[0]);
    } else {
        const struct PlaneStats *from = NULL;

        switch ((u32)gPlayerInit.character) {
        case 0:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[0][0];
                break;
            case 1:
                from = &gCharPlaneStats[0][1];
                break;
            case 2:
                from = &gCharPlaneStats[0][2];
                break;
            }
            break;
        case 1:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[1][0];
                break;
            case 1:
                from = &gCharPlaneStats[1][1];
                break;
            case 2:
                from = &gCharPlaneStats[1][2];
                break;
            }
            break;
        case 2:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[2][0];
                break;
            case 1:
                from = &gCharPlaneStats[2][1];
                break;
            case 2:
                from = &gCharPlaneStats[2][2];
                break;
            }
            break;
        case 3:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[3][0];
                break;
            case 1:
                from = &gCharPlaneStats[3][1];
                break;
            case 2:
                from = &gCharPlaneStats[3][2];
                break;
            }
            break;
        case 4:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[4][0];
                break;
            case 1:
                from = &gCharPlaneStats[4][1];
                break;
            case 2:
                from = &gCharPlaneStats[4][2];
                break;
            }
            break;
        case 5:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[5][0];
                break;
            case 1:
                from = &gCharPlaneStats[5][1];
                break;
            case 2:
                from = &gCharPlaneStats[5][2];
                break;
            }
            break;
        case 6:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[6][0];
                break;
            case 1:
                from = &gCharPlaneStats[6][1];
                break;
            case 2:
                from = &gCharPlaneStats[6][2];
                break;
            }
            break;
        case 7:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[7][0];
                break;
            case 1:
                from = &gCharPlaneStats[7][1];
                break;
            case 2:
                from = &gCharPlaneStats[7][2];
                break;
            }
            break;
        case 8:
            switch (gPlayerInit.plane) {
            case 0:
                from = &gCharPlaneStats[8][0];
                break;
            case 1:
                from = &gCharPlaneStats[8][1];
                break;
            case 2:
                from = &gCharPlaneStats[8][2];
                break;
            }
            break;
        }
        *stats = *from;
    }
    {
        s32 turn = 0x10000;

        player->spinStep = div(player->stats.spinFrames, turn);
    }
    player->invertY = gPlayerInit.invertY;
    player->speed = stats->speed;
    player->startWait = -1;
    if (gGameMode.mode != 2)
        player_find_path_segment(obj);
    player->sfx = -1;
    player->placeStep = 1;
    player->lockSound = -1;
    player->oldX = obj->x;
    player->oldY = obj->y;
    player->oldZ = obj->z;
    player->feathers = NULL;
    player->eggShield = NULL;
}

void player_destroy(struct Object *obj)
{
    sfx3d_stop(obj->u.player->sfx);
}

/* Three guided eggs and ice mines, one of the others */
void weapon_set_ammo(struct Player *player)
{
    player->ammo = 1;
    switch (player->weapon) {
    case 5:
    case 7:
        player->ammo = 3;
        break;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 8:
        break;
    }
}

/* L: stops the roulette, fires, lets go of the guided egg */
void weapon_key_update(struct Player *player, s32 pressed, s32 held)
{
    switch (player->weaponState) {
    case 0:
        break;
    case 1:
        player->rouletteTimer--;
        if ((pressed & 0x200) || player->rouletteTimer == 0) {
            weapon_set_ammo(player);
            player->weaponState = 2;
        }
        break;
    case 2:
        if (player->guidedEgg) {
            if (!(held & 0x200))
                player->release = 1;
        } else if (player->freezeTimer == 0 && (pressed & 0x200)) {
            player->fire = 1;
        }
        break;
    }
}

void weapon_update(struct Object *obj, struct Player *player)
{
    s32 weapon;

    switch (player->weaponState) {
    case 0:
        break;
    case 1:
        if (player->rouletteStep == 0) {
            do {
                weapon = rand(9);
            } while (weapon == player->weapon);
            player->weapon = weapon;
            player->rouletteStep = 1;
        }
        player->rouletteStep--;
        break;
    case 2:
        if (player->guidedEgg) {
            if (player->eggWait && --player->eggWait)
                break;
            if (player->release) {
                weapon_use_ammo(player);
                break;
            }
            if (player->guiding)
                break;
            if (player->ai == 0) {
                player_nearest_path_point(obj, player);
                camera_set_target(player->guidedEgg);
                camera_set_mode2(2);
                camera_start(2);
                hud_hide();
                wipe_lines_start();
                gRaceState->wipe = 4;
                gRaceState->wipeLines = 0;
            }
            player->guidedEgg->u.guided.guided = 1;
            player->guiding = 1;
        } else if (player->fire) {
            player->fire = 0;
            switch (player->weapon) {
            case 2:
                if (player->turboTimer == 0)
                    player->turboTimer = 10000;
                break;
            case 0: {
                struct Object *shot = obj_create(0x38, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                shot->u.feathers.owner = obj;
                player->feathers = shot;
                break;
            }
            case 1:
            case 3:
                break;
            case 4: {
                struct Object *shot = obj_create(9, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                shot->u.egg.owner = obj;
                shot->yaw = obj->yaw;
                shot->u.egg.speed = player->speed;
                weapon_use_ammo(player);
                break;
            }
            case 5: {
                struct Object *shot = obj_create(10, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                player->release = 0;
                player->guidedEgg = shot;
                player->eggWait = 5;
                shot->x = obj->x;
                shot->y = obj->y;
                shot->z = obj->z;
                shot->yaw = obj->yaw;
                shot->u.guided.speed = player->speed;
                shot->u.guided.invertY = player->invertY;
                shot->u.guided.owner = obj;
                break;
            }
            case 6: {
                struct Object *shot = obj_create(0x11, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                shot->u.egg.owner = obj;
                shot->yaw = (obj->yaw + 0x8000) & 0xFFFF;
                shot->u.egg.speed = -player->speed;
                weapon_use_ammo(player);
                break;
            }
            case 7: {
                struct Object *shot = obj_create(0x12, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                shot->u.mine.owner = obj;
                weapon_use_ammo(player);
                break;
            }
            case 8:
                switch (player->character) {
                case 7: {
                    struct Object *shot = obj_create(0x39, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                    shot->u.boulder.owner = obj;
                    break;
                }
                case 1: {
                    struct Object *shot = obj_create(0x3A, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);

                    shot->u.shield.owner = obj;
                    player->eggShield = shot;
                    break;
                }
                }
                player->weaponState = 0;
                weapon_use_ammo(player);
                break;
            }
        }
        break;
    }
}

void camera_return_to_player(void)
{
    camera_set_target(gPlayerObjects[gGameMode.myLinkId]);
    camera_set_mode2(1);
    camera_start(2);
    hud_show();
    gRaceState->wipeLines = 2;
}

/* Time against the leader, or of the second one against a player who leads */
void player_lap_done(struct Object *obj, struct Player *player)
{
    s32 i;

    switch (gGameMode.mode) {
    case 1:
    case 8:
    case 0x10:
        if (gGameMode.racers[player->id].rank == 0) {
            gGameMode.lapTimes[player->lap] = gGameMode.raceTime;
        } else if (player_has_camera(obj)) {
            i = 0;
            while (gGameMode.racers[i].rank != 0)
                i++;
            hud_split_time_show(gGameMode.raceTime - gGameMode.lapTimes[player->lap], gGameMode.racers[i].character, 0, 30);
        } else if (gGameMode.racers[player->id].rank == 1 && gGameMode.racers[camera_get_player()->u.player->id].rank == 0) {
            hud_split_time_show(gGameMode.raceTime - gGameMode.lapTimes[player->lap], player->character, 1, 30);
        }
        break;
    case 4:
        if (player->lap != gGameMode.lapCount && player->id == gGameMode.myLinkId) {
            gGameMode.lapTimes[player->lap] = gGameMode.lapTime;
            hud_split_time_show(gGameMode.lapTime, -1, -1, 30);
            gGameMode.lapTime = 0;
        }
        break;
    }
    if (player->finished == 0) {
        s32 sound;

        player->lap++;
        sound = -1;
        if (player_has_camera(obj)) {
            if (player->lap == gGameMode.lapCount - 1) {
                snd_play(0x18, 200, 0x10000);
            } else if (player->lap != gGameMode.lapCount) {
                switch (player->lap) {
                case 1:
                    sound = 0x15;
                    break;
                case 2:
                    sound = 0x16;
                    break;
                case 3:
                    sound = 0x17;
                    break;
                }
                snd_play(sound, 200, 0x10000);
            }
        }
    }
}

void weapon_roulette_start(struct Player *player)
{
    if (player->weaponState == 0) {
        player->weaponState = 1;
        player->rouletteTimer = 100;
    }
}

void weapon_use_ammo(struct Player *player)
{
    if (player->guidedEgg && player->guidedEgg->type == 10)
        guided_egg_release(player->guidedEgg, player);
    if (--player->ammo == 0)
        player->weaponState = 0;
}

void target_cursor_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x4000;
}

void target_cursor_update(struct Object *obj)
{
}

void target_cursor_destroy(struct Object *obj)
{
}

void crash_star_init(struct Object *obj)
{
    obj->viewMargin = 1;
    obj->flags |= 0x24000;
    obj->pieces->layer = 0;
}

void crash_star_update(struct Object *obj)
{
    if (obj_anim_once(obj, 0x100))
        obj_kill(obj);
}

void crash_star_destroy(struct Object *obj)
{
}

void player_freeze(struct Object *obj, struct Player *player)
{
    player->iceBlock = obj_create(15, 4, 0, 0, 0);
    player->freezeTimer = 100;
}

void player_set_on_fire(struct Object *obj, struct Player *player)
{
    player->flames = obj_create(14, 4, obj->x >> 8, obj->y >> 8, obj->z >> 8);
    player->fireTimer = 200;
}

struct Object *camera_get_player(void)
{
    s32 i;

    for (i = 0; i < gGameMode.racerCount; i++) {
        if (player_has_camera(gPlayerObjects[i]))
            return gPlayerObjects[i];
    }
    return 0;
}

/* Keys of all frames since the last one that was drawn; input 2 and up are the linked players */
void player_get_keys(s32 input, s32 *count, u16 **held, u16 **pressed)
{
    if (gLinkActive) {
        *count = gRaceState->inputCount[input - 2];
        *held = gRaceState->keysHeld[input - 2];
        *pressed = gRaceState->keysPressed[input - 2];
    } else {
        *count = gRaceState->inputCount[0];
        *held = gRaceState->keysHeld[0];
        *pressed = gRaceState->keysPressed[0];
    }
}

/* Where the planes are and how fast, for the collisions between them */
void race_frame_begin(void)
{
    s32 i;

    for (i = 0; i < gGameMode.racerCount; i++) {
        struct Object *obj = gPlayerObjects[i];
        struct Player *player = obj->u.player;
        struct RaceMotion *motion = &gRaceState->motion[player->id];

        motion->pos[0] = obj->x;
        motion->pos[1] = obj->y;
        motion->pos[2] = obj->z;
        vec3_lerp(motion->velocity, player->bumpVelocity, player->velocity, player->bump);
    }
    gRaceState->hitPairCount = 0;
    camera_spectate_update();
    gRaceState->targetCount = 0;
}

/* Every plane that a missile is after gets a cursor; it turns and beeps faster when the missile is near */
void target_cursors_update(void)
{
    s32 dist[8];
    s16 nearest[8];
    struct RaceTarget *t;
    s32 i, d;

    for (i = 0; i < gGameMode.racerCount; i++) {
        dist[i] = 0x7FFFFFFF;
        nearest[i] = -1;
    }
    t = gRaceState->targets;
    for (i = 0; i < gRaceState->targetCount; t++, i++) {
        struct Object *missile = t->missile;
        struct Object *plane = t->plane;
        s32 dx = (missile->x - plane->x) >> 4;
        s32 dz = (missile->z - plane->z) >> 4;
        s32 id;

        d = dx * dx + dz * dz;
        id = plane->u.player->id;
        if (d < dist[id]) {
            dist[id] = d;
            nearest[id] = i;
        }
    }
    for (i = 0; i < gGameMode.racerCount; i++) {
        if (nearest[i] != -1) {
            struct Object *plane, *cursor;

            t = &gRaceState->targets[nearest[i]];
            if (t->plane->u.player->targetCursor == 0) {
                struct Object *cursor = obj_create(0x10, 4, 0, 0, 0);

                t->plane->u.player->targetCursor = cursor;
                switch ((u32)t->kind) {
                case 1:
                    break;
                case 2:
                    cursor->pieces->palette = 0x4F;
                    break;
                case 3:
                    cursor->pieces->palette = 13;
                    break;
                }
            }
            d = sqrt_abs(dist[i]);
            d = 0x460 - d;
            d *= 1000;
            d >>= 8;
            plane = t->plane;
            cursor = plane->u.player->targetCursor;
            cursor->u.cursor.angle += d;
            cursor->pieces->angle = cursor->u.cursor.angle >> 8;
            cursor->x = plane->x;
            cursor->y = plane->y;
            cursor->z = plane->z;
            if (gCamera.target == plane || (gCamera.follow == CAM_INSIDE && gGameMode.myLinkId == plane->u.player->id)) {
                if (!snd_is_playing(plane->u.player->lockSound)) {
                    cursor->u.cursor.beep += d;
                    if (cursor->u.cursor.beep >= 0x1100) {
                        cursor->u.cursor.beep -= 0x1100;
                        snd_play(0x2E, 0x7F, 0x10000);
                    }
                }
            }
        } else if (gPlayerObjects[i]->u.player->targetCursor) {
            obj_destroy(gPlayerObjects[i]->u.player->targetCursor);
            gPlayerObjects[i]->u.player->targetCursor = 0;
        }
    }
}

s32 pos_angle_to(s32 *from, s32 *to)
{
    s32 dx = from[0] - to[0];
    s32 dz = from[1] - to[1];

    return gAtan2Func(-dz, dx) & 0xFFFF;
}

void vec_from_angle(s32 *out, s32 angle, s32 length)
{
    s32 sin, cos;

    sin_cos_lerp(angle, &sin, &cos);
    out[0] = sin * length >> 8;
    out[2] = -(cos * length) >> 8;
    out[1] = 0;
}

/* The part of b - a along the line between two points */
void vec_project_on_line(s32 x, s32 z, s32 y, s32 *a, s32 x2, s32 z2, s32 y2, s32 *b, s32 *out)
{
    s32 d[3], n[3];
    s32 dx, dy, dz, len;

    d[0] = b[0] - a[0];
    d[1] = b[1] - a[1];
    d[2] = b[2] - a[2];
    dx = x2 - x;
    dy = y2 - y;
    dz = z2 - z;
    len = dx * dx + dy * dy + dz * dz;
    len = gIsqrtFunc(len >= 0 ? len : -len);
    len = div(len, 0x1000000);
    n[0] = dx * len >> 10;
    n[1] = dy * len >> 10;
    n[2] = dz * len >> 10;
    len = vec3_dot(n, d);
    vec3_scale(n, out, len);
}

#define VEC3_ADD(o, a, b) \
    o[0] = a[0] + b[0]; \
    o[1] = a[1] + b[1]; \
    o[2] = a[2] + b[2]
#define VEC3_SUB(o, a, b) \
    o[0] = a[0] - b[0]; \
    o[1] = a[1] - b[1]; \
    o[2] = a[2] - b[2]
#define VEC3_MUL(o, a, k) \
    o[0] = a[0] * (k) >> 16; \
    o[1] = a[1] * (k) >> 16; \
    o[2] = a[2] * (k) >> 16

#define VEC3_SQUARE(a) (a[0] * a[0] + a[1] * a[1] + a[2] * a[2])

/* k = 0x100: all a, 0: all b */
static inline void vec3_mix(s32 *o, s32 *a, s32 *b, s32 k)
{
    o[0] = ((a[0] - b[0]) * k >> 8) + b[0];
    o[1] = ((a[1] - b[1]) * k >> 8) + b[1];
    o[2] = ((a[2] - b[2]) * k >> 8) + b[2];
}

static inline s32 abs_s32(s32 x)
{
    if (x < 0)
        return -x;
    return x;
}

void player_sparkle_reset(struct Object *obj)
{
    obj->u.player->sparkleTimer = 0;
}

/* A spark somewhere at the plane every third frame */
void player_sparkle_update(struct Object *obj)
{
    if (obj->u.player->sparkleTimer == 0) {
        s32 x = obj->x;
        s32 y = obj->y;
        s32 z = obj->z;

        x += rand_range(-0x800, 0x800);
        y += rand_range(-0x800, 0x800);
        x >>= 8;
        y >>= 8;
        z >>= 8;
        obj_create(0x15, 4, x, y, z);
        obj->u.player->sparkleTimer = 2;
    } else {
        obj->u.player->sparkleTimer--;
    }
}

/* Between which gates is a plane that starts somewhere? */
void player_find_path_segment(struct Object *obj)
{
    struct Player *player = obj->u.player;
    struct Waypoint *w;
    s32 i, j, gate, count;
    struct Gate *g;

    player->lap = 0;
    player->forward = 0;
    for (i = 0; i < gRaceState->gateCount; i++) {
        if (gate_side(obj->x, obj->z, i) >= 0) {
            s32 next = gate_next(i);

            if (gate_side(obj->x, obj->z, next) < 0) {
                struct Gate *a = &gRaceState->gates[i];
                struct Gate *b = &gRaceState->gates[next];
                s32 x = a->x;
                s32 z = a->z;
                s32 dx = b->x - x;
                s32 dz = b->z - z;

                if (line_side(obj->x, obj->z, x, z, dx, dz) < 0) {
                    x = a->x + a->dx;
                    z = a->z + a->dz;
                    dx = b->x + b->dx - x;
                    dz = b->z + b->dz - z;
                    if (line_side(obj->x, obj->z, x, z, dx, dz) >= 0) {
                        player->gate = i;
                        break;
                    }
                }
            }
        }
    }
    gate = gate_next(player->gate);
    g = &gRaceState->gates[gate];
    w = g->waypoints;
    count = g->waypointCount;
    for (j = 0; j < g->waypointCount; w++, j++) {
        if (w->id == 0)
            break;
    }
    player->waypoint = w;
    player_choose_path_point(obj, gate);
}

/* The point of the next gate; a fork is a matter of luck */
void player_choose_path_point(struct Object *obj, s32 gate)
{
    struct Player *player = obj->u.player;
    s32 id = player->waypoint->id;
    struct Gate *g = &gRaceState->gates[gate];
    struct Waypoint *w = g->waypoints;
    s32 found[10];
    s32 i, n;

    for (i = 0; i < g->waypointCount; w++, i++) {
        if (w->id == id)
            break;
    }
    if (w->kind == 0) {
        player->waypoint = w;
    } else if (w->kind == 1) {
        struct Waypoint *list = g->waypoints;
        s32 pick;

        n = 0;
        for (i = 0; i < g->waypointCount; i++) {
            if (list[i].kind == 1)
                found[n++] = i;
        }
        pick = rand(n);
        player->waypoint = &list[found[pick]];
    } else if (waypoint_type_has_target(w->kind)) {
        s32 wanted = w->kind - 2;
        struct Waypoint *list = g->waypoints;

        for (i = 0; i < g->waypointCount; i++) {
            if (list[i].id == wanted)
                break;
        }
        player->waypoint = &list[i];
    }
    switch (player->waypoint->heightKind) {
    case 0:
        break;
    case 1:
    case 2:
        player->heightTimer = 0;
        break;
    }
}

void player_check_hits(struct Object *obj)
{
    struct Player *player = obj->u.player;
    struct RingTouch touch;

    touch.touched = 0;
    if (obj->hits)
        player_handle_hits(obj, &touch);
    if (touch.touched) {
        struct LayoutRecord *record = touch.ring->record;

        player->boost = 1;
        player->ringState = 1;
        player->ringY = record->id << 8;
        player->ringYaw = record->yaw;
    }
}

/* A and B held for eight frames end a roll */
void player_view_key_update(struct Player *player, s32 held)
{
    if ((held & 3) == 3) {
        if (player->viewKeyTimer && --player->viewKeyTimer)
            return;
        player->roll.state = 0;
    } else {
        player->viewKeyTimer = 8;
    }
}

void player_roll_key_update(struct Player *player, s32 held)
{
    double_tap_update(held & 0x100, &player->roll, held & 0x30);
}

/* R twice within 16 frames: rolls to the side of the direction key */
void double_tap_update(s32 key, struct DoubleTap *tap, s32 direction)
{
    switch (tap->state) {
    case 0:
        if (key)
            break;
        tap->state = 1;
        tap->timer = 0;
        /* fall through */
    case 1:
        if (!key)
            break;
        tap->state = 2;
        tap->timer = 0;
        /* fall through */
    case 2:
        if (key) {
            if (tap->timer > 15) {
                tap->state = 0;
                tap->timer = 0;
            }
            break;
        }
        tap->state = 3;
        tap->timer = 0;
        /* fall through */
    case 3:
        if (key) {
            tap->state = 0;
            tap->timer = 0;
            if (direction & 0x20)
                tap->left = 1;
            else if (direction & 0x10)
                tap->right = 1;
        } else if (tap->timer > 15) {
            tap->state = 0;
            tap->timer = 0;
        }
        break;
    }
    tap->timer++;
}

/* SELECT held: the plane goes where the keys say; with R up, down and sideways */
s32 debug_free_move(struct Object *obj, struct Player *player)
{
    if (gJoyHeld & 4) {
        if (gJoyHeld & 0x100) {
            if (gJoyHeld & 0x40)
                obj->y += 0x600;
            if (gJoyHeld & 0x80)
                obj->y -= 0x600;
            if (gJoyHeld & 0x10) {
                obj->x += gSinTable256[(u8)((player->yaw >> 8) + 64)] * 6;
                obj->z -= gSinTable256[(u8)((player->yaw >> 8) + 128)] * 6;
            }
            if (gJoyHeld & 0x20) {
                obj->x += gSinTable256[(u8)((player->yaw >> 8) - 64)] * 6;
                obj->z -= gSinTable256[player->yaw >> 8] * 6;
            }
        } else {
            if (gJoyHeld & 0x40) {
                obj->x += gSinTable256[player->yaw >> 8] * 6;
                obj->z -= gSinTable256[(u8)((player->yaw >> 8) + 64)] * 6;
            }
            if (gJoyHeld & 0x80) {
                obj->x -= gSinTable256[player->yaw >> 8] * 6;
                obj->z += gSinTable256[(u8)((player->yaw >> 8) + 64)] * 6;
            }
            if (gJoyHeld & 0x10)
                player->yaw += 0x400;
            if (gJoyHeld & 0x20)
                player->yaw -= 0x400;
        }
        player->roll.left = 0;
        player->roll.right = 0;
        player->roll.state = 0;
        player->spinTimer = 0;
        return 1;
    }
    return 0;
}

/* What the plane touched in this frame: other planes, weapons, things to collect, rings */
void player_handle_hits(struct Object *obj, struct RingTouch *touch)
{
    struct Hit *hit;
    struct Player *player = obj->u.player;

    for (hit = obj->hits; hit; hit = hit->next) {
        struct Object *other = hit->obj;

        switch (hit->class) {
        case 1: {
            /* both go back to where they touched; this one bounces off the way of the other */
            struct RaceMotion *me = &gRaceState->motion[player->id];
            struct RaceMotion *it = &gRaceState->motion[other->u.player->id];
            s32 b[3], a[3], v[3], bounce[3], back1[3], back2[3], p1[3], p2[3], n[3], pos[3];
            s32 dist, len, d, t, i, count, dx, dy, dz;
            struct RaceHitPair *pair;

            dist = obj->colliders->box.radius + other->colliders->box.radius;
            VEC3_SUB(a, me->pos, me->velocity);
            VEC3_SUB(b, it->pos, it->velocity);
            dx = a[0] - b[0];
            dy = a[1] - b[1];
            dz = a[2] - b[2];
            d = dx * dx + dy * dy + dz * dz;
            d = sqrt_abs(d);
            dist = d - dist;
            d = VEC3_SQUARE(me->velocity);
            d = sqrt_abs(d);
            len = d;
            d = VEC3_SQUARE(it->velocity);
            d = sqrt_abs(d);
            len += d;
            dist <<= 16;
            t = div(len, dist);
            VEC3_MUL(back1, me->velocity, t);
            VEC3_MUL(back2, it->velocity, t);
            VEC3_ADD(p1, a, back1);
            VEC3_ADD(p2, b, back2);
            vec3_mix(v, player->bumpVelocity, player->velocity, player->bump);
            vec_project_on_line(p1[0], p1[2], p1[1], v, p2[0], p2[2], p2[1], it->velocity, bounce);
            player->bumpVelocity[0] = ((v[0] << 19) + bounce[0]) >> 19;
            player->bumpVelocity[1] = ((v[1] << 19) + bounce[1]) >> 19;
            player->bumpVelocity[2] = ((v[2] << 19) + bounce[2]) >> 19;
            player->bump = 0x110;
            {
                s32 c1 = player->character;
                s32 c2 = other->u.player->character;

                count = gRaceState->hitPairCount;
                pair = gRaceState->hitPairs;
                for (i = 0; i < count; pair++, i++) {
                    if (pair->a != c2)
                        continue;
                    if (pair->b == c1)
                        break;
                }
                if (i == count) {
                    s32 nx = p2[0] - p1[0];
                    s32 ny = p2[1] - p1[1];
                    s32 nz = p2[2] - p1[2];
                    s32 d = nx * nx + ny * ny + nz * nz;

                    d = gIsqrtFunc(d);
                    d = abs_s32(d);
                    d = div(d, 0x1000000);
                    n[0] = nx * d >> 8;
                    n[1] = ny * d >> 8;
                    n[2] = nz * d >> 8;
                    VEC3_MUL(n, n, obj->colliders->box.radius);
                    VEC3_ADD(pos, p1, n);
                    if (player->ai == 0)
                        snd_play(0x2B, 0x7F, 0x10000);
                    obj_create(12, 4, pos[0] >> 8, pos[1] >> 8, pos[2] >> 8);
                    /* pair has moved on by count already */
                    pair[count].a = c1;
                    pair[count].b = c2;
                    gRaceState->hitPairCount++;
                }
            }
            break;
        }
        case 2:
            switch ((u32)other->type) {
            case 9:
                if (other->u.egg.owner != obj) {
                    obj_destroy(other);
                    player_set_on_fire(obj, player);
                }
                break;
            case 8:
                if (other->u.saucer.owner != obj)
                    obj_destroy(other);
                break;
            case 10:
                if (other->u.guided.owner != obj) {
                    guided_egg_release(other, other->u.guided.owner->u.player);
                    obj_destroy(other);
                    player_set_on_fire(obj, player);
                }
                break;
            case 0x11:
                if (other->u.egg.owner != obj) {
                    obj_destroy(other);
                    player_freeze(obj, player);
                }
                break;
            case 0x12:
                if (other->u.mine.owner != obj) {
                    obj_destroy(other);
                    player_freeze(obj, player);
                }
                break;
            case 0x3A:
                break;
            }
            break;
        case 3:
            switch ((u32)other->type) {
            case 0x13:
                if (obj->u.player->id == gGameMode.myLinkId) {
                    gGameMode.jiggyResult++;
                    other->u.note.touched = 1;
                } else {
                    obj_colliders_enable(other);
                }
                break;
            case 0x35:
                other->u.page.touched = 1;
                break;
            case 0x34:
                if (obj->u.player->id == gGameMode.myLinkId) {
                    snd_play(0, 200, 0x10000);
                    weapon_roulette_start(player);
                }
                other->u.honeycomb.touched = 1;
                break;
            case 0x3F:
            case 0x40:
                if ((obj->u.player->id == 0 && other->type == 0x3F) || (obj->u.player->id == 1 && other->type == 0x40)) {
                    other->u.note.touched = 1;
                    other->u.note.carrier = obj;
                } else {
                    obj_colliders_enable(other);
                }
                break;
            }
            break;
        case 4:
            switch ((u32)other->type) {
            case 0x14:
                if (touch->ring != other) {
                    touch->touched = 1;
                    touch->ring = other;
                }
                break;
            case 0x16:
            case 0x17:
            case 0x18:
            case 0x19:
            case 0x1A:
            case 0x1B:
            case 0x1C:
            case 0x1D:
            case 0x1E:
            case 0x1F:
            case 0x20:
            case 0x21:
            case 0x22:
            case 0x23:
            case 0x24:
            case 0x25:
            case 0x26:
            case 0x27:
            case 0x28:
            case 0x29:
            case 0x2A:
            case 0x2B:
            case 0x2C:
            case 0x2D:
            case 0x2E:
            case 0x2F:
                break;
            case 0x48: {
                struct Object *hoop = other;

                if ((obj->u.player->id == 0 && hoop->u.hoop.state[0] == 1) || (obj->u.player->id == 1 && hoop->u.hoop.state[1] == 1)) {
                    hoop->u.hoop.touched = 1;
                    hoop->u.hoop.player = obj;
                }
                break;
            }
            }
            break;
        }
    }
}

#endif
