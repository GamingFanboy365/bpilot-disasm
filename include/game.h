#ifndef GAME_H
#define GAME_H

/* Level data and the registers of the two renderers */
#include "types.h"
#include "object.h"

struct TileBlock {
    u16 count;                  /* tiles, or pairs of tiles */
    u16 data[1];
};

struct TileAnim {
    u16 tile;
    u16 count;
    u16 frames;
    u16 delay;
    const void *gfx[1];
};

struct TileAnims {
    u32 count;
    const struct TileAnim *anims[1];
};

/* blocks of a map, numbers of 2x4 or 4x4 tile blocks */
struct BlockMap {
    u16 width;
    u16 height;
    u16 blocks[1];
};

/* limits of the play area and the floor types */
struct LevelArea {
    s32 count;
    s32 minX;
    s32 maxX;
    s32 minZ;
    s32 maxZ;
};

struct LevelHeader {
    /* 00 */ const void *unk0;
    /* 04 */ const struct TileBlock *bgTiles;
    /* 08 */ const struct TileAnims *tileAnims;
    /* 0C */ const struct TileBlock *horizonTiles;
    /* 10 */ const struct TileBlock *groundTiles;
    /* 14 */ const struct BlockMap *groundMap;
    /* 18 */ s32 bg2Layer;      /* which layer of the horizon BG2 is: 0 near, 1 middle, 2 far */
    /* 1C */ const struct BlockMap *horizonMap;
    /* 20 */ const struct BlockMap *horizonMap2;
    /* 24 */ const struct BlockMap *skyMap;
    /* 28 */ s32 scrollNear;    /* added to the scrolling of the three layers */
    /* 2C */ s32 scrollMiddle;
    /* 30 */ s32 scrollFar;
    /* 34 */ const struct LevelObject *objects;
    /* 38 */ const void *aiPaths[2];        /* struct AiPath, [1] for the reversed course */
    /* 40 */ const struct LevelArea *area;
    /* 44 */ const void *edgeLists[4];      /* struct EdgeList, [2] and [3] for the reversed course */
    /* 54 */ const void *introCamPaths[2];  /* the flight before the start, [1] reversed */
    /* 5C */ const s32 *trackNodes;
    /* 60 */ const s32 *trackNodes2;    /* mode 1 */
    /* 64 */ const s32 *checkpoints;
    /* 68 */ const s32 *checkpoints2;   /* mode 1 */
    /* 6C */ s32 autopilotPaths[2];         /* struct AutopilotPath, [1] reversed */
    /* 74 */ s32 raceMusic;
    /* 78 */ s32 music;
    /* 7C */ s32 minimap;       /* index into gSpriteTable, 0 none */
    /* 80 */ s32 minimapX;
    /* 84 */ s32 minimapY;
    /* 88 */ s32 minimapScale;
    /* 8C */ s32 unk8C;
    /* 90 */ u16 floorType;
    /* 92 */ u16 unk92;
};

struct Course {
    /* 00 */ s32 name;
    /* 04 */ s32 level;
    /* 08 */ s32 reverse;
    /* 0C */ const u16 *palette;
    /* 10 */ const void *sky;
    /* 14 */ s32 iconCount;
    /* 18 */ const void *icons;
};

struct RaceRegs {
    /* 00 */ const u16 *palette;
    /* 04 */ const void *sky;
    /* 08 */ const struct BlockMap *groundMap;
    /* 0C */ const struct BlockMap *horizonMap;
    /* 10 */ const struct BlockMap *horizonMap2;
    /* 14 */ const struct BlockMap *skyMap;
    /* 18 */ s32 bg0cnt;
    /* 1C */ s32 bg1cnt;
    /* 20 */ s32 bg2cnt;
    /* 24 */ s32 bg2Layer;      /* these four from the LevelHeader */
    /* 28 */ s32 scrollNear;
    /* 2C */ s32 scrollMiddle;
    /* 30 */ s32 scrollFar;
    /* 34 */ s32 horizonColumn; /* first column of each map in VRAM */
    /* 38 */ s32 skyColumn;
    /* 3C */ s32 horizonColumn2;
    /* 40 */ s32 groundMinX;    /* blocks of the ground map in VRAM */
    /* 44 */ s32 groundMinZ;
    /* 48 */ s32 groundMaxX;
    /* 4C */ s32 groundMaxZ;
    /* 50 */ const struct TileAnims *tileAnims;
};

struct RaceRegsB {
    /* 00 */ const u16 *palette;
    /* 04 */ const void *sky;
    /* 08 */ const struct BlockMap *groundMap;
    /* 0C */ const struct BlockMap *skyMap;
    /* 10 */ const struct BlockMap *horizonMap;
    /* 14 */ const struct BlockMap *horizonMap2;
    /* 18 */ s32 scroll;        /* added to the scrolling of the horizon */
    /* 1C */ s32 scroll2;
    /* 20 */ s32 horizonColumn; /* first column of each map in VRAM */
    /* 24 */ s32 horizonColumn2;
};

struct LevelTileAnim {
    s32 frame;
    s32 timer;
};

extern const struct LevelHeader gLevelHeaders[];
extern const struct Course gCourses[];
extern struct RaceRegs gRaceRegs;
extern struct RaceRegsB gRaceRegsB;
extern struct LevelTileAnim gLevelTileAnims[5];

#endif
