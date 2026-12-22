/* Objects: lists, creation and removal, hitboxes; particles; the sprite pool */
#include "gba.h"
#include "object.h"
#include "main.h"

#define SPRITE_ENTRY_PARTICLES 38
#define SPRITE_ENTRY_SHADOW 39

struct Particle {
    /* 00 */ s32 x;
    /* 04 */ s32 y;
    /* 08 */ s32 z;
    /* 0C */ s32 vx;
    /* 10 */ s32 vy;
    /* 14 */ s32 vz;
    /* 18 */ s32 life;          /* 0: free */
    /* 1C */ u32 flags;
};

/* Particle.flags */
#define PARTICLE_COLLECT 9

#define PARTICLE_COUNT 68
#define PARTICLE_RESERVED 28    /* the first ones, particle_new_reserved */

/* sprite frames to be uploaded in the next vblank */
struct RsprQueue {
    s32 count;
    s32 entries[64];
    s32 nextTile;
};

extern struct Object *gObjFreeList;
extern struct Object *gObjDeleteList[128];
extern s32 gObjDeleteCount;
extern s32 gObjCount;
extern s32 gAreaMinX;
extern s32 gAreaSizeX;
extern s32 gAreaMinZ;
extern s32 gAreaSizeZ;
extern struct Particle *gParticles;
extern u16 *gParticleFreeList;
extern u16 gParticleReservedCount;
extern u16 gParticleFreeCount;
extern s32 gSpriteFreeHead;
extern s32 gSpriteFreeCount;
extern struct RsprQueue gRsprQueue[3];
extern s32 gRsprFirstTile;
extern void *gRsprBuffer1;
extern void *gRsprBuffer2;
extern u16 gRsprCache1[64];
extern u16 gRsprCache2[32];
extern u16 gRsprCache3[32];

extern void *mem_alloc(u32 size, s32 align);
extern void anim_get(s32 sprite, const void *owner, const u8 *script);
extern void spr_release_anim(s32 sprite);
extern u32 grid_span_mask(s32 lo, s32 hi, s32 areaMin, s32 areaSize) IWRAM_CODE;
extern void rspr_unpack_frame_vram(const void *frame, s32 tile) IWRAM_CODE;
s32 spr_get_info(s32 count);
void spr_free_chain(s32 sprite);

void obj_remove_process(struct Object *obj)
{
    obj->flags &= ~(1 << OBJ_PROCESS);
    if (obj->next)
        obj->next->prev = obj->prev;
    if (obj->prev)
        obj->prev->next = obj->next;
    else
        gObjProcessList = obj->next;
}

void obj_add_draw(struct Object *obj)
{
    obj->flags |= 1 << OBJ_DRAW;
    if (bit_get(obj->flags, OBJ_SCREEN)) {
        obj->drawNext = gObjDrawList;
        if (gObjDrawList)
            gObjDrawList->drawPrev = obj;
        obj->drawPrev = NULL;
        gObjDrawList = obj;
    } else {
        obj->drawNext = gObjDrawList2;
        if (gObjDrawList2)
            gObjDrawList2->drawPrev = obj;
        obj->drawPrev = NULL;
        gObjDrawList2 = obj;
    }
}

void obj_remove_draw(struct Object *obj)
{
    obj->flags &= ~(1 << OBJ_DRAW);
    if (bit_get(obj->flags, OBJ_SCREEN)) {
        if (obj->drawNext)
            obj->drawNext->drawPrev = obj->drawPrev;
        if (obj->drawPrev)
            obj->drawPrev->drawNext = obj->drawNext;
        else if (gObjDrawList == obj)
            gObjDrawList = obj->drawNext;
    } else {
        if (obj->drawNext)
            obj->drawNext->drawPrev = obj->drawPrev;
        if (obj->drawPrev)
            obj->drawPrev->drawNext = obj->drawNext;
        else if (gObjDrawList2 == obj)
            gObjDrawList2 = obj->drawNext;
    }
    obj->drawPrev = NULL;
    obj->drawNext = NULL;
}

void obj_add_static_hit(struct Object *obj)
{
    if (obj->radius == 0)
        return;
    obj->flags |= 1 << OBJ_STATIC_HIT | 1 << OBJ_HIT;
    obj->staticNext = gObjStaticHitList;
    if (gObjStaticHitList)
        gObjStaticHitList->staticPrev = obj;
    obj->staticPrev = NULL;
    gObjStaticHitList = obj;
    if (gObjClassTable[obj->class].react)
        obj->flags |= 1 << OBJ_REACT;
}

void obj_add_vector_hit(struct Object *obj)
{
    if (obj->radius == 0 || !gObjClassTable[obj->class].react)
        return;
    obj->flags |= 1 << OBJ_VECTOR_HIT | 1 << OBJ_REACT | 1 << OBJ_HIT;
    obj->vectorNext = gObjVectorHitList;
    if (gObjVectorHitList)
        gObjVectorHitList->vectorPrev = obj;
    obj->vectorPrev = NULL;
    gObjVectorHitList = obj;
}

void obj_remove_static_hit(struct Object *obj)
{
    obj->flags &= ~(1 << OBJ_STATIC_HIT | 1 << OBJ_REACT | 1 << OBJ_HIT);
    if (obj->staticNext)
        obj->staticNext->staticPrev = obj->staticPrev;
    if (obj->staticPrev)
        obj->staticPrev->staticNext = obj->staticNext;
    else
        gObjStaticHitList = obj->staticNext;
}

void obj_remove_vector_hit(struct Object *obj)
{
    obj->flags &= ~(1 << OBJ_VECTOR_HIT | 1 << OBJ_REACT | 1 << OBJ_HIT);
    if (obj->vectorNext)
        obj->vectorNext->vectorPrev = obj->vectorPrev;
    if (obj->vectorPrev)
        obj->vectorPrev->vectorNext = obj->vectorNext;
    else
        gObjVectorHitList = obj->vectorNext;
}

struct Object *obj_new(s32 class)
{
    struct Object *obj = gObjFreeList;

    if (obj) {
        gObjCount++;
        gObjFreeList = obj->next;
        obj->class = class;
        return obj;
    }
    return NULL;
}

/* Only noted here; obj_flush_deletes does it at the end of the tick */
void obj_free(struct Object *obj)
{
    if (!bit_get(obj->flags, OBJ_DELETED)) {
        obj->flags |= 1 << OBJ_DELETED;
        gObjDeleteList[gObjDeleteCount++] = obj;
    }
}

void obj_setup_sprite(struct Object *obj, s32 entry, u16 flags)
{
    s32 sprite;
    const u8 *anim;

    obj->flags |= 1 << OBJ_SPRITE;
    if (bit_get(flags, 4))
        obj->sprite = spr_get_info(2);
    else
        obj->sprite = spr_get_info(1);
    sprite = obj->sprite;
    gSprites[sprite].gfx = gSpriteTable[entry].gfx;
    gSprites[sprite].flags = gSpriteTable[entry].type;
    if (bit_get(flags, 1)) {
        anim = gSpriteTable[entry].anim;
        if (anim)
            anim_get(sprite, bit_get(flags, 5) ? (const void *)obj : anim, anim);
    }
    if (bit_get(flags, 0))
        gSprites[sprite].palette = gSpriteTable[entry].palette;
    if (bit_get(flags, 4)) {
        sprite = gSpriteNext[sprite];
        gSprites[sprite].flags = 1 << SPRITE_SHADOW;
        gSprites[sprite].gfx = gSpriteTable[SPRITE_ENTRY_SHADOW].gfx;
        gSprites[sprite].palette = gSpriteTable[SPRITE_ENTRY_SHADOW].palette;
        gSprites[sprite].scale = 0x80;
    }
    obj_add_draw(obj);
}

void obj_destroy_sprite(struct Object *obj)
{
    s32 sprite;

    if (!bit_get(obj->flags, OBJ_SPRITE))
        for (;;)
            ;
    obj->flags &= ~(1 << OBJ_SPRITE);
    for (sprite = obj->sprite; sprite != NO_SPRITE; sprite = gSpriteNext[sprite]) {
        if (gSprites[sprite].anim < 0)
            spr_release_anim(sprite);
    }
    spr_free_chain(obj->sprite);
    if (bit_get(obj->flags, OBJ_DRAW))
        obj_remove_draw(obj);
}

void obj_really_free(struct Object *obj)
{
    void *data;
    void (*free)(struct Object *obj);

    gObjCount--;
    free = gObjClassTable[obj->class].free;
    if (free)
        free(obj);
    if (bit_get(obj->flags, OBJ_PROCESS))
        obj_remove_process(obj);
    if (bit_get(obj->flags, OBJ_DRAW))
        obj_remove_draw(obj);
    if (bit_get(obj->flags, OBJ_HIT)) {
        if (bit_get(obj->flags, OBJ_STATIC_HIT))
            obj_remove_static_hit(obj);
        else if (bit_get(obj->flags, OBJ_VECTOR_HIT))
            obj_remove_vector_hit(obj);
    }
    if (bit_get(obj->flags, OBJ_SPRITE))
        obj_destroy_sprite(obj);
    data = obj->data;
    {
        u16 zero = 0;
        CpuSet(&zero, obj, CPU_FILL | sizeof(struct Object) / 2);
    }
    obj->data = data;
    {
        u16 zero = 0;
        CpuSet(&zero, data, CPU_FILL | 0xA0 / 2);
    }
    obj->next = gObjFreeList;
    gObjFreeList = obj;
}

void obj_initialise(struct Object *obj, s32 priority)
{
    void (*init)(struct Object *obj) = gObjClassTable[obj->class].init;

    if (init) {
        init(obj);
        if (!bit_get(obj->flags, OBJ_DELETED))
            obj_add_process(obj, priority);
    }
}

void obj_spawn_level_objects(const struct LevelObject *list)
{
    struct Object *obj;

    for (; list->info; list++) {
        obj = obj_new(list->info[0]);
        if (obj) {
            obj->level = list;
            obj->x = list->x << 8;
            obj->y = list->y << 8;
            obj->z = list->z << 8;
            obj_initialise(obj, 1);
        }
    }
}

void obj_flush_deletes(void)
{
    s32 i;

    for (i = 0; i < gObjDeleteCount; i++) {
        obj_really_free(gObjDeleteList[i]);
        gObjDeleteList[i] = NULL;
    }
    gObjDeleteCount = 0;
}

void obj_free_all(void)
{
    obj_flush_deletes();
    while (gObjProcessList)
        obj_really_free(gObjProcessList);
    while (gObjDrawList2)
        obj_really_free(gObjDrawList2);
    while (gObjDrawList)
        obj_really_free(gObjDrawList);
}

/* The box is a pixel larger than the radius */
void obj_set_hitbox(struct Object *obj, s32 radius, s32 height, s32 unk60, u16 flags)
{
    s32 minX, maxX, minY, maxY, minZ, maxZ;

    obj->flags |= flags;
    obj->radius = radius;
    obj->height = height;
    obj->unk60 = unk60;
    radius += 0x100;
    minX = obj->x - radius;
    maxX = obj->x + radius;
    minZ = obj->z - radius;
    maxZ = obj->z + radius;
    if (bit_get(flags, OBJ_HIT_SPHERE)) {
        minY = obj->y - radius;
        maxY = obj->y + radius;
    } else if (bit_get(flags, OBJ_HIT_COLUMN)) {
        minY = obj->y;
        maxY = obj->y + height;
    } else {
        minY = 0;
        maxY = 0;
    }
    obj->minX = minX;
    obj->maxX = maxX;
    obj->minY = minY;
    obj->maxY = maxY;
    obj->minZ = minZ;
    obj->maxZ = maxZ;
    obj->gridX = grid_span_mask(minX, maxX, gAreaMinX, gAreaSizeX);
    obj->gridZ = grid_span_mask(minZ, maxZ, gAreaMinZ, gAreaSizeZ);
}

void particles_init(void)
{
    s32 i;
    const u16 *gfx, *frames;

    gParticles = mem_alloc(PARTICLE_COUNT * sizeof(struct Particle), 8);
    gParticleFreeList = mem_alloc(PARTICLE_COUNT * 2, 0);
    gParticleReservedCount = 0;
    for (i = 0; i < PARTICLE_RESERVED; i++)
        gParticleFreeList[gParticleReservedCount++] = i * 8;
    gParticleFreeCount = gParticleReservedCount;
    for (i = 0; i < PARTICLE_COUNT - PARTICLE_RESERVED; i++)
        gParticleFreeList[gParticleFreeCount++] = (i + PARTICLE_RESERVED) * 8;
    gfx = gSpriteTable[SPRITE_ENTRY_PARTICLES].gfx;
    frames = (const u16 *)((const u8 *)gfx + gfx[0]);
    rspr_unpack_frame_vram((const u8 *)frames + frames[0] * 16, 0);
    rspr_unpack_frame_vram((const u8 *)frames + frames[1] * 16, 4);
    rspr_unpack_frame_vram((const u8 *)frames + frames[2] * 16, 8);
    rspr_unpack_frame_vram((const u8 *)frames + frames[3] * 16, 12);
    rspr_unpack_frame_vram((const u8 *)frames + frames[4] * 16, 16);
    rspr_unpack_frame_vram((const u8 *)frames + frames[5] * 16, 20);
    rspr_unpack_frame_vram((const u8 *)frames + frames[6] * 16, 24);
    rspr_unpack_frame_vram((const u8 *)frames + frames[7] * 16, 28);
    rspr_unpack_frame_vram((const u8 *)frames + frames[8] * 16, 32);
    rspr_unpack_frame_vram((const u8 *)frames + frames[9] * 16, 36);
    rspr_unpack_frame_vram((const u8 *)frames + frames[10] * 16, 40);
}

/* The free list holds the particles' offsets in words */
struct Particle *particle_new_reserved(void)
{
    if (gParticleReservedCount == 0)
        return NULL;
    gParticleReservedCount--;
    return (struct Particle *)((s32 *)gParticles + gParticleFreeList[gParticleReservedCount]);
}

struct Particle *particle_new(void)
{
    if (gParticleFreeCount == 0)
        return NULL;
    gParticleFreeCount--;
    return (struct Particle *)((s32 *)gParticles + gParticleFreeList[gParticleFreeCount]);
}

inline void particle_free(s32 i)
{
    if (i >= PARTICLE_RESERVED)
        gParticleFreeList[gParticleFreeCount++] = i * 8;
    else
        gParticleFreeList[gParticleReservedCount++] = i * 8;
}

/* Removes the particles an object touches on their way, returns how many */
s32 particles_collect(struct Object *obj)
{
    struct Particle *p;
    s32 i, start, end, step;
    s32 dx, dy, dz;
    s32 count;
    s32 x, y, z;
    s32 radius;

    x = obj->x;
    y = obj->y;
    z = obj->z;
    radius = obj->radius * obj->radius;
    count = 0;
    p = gParticles;
    for (i = 0; i < PARTICLE_COUNT; i++, p++) {
        if (p->life && bit_get(p->flags, PARTICLE_COLLECT)) {
            dx = (x - p->x) >> 8;
            dy = (y - p->y) >> 8;
            dz = (z - p->z) >> 8;
            start = dx * dx + dy * dy + dz * dz;
            dx = (x - (p->x + p->vx)) >> 8;
            dy = (y - (p->y + p->vy)) >> 8;
            dz = (z - (p->z + p->vz)) >> 8;
            end = dx * dx + dy * dy + dz * dz;
            dx = p->vx >> 8;
            dy = p->vy >> 8;
            dz = p->vz >> 8;
            step = dx * dx + dy * dy + dz * dz;
            if (start + end - step < radius) {
                p->life = 0;
                count++;
            }
        }
    }
    return count;
}

void spr_init(void)
{
    s32 i;

    gRsprBuffer1 = mem_alloc(0x800, 8);
    gRsprBuffer2 = mem_alloc(0x1000, 8);
    gSpriteFreeHead = 0;
    gSpriteFreeCount = 256;
    for (i = 0; i < 256; i++)
        gSpriteNext[i] = i + 1;
    gRsprFirstTile = 0x2C;
    {
        u16 zero = 0;
        CpuSet(&zero, gRsprQueue, CPU_FILL | sizeof(gRsprQueue) / 2);
    }
    gRsprQueue[0].nextTile = gRsprFirstTile;
    gRsprQueue[1].nextTile = gRsprFirstTile;
    gRsprQueue[2].nextTile = gRsprFirstTile;
    {
        u16 zero = 0;
        CpuSet(&zero, gRsprCache1, CPU_FILL | sizeof(gRsprCache1) / 2);
    }
    {
        u16 zero = 0;
        CpuSet(&zero, gRsprCache2, CPU_FILL | sizeof(gRsprCache2) / 2);
    }
    {
        u16 zero = 0;
        CpuSet(&zero, gRsprCache3, CPU_FILL | sizeof(gRsprCache3) / 2);
    }
}

/* Takes a chain of sprites from the pool */
s32 spr_get_info(s32 count)
{
    s32 first, last, i;

    if (gSpriteFreeCount < count)
        return NO_SPRITE;
    gSpriteFreeCount -= count;
    first = last = gSpriteFreeHead;
    for (i = 0; i < count; i++) {
        {
            u16 zero = 0;
            CpuSet(&zero, &gSprites[gSpriteFreeHead], CPU_FILL | sizeof(struct Sprite) / 2);
        }
        last = gSpriteFreeHead;
        gSprites[last].scale = 0x100;
        gSpriteFreeHead = gSpriteNext[last];
    }
    gSpriteNext[last] = NO_SPRITE;
    return first;
}

void spr_free_chain(s32 sprite)
{
    s32 next;

    do {
        next = gSpriteNext[sprite];
        gSpriteFreeCount++;
        gSpriteNext[sprite] = gSpriteFreeHead;
        gSpriteFreeHead = sprite;
        sprite = next;
    } while (sprite != NO_SPRITE);
}

/* Shadows are three quarters as large as the first sprite */
void spr_set_shadow_size(s32 sprite)
{
    s32 scale = gSprites[sprite].scale * 3 >> 2;

    do {
        if (bit_get(gSprites[sprite].flags, SPRITE_SHADOW))
            gSprites[sprite].scale = scale;
        sprite = gSpriteNext[sprite];
    } while (sprite != NO_SPRITE);
}

void spr_hide_shadow(s32 sprite)
{
    for (; sprite != NO_SPRITE; sprite = gSpriteNext[sprite]) {
        if (bit_get(gSprites[sprite].flags, SPRITE_SHADOW))
            gSprites[sprite].gfx = NULL;
    }
}

void rspr_queue_reset(void)
{
    struct RsprQueue *queue = &gRsprQueue[gDrawBuffer];

    queue->count = 0;
    queue->nextTile = gRsprFirstTile;
}

void anims_clear(void)
{
    u16 zero = 0;

    CpuSet(&zero, gAnims, CPU_FILL | sizeof(gAnims) / 2);
}
