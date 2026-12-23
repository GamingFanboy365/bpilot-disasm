/* The two renderers of the race: overlay, tiles and maps of the level, H-blank DMA */
#include "gba.h"
#include "game.h"
#include "main.h"
#include "hdma.h"

#define COPY_SIZE 0x1FFFFF
#ifdef VERSION_PROTO
#define OVERLAY ((void *)0x03003E48)
#else
#define OVERLAY ((void *)0x03003E2C)
#endif
#define VIEWS 1

/* background registers from 0x0400000C on, one record per line */
struct AffineLine {
    u16 unk0[10];
    u16 pa;
    u16 pb;
    u16 pc;
    u16 pd;
    s32 x;
    s32 y;
};

extern const u8 __ovl_a_lma[];
extern const u8 __ovl_a_size[];
extern const u8 __ovl_b_lma[];
extern const u8 __ovl_b_size[];
extern const u16 gGroundBlocks[][4][2];
extern const u16 gHorizonBlocks[][4][4];
extern s32 gHdmaUnk0[VIEWS];
extern s32 gHdmaUnk1[VIEWS];
extern s32 gHdmaUnk2[VIEWS];

extern void pal_load(const u16 *palette);

#define LEVEL gLevelHeaders[gGameSetup.level]

/* draws a map of blocks of 2x4 or 4x4 tiles */
#define DRAW_MAP(map, tiles, screen, w, h, tilesX)                                          \
    for (y = 0; y < h; y++) {                                                               \
        for (x = 0; x < w; x++) {                                                           \
            block = map->blocks[map->width * (y >> 2) + (x >> tilesX / 2)];                 \
            ((u16 *)screen)[y * w + x] = tiles[block][y & 3][x & (tilesX - 1)];             \
        }                                                                                   \
    }

void race_setup_ovl_a(void)
{
    s32 y, x, block, i;

    CpuSet(__ovl_a_lma, OVERLAY, (u32)__ovl_a_size / 2 & COPY_SIZE);
    if (race_flag_get(16))
        REG16(0x04000000) = 0x3741;
    else
        REG16(0x04000000) = 0x1741;
    gRaceRegs.palette = gCourses[gGameSetup.course].palette;
    gRaceRegs.sky = gCourses[gGameSetup.course].sky;
    pal_load(gRaceRegs.palette);
    CpuSet(LEVEL.bgTiles->data, (void *)0x0600C000, LEVEL.bgTiles->count * 64 / 2 & COPY_SIZE);
    CpuSet(LEVEL.horizonTiles->data, (void *)0x06000C80, LEVEL.horizonTiles->count * 32 / 2 & COPY_SIZE);
    CpuSet(LEVEL.groundTiles->data, (void *)0x06004000, LEVEL.groundTiles->count * 64 / 2 & COPY_SIZE);
    gRaceRegs.tileAnims = LEVEL.tileAnims;
    gRaceRegs.groundMap = LEVEL.groundMap;
    gRaceRegs.horizonMap = LEVEL.horizonMap;
    gRaceRegs.skyMap = LEVEL.skyMap;
    gRaceRegs.horizonMap2 = LEVEL.horizonMap2;
    gRaceRegs.scrollNear = LEVEL.scrollNear;
    gRaceRegs.bg2Layer = LEVEL.bg2Layer;
    gRaceRegs.scrollMiddle = LEVEL.scrollMiddle;
    gRaceRegs.scrollFar = LEVEL.scrollFar;
    gRaceRegs.bg0cnt = 0x2000 | (gRaceRegs.bg2Layer == 0);
    gRaceRegs.bg1cnt = gRaceRegs.bg2Layer == 2 ? 0x2001 : 0x2002;
    gRaceRegs.bg2cnt = 0x6084 | gRaceRegs.bg2Layer;
    gRaceRegs.horizonColumn = gRaceRegs.skyColumn = gRaceRegs.horizonColumn2 = gRaceRegs.groundMinX = gRaceRegs.groundMinZ = gRaceRegs.groundMaxX = gRaceRegs.groundMaxZ = 0;
    if (gRaceRegs.tileAnims != NULL) {
        for (i = 0; i < gRaceRegs.tileAnims->count; i++) {
            gLevelTileAnims[i].frame = 0;
            gLevelTileAnims[i].timer = 0;
        }
    }
    for (x = 0; x < 32; x++)
        ((u16 *)0x06000640)[x] = 0;
    DRAW_MAP(gRaceRegs.skyMap, gGroundBlocks, 0x06000040, 16, 10, 2)
    DRAW_MAP(gRaceRegs.horizonMap, gHorizonBlocks, 0x06000180, 32, 10, 4)
    DRAW_MAP(gRaceRegs.horizonMap2, gHorizonBlocks, 0x06000400, 32, 10, 4)
    for (x = 0; x < VIEWS; x++) {
        gHdmaUnk0[x] = 0;
        gHdmaUnk1[x] = 0;
        gHdmaUnk2[x] = 0;
    }
    hdma_open(0, 0x12, (vu16 *)0x0400000C, 8, 1);
    hdma_open(1, 2, (vu16 *)0x04000050, 8, 1);
    hdma_open(2, 1, (vu16 *)0x05000000, 8, 1);
    hdma_lock(0);
    hdma_lock(1);
    hdma_lock(2);
}

/* twice the scale around the centre and a window over the left or right half; nothing calls it */
void race_lines_squeeze_half(void)
{
    struct AffineLine *line = (struct AffineLine *)gHdmaSlots[0].draw;
    s32 width = gHdmaSlots[0].width;
    u16 *backdrop = gHdmaSlots[2].draw;
    u32 pa, pc, x, y;
    s32 i, centre;
    u16 last;

    if (race_flag_get(RACE_CREDITS_LEFT)) {
        centre = 0;
        REG16(0x04000040) = 0x78;
        REG16(0x04000044) = 160;
        REG16(0x04000048) = 0x3F;
        REG16(0x0400004A) = 0x10;
    } else {
        centre = 120 << 8;
        REG16(0x04000040) = 0x78F0;
        REG16(0x04000044) = 160;
        REG16(0x04000048) = 0x3F;
        REG16(0x0400004A) = 0x10;
    }
    last = backdrop[159];
    for (i = 0; i < 160; i++) {
        pa = line->pa * 2;
        line->pa = pa;
        pc = line->pc * 2;
        line->pc = pc;
        x = line->x;
        *backdrop++ = last;
        line->x = x - ((pa * centre) >> 8);
        y = line->y;
        line->y = y - ((pc * centre) >> 8);
        line = (struct AffineLine *)((u16 *)line + width);
    }
}

void race_setup_ovl_b(void)
{
    s32 y, x, block;

    CpuSet(__ovl_b_lma, OVERLAY, (u32)__ovl_b_size / 2 & COPY_SIZE);
    REG16(0x04000000) = 0x1C42;
    gRaceRegsB.palette = gCourses[gGameSetup.course].palette;
    gRaceRegsB.sky = gCourses[gGameSetup.course].sky;
    pal_load(gRaceRegsB.palette);
    CpuSet(LEVEL.bgTiles->data, (void *)0x0600C000, LEVEL.bgTiles->count * 64 / 2 & COPY_SIZE);
    CpuSet(LEVEL.groundTiles->data, (void *)0x06008280, LEVEL.groundTiles->count * 64 / 2 & COPY_SIZE);
    gRaceRegsB.groundMap = LEVEL.groundMap;
    gRaceRegsB.skyMap = LEVEL.skyMap;
    gRaceRegsB.horizonMap = LEVEL.horizonMap;
    gRaceRegsB.horizonMap2 = LEVEL.horizonMap2;
    gRaceRegsB.horizonColumn2 = 0;
    gRaceRegsB.horizonColumn = 0;
    DRAW_MAP(gRaceRegsB.groundMap, gGroundBlocks, 0x06000000, 64, 128, 2)
    DRAW_MAP(gRaceRegsB.skyMap, gGroundBlocks, 0x06004000, 64, 128, 2)
    DRAW_MAP(gRaceRegsB.horizonMap, gGroundBlocks, 0x06008000, 16, 10, 2)
    DRAW_MAP(gRaceRegsB.horizonMap2, gGroundBlocks, 0x06008140, 16, 10, 2)
    for (x = 0; x < VIEWS; x++) {
        gHdmaUnk0[x] = 0;
        gHdmaUnk1[x] = 0;
        gHdmaUnk2[x] = 0;
    }
    hdma_open(0, 0x1A, (vu16 *)0x0400000C, 8, 1);
    hdma_open(1, 2, (vu16 *)0x04000050, 8, 1);
    hdma_open(2, 1, (vu16 *)0x05000000, 8, 1);
    hdma_lock(0);
    hdma_lock(1);
    hdma_lock(2);
}
