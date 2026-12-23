/* Props of the courses: people, signs, plants, shadows, falling rocks and snow, the start lights */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_util.h"

extern struct RaceMode gGameMode;
extern struct { s32 x, z, height, pitch, yaw; } gView;
extern u16 gVoxelViewDistance;

extern s32 voxel_get_height(s32 x, s32 z);
extern void *heap_alloc(s32 size, u8 flags);
extern s32 mod(s32 d, s32 n);
extern s32 snd_play(s32 id, s32 volume, s32 pitch);
extern u32 rand_sync_next(void);
extern void race_timers_add(void);
extern void piece_anim_pingpong(struct Piece *piece, s32 speed);

void snowflake_restart(struct Object *obj);

struct StartLights {            /* 0x2C bytes */
    /* 00 */ s32 count;
    /* 04 */ struct Object *lamps[6];
    /* 1C */ u32 state;
    /* 20 */ s16 timer;
    /* 22 */ s16 time;
    /* 24 */ s32 unk24;
    /* 28 */ s16 palette;
    /* 2A */ u8 beeps;
};

void explorer_init(struct Object *obj)
{
    obj->viewMargin = 3;
    obj->flags |= 0x4000;
    obj->y = voxel_get_height(obj->x >> 8, obj->z >> 8) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void explorer_update(struct Object *obj)
{
    piece_anim_pingpong(obj->pieces, 0x90);
}

void explorer_destroy(struct Object *obj)
{
}

void tiptup_init(struct Object *obj)
{
    obj->viewMargin = 3;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 10) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void tiptup_update(struct Object *obj)
{
}

void tiptup_destroy(struct Object *obj)
{
}

void gobi_init(struct Object *obj)
{
    obj->viewMargin = 3;
    obj->flags |= 0x4000;
    obj->y = voxel_get_height(obj->x >> 8, obj->z >> 8) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void gobi_update(struct Object *obj)
{
}

void gobi_destroy(struct Object *obj)
{
}

void lady_init(struct Object *obj)
{
    obj->viewMargin = 3;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 15) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void lady_update(struct Object *obj)
{
}

void lady_destroy(struct Object *obj)
{
}

void map_sign_init(struct Object *obj)
{
    obj->viewMargin = 3;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 30) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void map_sign_update(struct Object *obj)
{
}

void map_sign_destroy(struct Object *obj)
{
}

void snowman_init(struct Object *obj)
{
    obj->viewMargin = 3;
    obj->flags |= 0x4000;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + 30) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void snowman_update(struct Object *obj)
{
}

void snowman_destroy(struct Object *obj)
{
}

/* The shadow of the plane that it belongs to */
void shadow_init(struct Object *obj)
{
    obj->viewMargin = 4;
    obj->flags |= 0x4004;
}

void shadow_update(struct Object *obj)
{
    struct Object *owner = obj->u.shadow.obj;

    obj->x = owner->x;
    obj->z = owner->z;
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) << 8) + 0x400;
}

void shadow_destroy(struct Object *obj)
{
}

void shadow_attach(struct Object *obj, struct Object *owner)
{
    obj->u.shadow.obj = owner;
    obj->u.shadow.serial = (s16)owner->serial;
    shadow_update(obj);
}

/* Makes four rocks and goes away */
void rock_spawner_init(struct Object *obj)
{
    s32 i;

    for (i = 0; i < 4; i++)
        obj_create(0x3C, 0, obj->x >> 8, obj->y >> 8, obj->z >> 8);
    obj_kill(obj);
}

void rock_spawner_update(struct Object *obj)
{
}

void rock_spawner_destroy(struct Object *obj)
{
}

void rock_restart(struct Object *obj)
{
    u32 r;

    obj->x = (obj->u.rock.startX << 8) + rand_range(-0x600, 0x600);
    obj->z = (obj->u.rock.startZ << 8) + rand_range(-0x600, 0x600);
    obj->y = (obj->u.rock.startY << 8) + 0xF00;
    obj->u.rock.speedX = rand_range(-48, 48);
    obj->u.rock.speedZ = rand_range(-48, 48);
    obj->u.rock.speedY = rand_range(0x200, 0x300);
    obj->u.rock.timer = rand_range(30, 60);
    obj->flags &= ~3;
    r = rand_sync_next();
    if (r & 1)
        obj->flags |= 1;
    if (r & 2)
        obj->flags |= 2;
}

void rock_init(struct Object *obj)
{
    obj->viewMargin = 2;
    obj->flags |= 0x4004;
    obj->u.rock.startX = obj->x >> 8;
    obj->u.rock.startY = obj->y >> 8;
    obj->u.rock.startZ = obj->z >> 8;
    rock_restart(obj);
}

/* Thrown up from the volcano, without gravity */
void rock_update(struct Object *obj)
{
    if (obj->u.rock.timer) {
        obj->x += obj->u.rock.speedX;
        obj->z += obj->u.rock.speedZ;
        obj->y += obj->u.rock.speedY;
        obj->u.rock.timer--;
    } else {
        rock_restart(obj);
    }
}

void rock_destroy(struct Object *obj)
{
}

/* Makes eight snowflakes and goes away */
void snow_spawner_init(struct Object *obj)
{
    s32 i;

    for (i = 0; i < 8; i++)
        obj_create(0x3E, 4, 0, 0, 0);
    obj_kill(obj);
}

void snow_spawner_update(struct Object *obj)
{
}

void snow_spawner_destroy(struct Object *obj)
{
}

void snowflake_init(struct Object *obj)
{
    obj->viewMargin = 2;
    obj->flags |= 0x4000;
    snowflake_restart(obj);
}

void snowflake_update(struct Object *obj)
{
    obj->y -= obj->u.snowflake.speed;
    if (obj->y < obj->u.snowflake.floor)
        snowflake_restart(obj);
}

void snowflake_destroy(struct Object *obj)
{
}

/* Starts again somewhere in the field of view */
void snowflake_restart(struct Object *obj)
{
    s32 from = gView.yaw - 0x150000;
    s32 to = gView.yaw + 0x150000;
    s32 near = gVoxelViewDistance >> 3;
    s32 far = gVoxelViewDistance;
    s32 sin, cos;
    s32 angle, dist;
    u32 r;

    angle = rand_range(from, to) >> 8;
    dist = rand_range(near, far);
    sin_cos_lerp(angle, &sin, &cos);
    obj->x = gView.x + sin * dist;
    obj->z = gView.z - cos * dist;
    obj->y = 0x10000;
    obj->u.snowflake.speed = rand_range(0x500, 0x600);
    r = rand_sync_next();
    obj->flags &= ~3;
    if (r & 1)
        obj->flags |= 1;
    if (r & 2)
        obj->flags |= 2;
    obj->u.snowflake.floor = voxel_get_height(obj->x >> 8, obj->z >> 8) << 8;
}

void start_lights_init(struct Object *obj)
{
    struct StartLights *lights = obj->u.lights = heap_alloc(sizeof(struct StartLights), 8);
    struct LayoutRecord *record = obj->record;

    obj->viewMargin = 5;
    obj->flags |= 0x4000;
    obj->y = record->z << 8;
    obj->yaw = record->yaw;
    lights->palette = 0x76;
    lights->state = 1;
}

/* Runs the start of the race: three beeps, then a random wait, then green */
void start_lights_update(struct Object *obj)
{
    struct StartLights *lights = obj->u.lights;
    s32 last = 0;
    s32 i, n;

    switch (lights->state) {
    case 0:
        break;
    case 1:
        if (lights->count == 0) {
            struct Object *o;

            for (o = gObjWorldHead; o; o = o->next) {
                switch ((u32)o->type) {
                case 4:
                case 5:
                case 6:
                    lights->lamps[lights->count++] = o;
                    break;
                }
            }
        }
        lights->state = 2;
        lights->timer = 30;
        gRaceState->phase = 0;
        break;
    case 2:
        if (--lights->timer)
            break;
        lights->time = 0;
        gRaceState->startDelay = rand(10) + 30;
        lights->state = 3;
        lights->palette = 0x76;
        /* fall through */
    case 3:
        gRaceState->phase = 1;
        if (lights->timer == 0) {
            if (lights->palette == 0x76)
                lights->palette = 0x73;
            else if (lights->palette == 0x73)
                lights->palette = 0x76;
            lights->timer = 4;
        }
        lights->timer--;
        if (mod(10, lights->time) == 0) {
            switch (lights->beeps++) {
            case 0:
                snd_play(0x10, 0x7F, 0x10000);
                break;
            case 1:
                snd_play(0x11, 0x7F, 0x10000);
                break;
            case 2:
                snd_play(0x12, 0x7F, 0x10000);
                break;
            }
        }
        if (++lights->time == gRaceState->startDelay) {
            lights->state = 4;
            lights->timer = 30;
            snd_play(0x13, 0x7F, 0x10000);
            gRaceState->startBoost = 0x800;
        }
        break;
    case 4:
        if (lights->timer == 0) {
            lights->palette = 0x76;
        } else {
            lights->palette = 0x75;
            lights->timer--;
        }
        gRaceState->phase = 2;
        for (n = 0; n < gGameMode.racerCount; n++) {
            if (gPlayerObjects[n]->u.player->lap == gGameMode.lapCount) {
                last = 1;
                lights->palette = 0x72;
                break;
            }
        }
        gRaceState->startBoost -= 0x40;
        if (gRaceState->startBoost < 0)
            gRaceState->startBoost = 0;
        break;
    }
    for (i = 0; i < lights->count; i++) {
        struct Object *lamp = lights->lamps[i];

        lamp->pieces->palette = lights->palette;
        if (last) {
            switch (lamp->pieces->res) {
            case 0x1D:
                piece_free_sprite(lamp->pieces);
                lamp->pieces->res = 0x20;
                break;
            case 0x1E:
                piece_free_sprite(lamp->pieces);
                lamp->pieces->res = 0x21;
                break;
            case 0x1F:
                piece_free_sprite(lamp->pieces);
                lamp->pieces->res = 0x22;
                break;
            case 0x20:
            case 0x21:
            case 0x22:
                break;
            }
        }
    }
    if (gRaceState->phase == 2)
        race_timers_add();
}

void start_lights_destroy(struct Object *obj)
{
}

void start_lamp_init(struct Object *obj)
{
    struct LayoutRecord *record = obj->record;

    obj->viewMargin = 1;
    obj->pieces->anim = 0;
    obj->pieces->frame = 0;
    obj->flags |= 0x4000;
    obj->y = record->z << 8;
    obj->yaw = record->yaw;
}

void start_lamp_update(struct Object *obj)
{
}

void start_lamp_destroy(struct Object *obj)
{
}

void plant_init(struct Object *obj)
{
    s32 height;

    obj->viewMargin = 8;
    obj->flags |= 0x4000;
    switch (obj->type) {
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
        height = 40;
        break;
    case 0x21:
        height = 10;
        break;
    case 0x22:
        height = 20;
        break;
    case 0x20:
    case 0x29:
    default:
        height = 0;
        break;
    }
    obj->y = (voxel_get_height(obj->x >> 8, obj->z >> 8) + height) << 8;
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
}

void plant_update(struct Object *obj)
{
}

void plant_destroy(struct Object *obj)
{
}

/* The last thing of class 1 that was hit, apart from one object */
struct Object *hit_list_find_other(struct Hit *hit, struct Object *obj)
{
    struct Object *other = 0;

    for (; hit; hit = hit->next) {
        if (hit->class == 1 && hit->obj != obj)
            other = hit->obj;
    }
    return other;
}

#endif
