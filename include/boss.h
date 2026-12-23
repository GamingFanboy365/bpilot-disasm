#ifndef BOSS_H
#define BOSS_H

/* Boss races: the computer opponent, the player's plane and the objects around them */
#include "racer.h"
#include "weapon.h"

struct BossAi {
    /* 000 */ s32 bank;
    /* 004 */ s32 nose;         /* up and down */
    /* 008 */ s32 heading;
    /* 00C */ s32 turn;         /* added to the heading */
    /* 010 */ s32 speed;
    /* 014 */ s32 climb;
    /* 018 */ s32 unk18[3];
    /* 024 */ s32 pathSpeed;
    /* 028 */ s32 pathTime;     /* 0..0xFFF between two nodes */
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
    /* 07C */ s32 side;         /* distance from the path */
    /* 080 */ s32 sideTimer;    /* 0..0x40 for one move to the side */
    /* 084 */ s32 sideMove;
    /* 088 */ s32 riseTimer;    /* the same up and down */
    /* 08C */ s32 riseMove;
    /* 090 */ s32 unk90[10];
    /* 0B8 */ s32 noseTarget;
    /* 0BC */ s32 spin;
    /* 0C0 */ s32 spinSpeed;
    /* 0C4 */ s32 hitSpeed;     /* speed when it was hit */
    /* 0C8 */ s32 unkC8[5];
    /* 0DC */ s32 maxY;
    /* 0E0 */ s32 minY;
    /* 0E4 */ s32 passNode;     /* node ahead where it changes places with the player, -1 none */
    /* 0E8 */ s32 unkE8;
    /* 0EC */ s32 noseOffset;   /* added to the nose; nothing sets it, so it stays 0 */
    /* 0F0 */ s32 dashSpeed;
    /* 0F4 */ s32 dashAccel;
    /* 0F8 */ s32 dashTimer;
    /* 0FC */ s32 unkFC;
    /* 100 */ s32 passTimer;
    /* 104 */ s32 passStep;
    /* 108 */ s32 weave;        /* added to the forward speed, by the distance to the player */
    /* 10C */ s32 shakeRollTarget;
    /* 110 */ s32 shakeRoll;
    /* 114 */ s32 shakeYawTarget;
    /* 118 */ s32 shakeYaw;
    /* 11C */ s32 shakePitchTarget;
    /* 120 */ s32 shakePitch;
    /* 124 */ s32 hitTimer;
    /* 128 */ s32 rollSample;
    /* 12C */ s32 engineSample;
    /* 130 */ s32 enginePitch;
    /* 134 */ s32 engineVolume;
    /* 138 */ s32 engineState;  /* even: playing; 1 normal, 5 , 7 hit, 9 falling */
    /* 13C */ s32 climbSpeed;   /* from the CharInfo, also below */
    /* 140 */ s32 diveSpeed;
    /* 144 */ s32 climbAccel;
    /* 148 */ s32 diveAccel;
    /* 14C */ s32 riseAccel;
    /* 150 */ s32 sinkAccel;
    /* 154 */ s32 unk154[2];
    /* 15C */ s32 shotWrite;    /* a ring of the nodes ahead where it fires a shot */
    /* 160 */ s32 shotRead;
    /* 164 */ s32 shotNodes[10];
    /* 18C */ s32 aiming;       /* flies at the player and fires pellets */
    /* 190 */ s32 aimWrite;     /* a ring of the nodes where that starts */
    /* 194 */ s32 aimRead;
    /* 198 */ s32 aimNodes[10];
    /* 1C0 */ s32 turnFactor;   /* from the CharInfo */
    /* 1C4 */ s32 turnAccel;
    /* 1C8 */ s32 levelAccel;
    /* 1CC */ s32 climbValues[3];  /* climbSpeed, climbAccel, riseAccel again */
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
