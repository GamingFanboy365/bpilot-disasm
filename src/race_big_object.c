/* Objects: the list of those that act, and the particles */
#include "racer.h"

#define PARTICLE_COUNT 68
#define PARTICLE_RESERVED 28    /* the first ones, particle_new_reserved */

/* Particle.flags, numbers of the bits */
#define PARTICLE_FALLS 10
#define PARTICLE_BOUNCES 11

extern struct Particle *gParticles;
extern u16 *gParticleFreeList;
extern u16 gParticleReservedCount;
extern u16 gParticleFreeCount;
extern const s32 gReciprocalTable[];

extern s32 mul_hi32(s32 a, s32 b) MATH_CODE;

/* The list is sorted by priority; 0 goes to its head */
void obj_add_process(struct Object *obj, s32 priority)
{
    struct Object *p, *last;
    s32 found;
    void (*act)(struct Object *obj) = gObjClassTable[obj->class].act;

    if (act) {
        obj->flags |= 1 << OBJ_PROCESS;
        obj->priority = priority;
        if (priority && (last = gObjProcessList)) {
            found = 0;
            for (p = last; p && !found; p = p->next) {
                if (p->priority >= priority) {
                    obj->prev = p->prev;
                    found = 1;
                    obj->next = p;
                    if (p->prev)
                        p->prev->next = obj;
                    else
                        gObjProcessList = obj;
                    p->prev = obj;
                }
                last = p;
            }
            if (!found) {
                obj->next = NULL;
                obj->prev = last;
                last->next = obj;
            }
        } else {
            obj->next = gObjProcessList;
            if (gObjProcessList)
                gObjProcessList->prev = obj;
            obj->prev = NULL;
            gObjProcessList = obj;
        }
    }
}

/* Turns the position into one on the screen and scales the sprites, for the objects seen by the camera */
void obj_project_to_screen(struct Object *obj)
{
    s32 m[3][4];
    s32 out[3];
    s32 in[3];
    s32 scale, sprite;
    s32 sinYaw, cosYaw, sinPitch, cosPitch;
    struct Object *camera = gCamera;

    sinYaw = (s16)sin_fx(camera->yaw);
    cosYaw = (s16)cos_fx(camera->yaw);
    sinPitch = (s16)sin_fx(camera->pitch);
    cosPitch = (s16)cos_fx(camera->pitch);
    m[1][0] = sinYaw * sinPitch >> 16;
    m[0][0] = cosPitch >> 4;
    m[0][1] = 0;
    m[2][0] = cosYaw * sinPitch >> 16;
    m[2][1] = -sinYaw >> 4;
    m[1][1] = cosYaw >> 4;
    m[1][2] = sinYaw * cosPitch >> 16;
    m[0][2] = -sinPitch >> 4;
    m[2][2] = cosYaw * cosPitch >> 16;
    m[0][3] = -((camera->x * m[0][0] + camera->z * m[0][2]) >> 8);
    m[1][3] = -((camera->x * m[1][0] + camera->y * m[1][1] + camera->z * m[1][2]) >> 8);
    m[2][3] = -((camera->x * m[2][0] + camera->y * m[2][1] + camera->z * m[2][2]) >> 8);
    in[0] = obj->x;
    in[1] = obj->y;
    in[2] = obj->z;
    out[0] = ((in[0] * m[0][0] + in[2] * m[0][2]) >> 4) + (m[0][3] << 4);
    out[1] = ((in[0] * m[1][0] + in[1] * m[1][1] + in[2] * m[1][2]) >> 4) + (m[1][3] << 4);
    out[2] = ((in[0] * m[2][0] + in[1] * m[2][1] + in[2] * m[2][2]) >> 8) + m[2][3];
    scale = gReciprocalTable[out[2] >> 4];
    obj->x = (120 - mul_hi32(out[0], scale)) << 8;
    obj->y = (80 - mul_hi32(out[1], scale)) << 8;
    for (sprite = obj->sprite; sprite != NO_SPRITE; sprite = gSpriteNext[sprite]) {
        s32 size = mul_hi32(gSprites[sprite].scale << 12, scale);

        if (size > 0x200)
            size = 0x200;
        gSprites[sprite].scaleY = size;
        gSprites[sprite].scale = size;
    }
    obj->flags |= 1 << OBJ_SCREEN;
}

static inline void particle_free(struct Particle *p, s32 i)
{
    p->life = 0;
    if (i >= PARTICLE_RESERVED)
        gParticleFreeList[gParticleFreeCount++] = i * 8;
    else
        gParticleFreeList[gParticleReservedCount++] = i * 8;
}

void particles_update(void)
{
    s32 i, y, life;
    struct Particle *p;

    if ((gFrameCount & 0x8001) != 1)
        return;
    p = gParticles;
    for (i = 0; i < PARTICLE_COUNT; i++, p++) {
        if (p->life) {
            life = p->life - 2;
            if (life <= 0) {
                particle_free(p, i);
            } else {
                p->x += p->vx * 2;
                y = p->y + p->vy * 2;
                p->z += p->vz * 2;
                if (bit_get(p->flags, PARTICLE_FALLS)) {
                    y -= 32;
                    p->vy -= 30;
                    if (p->vy < -0x500)
                        p->vy = -0x500;
                }
                if (y < 0) {
                    if (bit_get(p->flags, PARTICLE_BOUNCES)) {
                        p->life = life;
                        p->y = 0;
                        p->vy = -p->vy;
                    } else {
                        p->y = y;
                        particle_free(p, i);
                    }
                } else {
                    p->y = y;
                    p->life = life;
                }
            }
        }
    }
}
