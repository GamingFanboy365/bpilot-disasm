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
    /* 18 */ s32 unk18;
    /* 1C */ const struct BlockMap *horizonMap;
    /* 20 */ const struct BlockMap *horizonMap2;
    /* 24 */ const struct BlockMap *unk24;
    /* 28 */ s32 unk28;
    /* 2C */ s32 unk2C;
    /* 30 */ s32 unk30;
    /* 34 */ const struct LevelObject *objects;
    /* 38 */ const void *unk38[2];
    /* 40 */ const struct LevelArea *area;
    /* 44 */ const void *unk44[6];
    /* 5C */ const s32 *trackNodes;
    /* 60 */ const s32 *trackNodes2;    /* mode 1 */
    /* 64 */ const s32 *checkpoints;
    /* 68 */ const s32 *checkpoints2;   /* mode 1 */
    /* 6C */ s32 unk6C[3];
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
    /* 14 */ const struct BlockMap *unk14;
    /* 18 */ s32 bg0cnt;
    /* 1C */ s32 bg1cnt;
    /* 20 */ s32 bg2cnt;
    /* 24 */ s32 unk24;
    /* 28 */ s32 unk28;
    /* 2C */ s32 unk2C;
    /* 30 */ s32 unk30;
    /* 34 */ s32 unk34;
    /* 38 */ s32 unk38;
    /* 3C */ s32 unk3C;
    /* 40 */ s32 unk40;
    /* 44 */ s32 unk44;
    /* 48 */ s32 unk48;
    /* 4C */ s32 unk4C;
    /* 50 */ const struct TileAnims *tileAnims;
};

struct RaceRegsB {
    /* 00 */ const u16 *palette;
    /* 04 */ const void *sky;
    /* 08 */ const struct BlockMap *groundMap;
    /* 0C */ const struct BlockMap *unkC;
    /* 10 */ const struct BlockMap *horizonMap;
    /* 14 */ const struct BlockMap *horizonMap2;
    /* 18 */ s32 unk18;
    /* 1C */ s32 unk1C;
    /* 20 */ s32 unk20;
    /* 24 */ s32 unk24;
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
