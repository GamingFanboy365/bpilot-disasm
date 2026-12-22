/* Set-up of the two renderers, and the pool of objects */
#include "gba.h"
#include "object.h"
#include "main.h"
#include "game.h"

#define FIRST_FREE_OBJ 10       /* 8 racers and 2 cameras come before it */

extern struct Object gObjects[256];
extern struct Object *gCameraSpare;
extern struct Object *gObjUnusedList;
extern struct Object *gObjFreeList;
extern struct Object *gObjDeleteList[128];
extern s32 gObjDeleteCount;
extern s32 gObjCount;

extern void hdma_vblank(void);
extern void *mem_alloc(u32 size, s32 align);

void level_anim_tiles_update(void)
{
    s32 i;
    s32 next, tile, count, frames, delay;
    struct LevelTileAnim *state;
    const struct TileAnim *anim;

    if (gRaceRegs.tileAnims) {
        for (i = 0; i < gRaceRegs.tileAnims->count; i++) {
            state = &gLevelTileAnims[i];
            if (state->timer > 0) {
                state->timer--;
            } else {
                anim = gRaceRegs.tileAnims->anims[i];
                tile = anim->tile;
                count = anim->count;
                frames = anim->frames;
                delay = anim->delay;
                CpuSet(anim->gfx[state->frame], (void *)(0x0600C000 + tile * 32), count * 32);
                next = state->frame + 1;
                if (next == frames)
                    next = 0;
                state->frame = next;
                state->timer = delay - 1;
            }
        }
    }
}

void race_shutdown_a_stub(void)
{
}

void race_regs_commit_b(void)
{
    hdma_vblank();
}

void race_shutdown_b_stub(void)
{
}

void obj_reset_all(void)
{
    s32 i;

    {
        u16 zero = 0;
        CpuSet(&zero, gObjects, CPU_FILL | sizeof(gObjects) / 2);
    }
    for (i = 0; i < 256; i++)
        gObjects[i].data = mem_alloc(0xA0, 8);
    gObjProcessList = NULL;
    gObjStaticHitList = NULL;
    gObjVectorHitList = NULL;
    gObjDrawList = NULL;
    gObjDrawList2 = NULL;
    gObjUnusedList = NULL;
    gObjFreeList = NULL;
    for (i = 0; i < 8; i++)
        gRacerObjects[i] = &gObjects[i];
    gCamera = &gObjects[8];
    gCameraSpare = &gObjects[9];
    for (i = FIRST_FREE_OBJ; i < 256; i++) {
        gObjects[i].next = gObjFreeList;
        gObjFreeList = &gObjects[i];
    }
    gObjDeleteCount = 0;
    for (i = 0; i < 128; i++)
        gObjDeleteList[i] = NULL;
    gObjCount = FIRST_FREE_OBJ;
}

struct Object *obj_find_class(s32 class)
{
    struct Object *obj;

    for (obj = gObjProcessList; obj; obj = obj->next) {
        if (obj->class == class)
            return obj;
    }
    return NULL;
}

struct Object *obj_find_next_class(s32 class, struct Object *obj)
{
    for (obj = obj->next; obj; obj = obj->next) {
        if (obj->class == class)
            return obj;
    }
    return NULL;
}

extern s32 ghost_exists(void);

void race_setup_import(void)
{
    s32 i;

    switch (gRaceParams.mode) {
    case 1:
        gGameSetup.mode = 0;
        break;
    case 2:
        gGameSetup.mode = 1;
        break;
    case 3:
        gGameSetup.mode = 2;
        break;
    case 4:
        gGameSetup.mode = 3;
        break;
    case 5:
        gGameSetup.mode = 4;
        break;
    case 6:
        gGameSetup.mode = 6;
        break;
    case 7:
        gGameSetup.mode = 5;
        break;
    }
    gGameSetup.racerCount = gRaceParams.racerCount;
    gGameSetup.ranking.finished = 0;
    for (i = 0; i < 8; i++) {
        gGameSetup.character[i] = gRaceParams.character[i];
        gGameSetup.startPlace[i] = gRaceParams.startPlace[i];
        gGameSetup.place[i] = -1;
    }
    if (gGameSetup.mode == 1 && ghost_exists()) {
        gGameSetup.racerCount = 2;
        gGameSetup.startPlace[1] = 1;
    }
    gGameSetup.course = gRaceParams.course;
    gGameSetup.level = gCourses[gGameSetup.course].level;
    gGameSetup.variant = gCourses[gGameSetup.course].reverse;
    gGameSetup.coins = 0;
}
