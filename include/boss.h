#ifndef BOSS_H
#define BOSS_H

/* Boss races: the computer opponent, the player's plane and the objects around them */
#include "racer.h"
#include "weapon.h"

struct BossAi {
    /* 000 */ s32 unk0;
    /* 004 */ s32 unk4;
    /* 008 */ s32 heading;
    /* 00C */ s32 unkC;
    /* 010 */ s32 speed;
    /* 014 */ s32 climb;
    /* 018 */ s32 unk18[5];
    /* 02C */ s32 node;
    /* 030 */ s32 pathX[4];     /* the last four nodes, a ring */
    /* 040 */ s32 pathY[4];
    /* 050 */ s32 pathZ[4];
    /* 060 */ s32 pathFirst;
    /* 064 */ s32 x;
    /* 068 */ s32 y;
    /* 06C */ s32 z;
    /* 070 */ s32 pathPosX;
    /* 074 */ s32 pathPosY;
    /* 078 */ s32 pathPosZ;
    /* 07C */ s32 unk7C[3];
    /* 088 */ s32 unk88;
    /* 08C */ s32 unk8C;
    /* 090 */ s32 unk90[11];
    /* 0BC */ s32 spin;
    /* 0C0 */ s32 spinSpeed;
    /* 0C4 */ s32 hitSpeed;     /* speed when it was hit */
    /* 0C8 */ s32 unkC8[5];
    /* 0DC */ s32 maxY;
    /* 0E0 */ s32 minY;
    /* 0E4 */ s32 unkE4;
    /* 0E8 */ s32 unkE8[8];
    /* 108 */ s32 weave;        /* sideways speed */
    /* 10C */ s32 unk10C;
    /* 110 */ s32 unk110[2];    /* the first of each pair bends the pitch of the engine */
    /* 118 */ s32 unk118[2];
    /* 120 */ s32 unk120;
    /* 124 */ s32 hitTimer;
    /* 128 */ s32 unk128;       /* from the CharInfo */
    /* 12C */ s32 unk12C;
    /* 130 */ s32 enginePitch;
    /* 134 */ s32 engineVolume;
    /* 138 */ s32 state;        /* 7 hit or beaten */
    /* 13C */ s32 unk13C[6];    /* from the CharInfo */
    /* 154 */ s32 unk154[2];
    /* 15C */ s32 unk15C[2];
    /* 164 */ s32 unk164[10];
    /* 18C */ s32 unk18C;
    /* 190 */ s32 unk190[2];
    /* 198 */ s32 unk198[10];
    /* 1C0 */ s32 unk1C0[3];    /* from the CharInfo */
    /* 1CC */ s32 unk1CC[3];
    /* 1D8 */ s32 maxVolume;
    /* 1DC */ s32 maxVolume2;
};
extern struct BossAi gBossAi;

/* Object.data of a boss-race plane is a struct RacerInfo, of which: */
#define BOSS_HEALTH(obj) (*(s32 *)((u8 *)(obj)->data + 0x84))       /* 0x10000 full */
#define BOSS_DISTANCE(obj) (*(s32 *)((u8 *)(obj)->data + 0x90))     /* square of the distance to the player */

/* More of the RacerInfo of a boss */
struct BossPlane {
    /* 00 */ u8 unk0[0x38];
    /* 38 */ u16 heading2;
    /* 3C */ s32 x;
    /* 40 */ s32 y;
    /* 44 */ s32 z;
};

extern const struct AiPathNode *gCompBossPathNodes;
extern const struct AiPathLink *gCompBossPathLinks;
extern s16 gCompBossPathHeader;
extern s16 gCompBossPathCount;
extern const s32 gBossDamageFactor[8];

s32 boss_choose_next_node(struct Object *obj, struct BossAi *ai, s32 node);
s32 boss_node_height(struct Object *obj, struct BossAi *ai, const struct AiPathNode *node);
void boss_on_hit(struct Object *obj, struct Object *other);

#endif
