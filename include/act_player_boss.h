#ifndef ACT_PLAYER_BOSS_H
#define ACT_PLAYER_BOSS_H

/* The boss plane flown by a player: state besides that of the racer */
#include "types.h"
#include "racer.h"

struct PlayerBoss {
    /* 000 */ s32 unk0[2];
    /* 008 */ s32 heading;
    /* 00C */ s32 unkC;
    /* 010 */ s32 speed;
    /* 014 */ s32 unk14;
    /* 018 */ s32 unk18[2];
    /* 020 */ s32 pathTime;     /* 0..0xFFF between two nodes */
    /* 024 */ s32 node;
    /* 028 */ s32 pathX[4];     /* the last four nodes, a ring */
    /* 038 */ s32 pathY[4];
    /* 048 */ s32 pathZ[4];
    /* 058 */ s32 pathFirst;
    /* 05C */ s32 x;
    /* 060 */ s32 y;
    /* 064 */ s32 z;
    /* 068 */ s32 unk68[6];
    /* 080 */ s32 unk80;
    /* 084 */ s32 unk84[26];
    /* 0EC */ s32 unkEC;
    /* 0F0 */ s32 unkF0;
    /* 0F4 */ s32 unkF4[11];
    /* 120 */ s32 enginePitch;
    /* 124 */ s32 engineVolume;
    /* 128 */ s32 unk128;
    /* 12C */ s32 unk12C;
    /* 130 */ s32 unk130;
#ifndef VERSION_PROTO
    /* 134 */ s32 unk134;
    /* 138 */ s32 unk138;
    /* 13C */ s32 unk13C[2];
#endif
    /* 144 */ s32 unk144;
    /* 148 */ s32 unk148;
    /* 14C */ s32 unk14C;
    /* 150 */ s32 unk150;
    /* 154 */ s32 unk154;
    /* 158 */ s32 unk158;
    /* 15C */ s32 unk15C[14];
    /* 194 */ s32 maxVolume;
    /* 198 */ s32 unk198[28];
};

extern struct PlayerBoss gPlayerBossAi;
extern const struct AiPathNode *gBossPathNodes;
extern const struct AiPathLink *gBossPathLinks;
extern u16 gBossPathHeader;
extern s16 gBossPathCount;

#endif
