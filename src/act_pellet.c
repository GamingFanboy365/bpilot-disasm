/* A pellet: a hit test that flies along with a particle */
#include "racer.h"
#include "weapon.h"

extern struct Particle *particle_new(void);

/* Object.data */
struct Pellet {
    /* 00 */ struct Particle *particle;
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 target;        /* racer it steers to, -1 none */
};
#define PELLET(obj) ((struct Pellet *)(obj)->data)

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
