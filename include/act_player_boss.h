#ifndef ACT_PLAYER_BOSS_H
#define ACT_PLAYER_BOSS_H

/* The boss plane flown by a player: state besides that of the racer */
#include "types.h"
#include "racer.h"

struct PlayerBoss {
    /* 000 */ s32 bank;
    /* 004 */ s32 nose;
    /* 008 */ s32 heading;
    /* 00C */ s32 turn;
    /* 010 */ s32 speed;
    /* 014 */ s32 climb;
    /* 018 */ s32 unk18;
    /* 01C */ s32 pathSpeed;
    /* 020 */ s32 pathTime;     /* 0..0xFFF between two nodes */
    /* 024 */ s32 node;
    /* 028 */ s32 pathX[4];     /* the last four nodes, a ring */
    /* 038 */ s32 pathY[4];
    /* 048 */ s32 pathZ[4];
    /* 058 */ s32 pathFirst;
    /* 05C */ s32 x;
    /* 060 */ s32 y;
    /* 064 */ s32 z;
    /* 068 */ s32 pathPosX;
    /* 06C */ s32 pathPosY;
    /* 070 */ s32 pathPosZ;
    /* 074 */ s32 side;
    /* 078 */ s32 unk78;
    /* 07C */ s32 bankSpeed;
    /* 080 */ s32 bankPos;
    /* 084 */ s32 swings;
    /* 088 */ s32 bankTarget;
    /* 08C */ s32 swing;
    /* 090 */ s32 bankFactor;
    /* 094 */ s32 turnSpeed;
    /* 098 */ s32 turnPos;
    /* 09C */ s32 unk9C;
    /* 0A0 */ s32 turnTarget;
    /* 0A4 */ s32 noseSpeed;
    /* 0A8 */ s32 nosePos;
    /* 0AC */ s32 unkAC[2];
    /* 0B4 */ s32 steer;
    /* 0B8 */ s32 atSide;
    /* 0BC */ s32 unkBC;
    /* 0C0 */ s32 maxY;
    /* 0C4 */ s32 minY;
    /* 0C8 */ s32 rolling;
    /* 0CC */ s32 rollAccel;
    /* 0D0 */ s32 rollSpeed;
    /* 0D4 */ s32 rollSide;
    /* 0D8 */ s32 roll;
    /* 0DC */ s32 hit;
    /* 0E0 */ s32 hitPhase;
    /* 0E4 */ s32 hitNose;
    /* 0E8 */ s32 hitAccel;
    /* 0EC */ s32 hitSpeed;
    /* 0F0 */ s32 passNode;
    /* 0F4 */ s32 viewSpeed;
    /* 0F8 */ s32 view;
    /* 0FC */ s32 dashNose;
    /* 100 */ s32 dashSpeed;
    /* 104 */ s32 dashAccel;
    /* 108 */ s32 dashTimer;
    /* 10C */ s32 dashY;
    /* 110 */ s32 passTimer;
    /* 114 */ s32 passStep;
    /* 118 */ s32 rollSample;
    /* 11C */ s32 engineSample;
    /* 120 */ s32 enginePitch;
    /* 124 */ s32 engineVolume;
    /* 128 */ s32 engineState;
#ifndef VERSION_PROTO
    /* 12C */ s32 fallNose;
    /* 130 */ s32 fallTimer;
    /* 134 */ s32 fallAccel;
    /* 138 */ s32 fallSpeed;
#endif
    /* 13C */ s32 viewTurn;
    /* 140 */ s32 shakeRollTarget;
    /* 144 */ s32 shakeRoll;
    /* 148 */ s32 shakeYawTarget;
    /* 14C */ s32 shakeYaw;
    /* 150 */ s32 shakePitchTarget;
    /* 154 */ s32 shakePitch;
    /* 158 */ s32 hitTimer;
    /* 15C */ s32 climbSpeed;
    /* 160 */ s32 diveSpeed;
    /* 164 */ s32 climbAccel;
    /* 168 */ s32 diveAccel;
    /* 16C */ s32 riseAccel;
    /* 170 */ s32 sinkAccel;
    /* 174 */ s32 atBottom;
    /* 178 */ s32 atTop;
    /* 17C */ s32 sideFactor;
    /* 180 */ s32 turnAccel;
    /* 184 */ s32 levelAccel;
    /* 188 */ s32 climbValues[3];
    /* 194 */ s32 maxVolume;
    /* 198 */ s32 maxRollVolume;
    /* 19C */ s32 markerSide;
    /* 1A0 */ s32 markerNode;
    /* 1A4 */ s32 markerNext;
    /* 1A8 */ s32 markerNew;
    /* 1AC */ s32 markerIndex;
    /* 1B0 */ struct Object *markers[22];
};

extern struct PlayerBoss gPlayerBossAi;
extern const struct AiPathNode *gBossPathNodes;
extern const struct AiPathLink *gBossPathLinks;
extern s16 gBossPathHeader;
extern s16 gBossPathCount;

#endif
