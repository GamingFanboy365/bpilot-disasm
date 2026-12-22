/* A pellet: a hit test that flies along with a particle */
#include "racer.h"
#include "weapon.h"

extern struct Particle *particle_new(void);
extern const struct CharInfo *char_info(s32 character);

/* Object.data */
struct Pellet {
    /* 00 */ struct Particle *particle;
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 target;        /* racer it steers to, -1 none */
};
#define PELLET(obj) ((struct Pellet *)(obj)->data)

#define WITHIN(angle, limit) ((angle) >= -(limit) && (angle) <= (limit))

/* Fires a pellet from the nose of the plane. In a boss fight it follows the other plane if that is in front,
   and the boss only fires then. */
s32 weapon_launch(struct Object *obj)
{
    s32 cosRoll = (s16)cos_fx(obj->roll);
    s32 sinRoll = (s16)sin_fx(obj->roll);
    s32 cosYaw = (s16)cos_fx(obj->yaw);
    s32 sinYaw = (s16)sin_fx(obj->yaw);
    s32 cosPitch = (s16)cos_fx(obj->pitch);
    s32 sinPitch = (s16)sin_fx(obj->pitch);
    const struct CharInfo *info = char_info(gGameSetup.character[RACER_INFO(obj)->index]);
    s32 up = info->pelletUp;
    s32 front = info->pelletFront;
    s32 px, py, pz, x, y, z, climb, elevation, turn, result, target;
    struct Object *racer, *pellet;

    x = (((-sinRoll * cosPitch >> 12) + ((cosRoll * sinYaw >> 12) * sinPitch >> 12)) * up >> 12) + ((cosYaw * sinPitch >> 12) * front >> 12);
    y = ((cosRoll * cosYaw >> 12) * up >> 12) - (sinYaw * front >> 12);
    z = (((sinRoll * sinPitch >> 12) + ((cosRoll * sinYaw >> 12) * cosPitch >> 12)) * up >> 12) + ((cosYaw * cosPitch >> 12) * front >> 12);
    px = obj->x + x;
    py = obj->y + y;
    pz = obj->z + z;
    result = 0;
    target = -1;
    if (gGameSetup.mode == 3) {
        if (RACER_INFO(obj)->index == gLocalPlayerIndex)
            racer = gRacerObjects[1];
        else
            racer = gRacerObjects[0];
        x = racer->x - px;
        y = racer->y - py;
        z = racer->z - pz;
        elevation = ram_atan2(y, isqrt(x * x + z * z));
        turn = ram_atan2(x, z);
        turn = angle_diff_iwram(obj->pitch, turn);
        climb = angle_diff_iwram(obj->yaw, -elevation);
        if (RACER_INFO(obj)->index == gLocalPlayerIndex) {
            result = 1;
            if (WITHIN(turn, 0x888) && WITHIN(climb, 0x888))
                target = RACER_INFO(racer)->index;
        } else if (WITHIN(turn, 0x888) && WITHIN(climb, 0x888)) {
            result = 1;
            if (WITHIN(turn, 0x16C) && WITHIN(climb, 0x16C))
                target = RACER_INFO(racer)->index;
        }
    } else {
        result = 1;
    }
    if (result) {
        pellet = obj_new(0x2B);
        PELLET(pellet)->owner = RACER_INFO(obj)->index;
        PELLET(pellet)->target = target;
        pellet->x = px;
        pellet->y = py;
        pellet->z = pz;
        pellet->speedX = sinPitch * cosYaw >> 12;
        pellet->speedY = -sinYaw;
        pellet->speedZ = cosPitch * cosYaw >> 12;
        *(struct Object **)&pellet->touched = obj;
        obj_initialise(pellet, 0);
        if (bit_get(pellet->flags, OBJ_DELETED)) {
            if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                gamesfx_play(0xDE, 127, 0x10000, 1, 4, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0xDE, 127, 0x10000, 2, 4, 0);
        } else {
            if (RACER_INFO(obj)->index == gLocalPlayerIndex)
                gamesfx_play(0xDD, 60, 0x10000, 1, 4, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0xDD, 127, 0x10000, 2, 4, 0);
        }
    }
    return result;
}

void init_pellet(struct Object *obj)
{
    struct Particle *particle;

    obj->flags = 1;
    particle = particle_new();
    if (particle) {
        particle->x = obj->x;
        particle->y = obj->y;
        particle->z = obj->z;
        particle->vx = 0;
        particle->vy = 0;
        particle->vz = 0;
        particle->life = 60;
        particle->flags = 0x12A;
        PELLET(obj)->particle = particle;
        PELLET(obj)->timer = 30;
        obj_set_hitbox(obj, 0x80, 0, 0, 0x400);
        obj_add_vector_hit(obj);
    } else {
        obj_free(obj);
    }
}

/* sdiv of racer.h with the sign in one expression: other code before the optimizer is done */
static inline s32 signed_div(s32 num, s32 denom)
{
    s32 r = ram_divide(num < 0 ? -num : num, denom < 0 ? -denom : denom);

    return (num ^ denom) < 0 ? -r : r;
}

/* With a target it turns towards it */
void act_pellet(struct Object *obj)
{
    struct Particle *particle;
    struct Object *target;
    s32 dx, dy, dz, nx, ny, nz, vx, vy, vz, length, d;
    s32 homing = PELLET(obj)->target != -1;

    if (homing) {
        target = gRacerObjects[PELLET(obj)->target];
        dx = target->x;
        dx -= obj->x;
        dy = target->y - obj->y;
        dz = target->z - obj->z;
        length = isqrt(dx * dx + dy * dy + dz * dz);
        nx = signed_div(dx << 12, length);
        ny = signed_div(dy << 12, length);
        nz = signed_div(dz << 12, length);
        vx = obj->speedX;
        vy = obj->speedY;
        vz = obj->speedZ;
        d = 0x1000 - ((vx * nx >> 12) + (vy * ny >> 12) + (vz * nz >> 12));
        vx += nx * d >> 12;
        vy += ny * d >> 12;
        vz += nz * d >> 12;
        length = isqrt(vx * vx + vy * vy + vz * vz);
        obj->speedX = signed_div(vx << 12, length);
        obj->speedY = signed_div(vy << 12, length);
        obj->speedZ = signed_div(vz << 12, length);
    }
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    dx = obj->speedX * 5000 >> 12;
    dy = obj->speedY * 5000 >> 12;
    dz = obj->speedZ * 5000 >> 12;
    obj->x += dx;
    obj->y += dy;
    obj->z += dz;
    obj_update_sweep_box(obj);
    particle = PELLET(obj)->particle;
    particle->x = obj->x;
    particle->y = obj->y;
    particle->z = obj->z;
    PELLET(obj)->timer -= 2;
    if (PELLET(obj)->timer <= 0 || (u32)obj->y > 8000) {
        if (particle->life)
            particle->life = 1;
        obj_free(obj);
    }
}

/* It stops where it hit */
void react_pellet(struct Object *obj, struct Object *other)
{
    struct Particle *particle = PELLET(obj)->particle;

    particle->x = obj->prevX;
    particle->y = obj->prevY;
    particle->z = obj->prevZ;
    particle->vx = 0;
    particle->vy = 0;
    particle->vz = 0;
    if (particle->life)
        particle->life = 1;
    obj_free(obj);
}

/* class sfx_boss */
void init_sfx_boss(struct Object *obj)
{
    s32 *data;

    obj->flags = 1;
    data = obj->data;
    data[2] = -1;
    data[0] = -1;
    data[1] = -1;
}
