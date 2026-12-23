/* Collisions: the paths of the objects during a frame are cut at the first hit, then go on.
   The goto out of the loop over b->vectorNext is needed: the compiler takes a block that ends with one for unlikely and
   puts it out of line, as in the ROM. The limits of the second box are one set of variables for both loops, loaded
   before the test is allowed: that decides their registers. */
#include "iwram.h"
#include "object.h"
#include "racer.h"

#define RACER_HEAVY 0x800000    /* a hit does not move it */

struct Vec3 {
    s32 x;
    s32 y;
    s32 z;
};

struct Contact {
    struct Object *a;
    struct Object *b;
    s32 time;                   /* of the way of this frame, 0x100 = all */
    s32 type;                   /* 1 on the way, 2 at the end */
};

typedef void (*ReactFunc)(struct Object *obj, struct Object *other, s32 rest);

static inline s32 info_weight(struct RacerInfo *info)
{
    if (info->flags & RACER_HEAVY)
        return 0x400;
    return info->inverseMass;
}

static inline s32 is_weapon(struct Object *a)
{
    if (a->class != 0x15 && a->class != 0x16 && a->class != 0x17 && a->class != 0x2B && a->class != 0x2C)
        return 1;
    return 0;
}

/* the plane of a ghost touches nobody */
static inline s32 obj_is_ghost(struct Object *obj)
{
    return obj->class == CLASS_PLAYER && ((struct RacerInfo *)obj->data)->isGhost != 0;
}

/* the boxes around the two ways do not touch */
static inline s32 box_misses(s32 minX, s32 minY, s32 minZ, s32 maxX, s32 maxY, s32 maxZ,
                             s32 minX2, s32 minY2, s32 minZ2, s32 maxX2, s32 maxY2, s32 maxZ2)
{
    if (minX < minX2 && maxX < minX2)
        return 1;
    if (minX > maxX2 && maxX > maxX2)
        return 1;
    if (minY < minY2 && maxY < minY2)
        return 1;
    if (minY > maxY2 && maxY > maxY2)
        return 1;
    if (minZ < minZ2 && maxZ < minZ2)
        return 1;
    return minZ > maxZ2 && maxZ > maxZ2;
}

/* moving sphere against a sphere at rest */
static inline s32 sweep_sphere(struct Object *a, struct Object *b, s32 *time)
{
    s32 dx = (a->startX - b->x) >> 4;
    s32 dy = (a->startY - b->y) >> 4;
    s32 dz = (a->startZ - b->z) >> 4;
    s32 vx = a->speedX >> 4;
    s32 vy = a->speedY >> 4;
    s32 vz = a->speedZ >> 4;
    u32 r = (a->radius + b->radius) >> 4;
    s32 dot = (dx * vx >> 4) + (dy * vy >> 4) + (dz * vz >> 4);
    s32 disc = (dot * dot >> 4) - ((dx * dx >> 4) + (dy * dy >> 4) + (dz * dz >> 4) - (r * r >> 4));
    u32 t;
    s32 hit = 0;

    if (disc >= 0) {
        s32 root = isqrt(disc << 4);

        t = -dot - root;
        if (t <= 0x10) {
            *time = t << 4;
            hit = 1;
        }
    }
    return hit;
}

/* moving sphere against a column that starts at the ground */
static inline s32 sweep_column(struct Object *a, struct Object *b, s32 *time)
{
    s32 dx = a->startX - b->x;
    s32 dz = a->startZ - b->z;
    s32 dot = (dx * a->speedX >> 8) + (dz * a->speedZ >> 8);
    s32 hit = 0;
    s32 r = a->radius + b->radius;
    s32 c = (dx * dx >> 8) + (dz * dz >> 8) - (r * r >> 8);
    u32 t = -dot - isqrt(((dot * dot >> 8) - c) << 8);

    if (t <= 0x100) {
        if (b->height >= a->startY + ((s32)t * a->speedY >> 8)) {
            *time = t;
            hit = 1;
        }
    }
    return hit;
}

/* two moving spheres */
static inline s32 sweep_spheres(struct Object *a, struct Object *b, s32 *time)
{
    s32 ax, ay, az, bx, by, bz, qa;
    s32 t = 0;
    s32 hit = 0;
    s32 r, dx, dy, dz, qb, qc, disc;

    r = a->radius + b->radius;
    r = r * r >> 8;
    ax = a->x - a->startX;
    ay = a->y - a->startY;
    az = a->z - a->startZ;
    bx = b->x - b->startX;
    by = b->y - b->startY;
    bz = b->z - b->startZ;
    qa = ((ax * ax >> 8) - (ax * bx >> 7) + (bx * bx >> 8))
       + ((ay * ay >> 8) - (ay * by >> 7) + (by * by >> 8))
       + ((az * az >> 8) - (az * bz >> 7) + (bz * bz >> 8));
    if (qa != 0) {
        dx = b->startX - a->startX;
        dy = b->startY - a->startY;
        dz = b->startZ - a->startZ;
        qb = ((dx * bx >> 7) - (ax * dx >> 7)) + ((dy * by >> 7) - (dy * ay >> 7)) + ((dz * bz >> 7) - (az * dz >> 7));
        qc = (dx * dx >> 8) + (dy * dy >> 8) + (dz * dz >> 8) - r;
        disc = (qb * qb >> 8) - (qa * qc >> 6);
        if (disc > 0) {
            t = sdiv((-qb - isqrt(disc << 8)) << 8, qa * 2);
            if (t >= 0 && t <= 0x100) {
                if (t <= 0)
                    t = 1;
                hit = 1;
            }
        }
    }
    if (!hit) {
        if (((b->x - a->x) * (b->x - a->x) + (b->y - a->y) * (b->y - a->y) + (b->z - a->z) * (b->z - a->z)) >> 8 <= r) {
            hit = 2;
            t = 0x100;
        }
    }
    *time = t;
    return hit;
}

#define OBJ_BUMP(obj, rest, impulse) do { \
    s32 roll; \
    struct RacerInfo *info; \
    info = (obj)->data; \
    roll = (s16)-info->flightHeading; \
    cosR = (s16)cos_fx(roll); \
    sinR = (s16)sin_fx(roll); \
    tx = (((obj)->speedX * cosR >> 12) + ((obj)->speedZ * sinR >> 12)) >> 1; \
    ty = (obj)->speedY >> 1; \
    tz = (((obj)->speedZ * cosR >> 12) - ((obj)->speedX * sinR >> 12)) >> 1; \
    if (tx < -400) \
        (obj)->sideSpeed = -400; \
    else if (tx > 400) \
        (obj)->sideSpeed = 400; \
    else \
        (obj)->sideSpeed = tx; \
    if (ty < -400) \
        (obj)->verticalSpeed = -400; \
    else if (ty > 400) \
        (obj)->verticalSpeed = 400; \
    else \
        (obj)->verticalSpeed = ty; \
    if (tz < -2000) \
        (obj)->forwardSpeed = -2000; \
    else if (tz > 2000) \
        (obj)->forwardSpeed = 2000; \
    else \
        (obj)->forwardSpeed = tz; \
    (obj)->x = (obj)->startX + ((obj)->speedX * rest >> 8); \
    (obj)->y = (obj)->startY + ((obj)->speedY * rest >> 8); \
    (obj)->z = (obj)->startZ + ((obj)->speedZ * rest >> 8); \
    obj_update_sweep_box(obj); \
    info = (obj)->data; \
    info->flags |= RACER_ON_ROUTE; \
    if (impulse < -200) \
        info->flags |= RACER_AIMED_AT; \
} while (0)

void obj_check_hits(void)
{
    struct Contact contacts[10];
    struct Vec3 normal;
    struct Vec3 speed;
    s32 time;
    s32 rest, count, tries;
    struct Object *a, *b;
    struct Contact *contact;
    s32 i, best, bestTime, ignore, ghost;
    s32 cosR;
    s32 sinR;
    s32 tx;
    s32 ty;
    s32 tz;

    tries = 0;
    rest = 0x100;
    while (rest > 0) {
        count = 0;
        for (a = gObjVectorHitList; a != NULL; a = a->vectorNext) {
            s32 minX, minY, minZ, maxX, maxY, maxZ;
            s32 minX2, minY2, minZ2, maxX2, maxY2, maxZ2;

            if (!(a->flags >> OBJ_DELETED & 1)) {
                minX = a->minX;
                minY = a->minY;
                minZ = a->minZ;
                maxX = a->maxX;
                maxY = a->maxY;
                maxZ = a->maxZ;
                if (is_weapon(a)) {
                    for (b = gObjStaticHitList; b != NULL; b = b->staticNext) {
                        s32 staticTime;

                        if (a->gridX & b->gridX) {
                            if (a->gridZ & b->gridZ) {
                                ignore = 0;
                                if (a->class == CLASS_COMPUTER) {
                                    if (b->class == 0x18 || b->class == 4 || b->class == 0x1B || b->class == 0x2D || b->class == 0x2E)
                                        ignore = 1;
                                }
#ifndef VERSION_PROTO
                                if (a->class == CLASS_PLAYER && ((struct RacerInfo *)a->data)->isGhost) {
                                    if (b->class == 0x2D || b->class == 0x2E)
                                        ignore = 1;
                                }
#endif
                                s32 test = 0;
                                if ((struct Object *)a->touched != b && (struct Object *)b->touched != a && !ignore) {
                                    minX2 = b->minX;
                                    minY2 = b->minY;
                                    minZ2 = b->minZ;
                                    maxX2 = b->maxX;
                                    maxY2 = b->maxY;
                                    maxZ2 = b->maxZ;
                                    test = 1;
                                }
                                if (test) {
                                    if (box_misses(minX, minY, minZ, maxX, maxY, maxZ,
                                               minX2, minY2, minZ2, maxX2, maxY2, maxZ2))
                                        continue;
                                    s32 hit = 0;

                                    if (b->flags & (1 << OBJ_HIT_SPHERE))
                                        hit = sweep_sphere(a, b, &staticTime);
                                    else if (b->flags & (1 << OBJ_HIT_COLUMN))
                                        hit = sweep_column(a, b, &staticTime);
                                    if (hit) {
                                        contacts[count].a = a;
                                        contacts[count].b = b;
                                        contacts[count].time = staticTime;
                                        count++;
                                    }
                                }
                            }
                        }
                    }
                }
                for (b = a->vectorNext; b != NULL; b = b->vectorNext) {
                    s32 hit;

                    if (!(b->flags >> OBJ_DELETED & 1)) {
                        if ((a->gridX & b->gridX) && (a->gridZ & b->gridZ)) {
                            ignore = 0;
                            if (a->class == 0x2B) {
                                if (b->class == 0x2B || b->class == 0x16 || b->class == 0x17)
                                    ignore = 1;
                                else if (b->class == CLASS_PLAYER && ((struct RacerInfo *)b->data)->isGhost)
                                    ignore = 1;
                            } else if (a->class == 0x2C) {
                                if (b->class == 0x2C || b->class == 0x15 || b->class == 0x16 || b->class == 0x17
                                                                    || b->class == CLASS_COMPUTER || b->class == CLASS_PLAYER)
                                    ignore = 1;
                            } else if (a->class == CLASS_PLAYER || a->class == CLASS_COMPUTER) {
                                if (b->class == 0x2C) {
                                    ignore = 1;
                                } else if (b->class == CLASS_PLAYER) {
                                    if (((struct RacerInfo *)a->data)->isGhost != ((struct RacerInfo *)b->data)->isGhost)
                                        ignore = 1;
                                } else if (((struct RacerInfo *)a->data)->isGhost) {
#ifdef VERSION_PROTO
                                    if (b->class == 0x2B || b->class == 0x2D || b->class == 0x2E)
                                        ignore = 1;
#else
                                    ignore = b->class == 0x2B;
#endif
                                }
#ifdef VERSION_PROTO
                            } else if (a->class == 0x2D || a->class == 0x2E) {
                                if (b->class == CLASS_PLAYER)
                                    ignore = ((struct RacerInfo *)b->data)->isGhost != 0;
#endif
                            }
                            s32 test = 0;
                            if ((struct Object *)a->touched != b && (struct Object *)b->touched != a && !ignore) {
                                minX2 = b->minX;
                                minY2 = b->minY;
                                minZ2 = b->minZ;
                                maxX2 = b->maxX;
                                maxY2 = b->maxY;
                                maxZ2 = b->maxZ;
                                test = 1;
                            }
                            if (test) {
                                if (!box_misses(minX, minY, minZ, maxX, maxY, maxZ,
                                                minX2, minY2, minZ2, maxX2, maxY2, maxZ2)) {
                                    hit = sweep_spheres(a, b, &time);
                                    if (hit) {
                                        contacts[count].time = time;
                                        contacts[count].a = a;
                                        contacts[count].b = b;
                                        contacts[count].type = hit;
                                        count++;
                                    }
                                    goto next;
                                }
                            next:;
                            }
                        }
                    }
                }
            }
        }

        best = -1;
        bestTime = 0x100;
        for (i = 0; i < count; i++) {
            contact = &contacts[i];
            if (contact->time <= bestTime) {
                best = i;
                bestTime = contact->time;
            }
        }
        if (best != -1) {
            contact = &contacts[best];
            rest = rest * (0x100 - contact->time) >> 8;
            ghost = 0;
            if (obj_is_ghost(contact->a) || obj_is_ghost(contact->b))
                ghost = 1;
            for (a = gObjVectorHitList; a != NULL; a = a->vectorNext) {
                if (obj_is_ghost(a) == ghost) {
                    s32 px, py, pz, t;

                    t = contact->time;
                    px = a->startX + (t * (a->x - a->startX) >> 8);
                    py = a->startY + (t * (a->y - a->startY) >> 8);
                    pz = a->startZ + (t * (a->z - a->startZ) >> 8);
                    a->startX = px;
                    a->startY = py;
                    a->startZ = pz;
                }
            }
            a = contact->a;
            b = contact->b;
            if ((u32)(a->class - 1) <= 1 && (u32)(b->class - 1) <= 1) {
                s32 type, dot;
                struct RacerInfo *infoA, *infoB;
                s32 scale = rest;
                s32 weightA, weightB, inverse, impulse, impulseA, impulseB, bounce;

                type = contact->type;
                normal.x = b->startX - a->startX;
                normal.y = b->startY - a->startY;
                s32 dz = b->startZ - a->startZ;
                if (type == 1) {
                    s32 radius = b->radius;

                    inverse = ram_divide(0x10000, a->radius + radius);
                    bounce = 0xCC;
                } else {
                    s32 dist = normal.x * normal.x + normal.y * normal.y + dz * dz;
                    s32 r;

                    inverse = sdiv(0x10000, isqrt(dist));
                    r = a->radius + b->radius;
                    r = r * r >> 8;
                    bounce = 0x200;
                    scale = 0x100 - sdiv(dist, r);
                }
                normal.x = normal.x * inverse >> 8;
                normal.y = normal.y * inverse >> 8;
                normal.z = dz * inverse >> 8;
                infoA = a->data;
                infoB = b->data;
                weightA = info_weight(infoA);
                weightB = info_weight(infoB);
                speed.x = a->speedX - b->speedX;
                speed.y = a->speedY - b->speedY;
                speed.z = a->speedZ - b->speedZ;
                dot = (speed.x * normal.x >> 8) + (speed.y * normal.y >> 8) + (speed.z * normal.z >> 8);
                impulse = sdiv(dot * -(bounce + 0x100), weightA + weightB);
                if ((infoA->flags & RACER_BOOST) || (infoB->flags & RACER_BOOST))
                    impulse >>= 2;
                impulseA = impulse * weightA >> 8;
                impulseB = impulse * weightB >> 8;
                infoA = a->data;
                if (!(infoA->flags & RACER_HEAVY)) {
                    a->speedX += impulseA * normal.x >> 8;
                    a->speedY += impulseA * normal.y >> 8;
                    a->speedZ += impulseA * normal.z >> 8;
                    OBJ_BUMP(a, scale, impulse);
                }
                infoB = b->data;
                if (!(infoB->flags & RACER_HEAVY)) {
                    b->speedX -= impulseB * normal.x >> 8;
                    b->speedY -= impulseB * normal.y >> 8;
                    b->speedZ -= impulseB * normal.z >> 8;
                    OBJ_BUMP(b, scale, impulse);
                }
            }
            if (a->flags >> OBJ_REACT & 1)
                ((ReactFunc)gObjClassTable[a->class].react)(a, b, rest);
            if (b->flags >> OBJ_REACT & 1)
                ((ReactFunc)gObjClassTable[b->class].react)(b, a, rest);
            if (++tries > 10) {
                for (a = gObjVectorHitList; a != NULL; a = a->vectorNext) {
                    a->x = a->prevX;
                    a->y = a->prevY;
                    a->z = a->prevZ;
                }
                rest = 0;
            }
        } else {
            rest = 0;
        }
    }
}
