#ifndef VOXEL_RACE_H
#define VOXEL_RACE_H

#include "types.h"

/* A sound with a place in the world, asked for in this frame */
struct Sfx3dRequest {           /* 0x1C bytes */
    /* 00 */ s32 id;
    /* 04 */ s32 x;
    /* 08 */ s32 z;
    /* 0C */ s32 speed;
    /* 10 */ s16 angle;
    /* 12 */ s16 sound;
    /* 14 */ s16 volume;
    /* 18 */ s32 pitch;
};

struct Sfx3dVoice {             /* 0x24 bytes */
    struct Sfx3dRequest r;
    /* 1C */ s32 dist;          /* squared */
    /* 20 */ s32 handle;        /* -1 none */
};

struct RaceState {
    /* 000 */ u8 unk0[0x18];
    /* 018 */ u8 paused;
    /* 019 */ u8 unk19[0x133];
    /* 14C */ u8 sfxOn;
    /* 14E */ s16 sfxRequestCount;
    /* 150 */ s32 sfxNextId;
    /* 154 */ struct Sfx3dVoice sfxVoices[4];
    /* 1E4 */ struct Sfx3dRequest sfxRequests[10];
};

extern struct RaceState *gRaceState;

#endif
