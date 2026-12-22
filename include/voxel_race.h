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

struct Waypoint {               /* 0x14 bytes */
    s32 height;
    s32 x;
    s32 z;
    s16 id;
    s16 type;
    s16 branch;
};

/* A line across the course; the players must pass them in order */
struct Gate {                   /* 0x18 bytes */
    s32 x;
    s32 z;
    s16 dx;
    s16 dz;
    s32 c;                      /* of the line equation, 24.8 */
    u8 waypointCount;
    struct Waypoint *waypoints;
};

struct RaceState {
    /* 000 */ u8 unk0[0x14];
    /* 014 */ s32 nextMode;     /* main mode after the race */
    /* 018 */ u8 paused;
    /* 019 */ u8 player;        /* number of this console */
    /* 01A */ u8 pauseRequest;
    /* 01B */ u8 unk1B[0x25];
    /* 040 */ s32 gateCount;
    /* 044 */ struct Gate *gates;
    /* 048 */ s32 waypointCount;
    /* 04C */ struct Waypoint *waypoints;
    /* 050 */ u8 unk50[0xFC];
    /* 14C */ u8 sfxOn;
    /* 14E */ s16 sfxRequestCount;
    /* 150 */ s32 sfxNextId;
    /* 154 */ struct Sfx3dVoice sfxVoices[4];
    /* 1E4 */ struct Sfx3dRequest sfxRequests[10];
    /* 2FC */ u8 unk2FC[0x38];
    /* 334 */ u16 keysPressed[4][10];
    /* 384 */ u16 keysHeld[4][10];
    /* 3D4 */ u8 inputCount[4];
};

/* gGameMode as the race sees it */
struct RaceRacer {              /* 0x10 bytes */
    s8 character;
    u8 unk1[3];
    s8 rank;                    /* 0: first */
    s32 lapsBehind;
    s32 timeBehind;             /* 24.8 frames */
};

struct RaceMode {
    /* 00 */ s32 mode;          /* 1 GP, 2 duel, 4 time trial, 8 jiggy, 0x10 debug, 0x20 intro, 0x40, 0x80 credits */
    /* 04 */ s32 feReturn;
    /* 08 */ u8 unk8[0x28];
    /* 30 */ struct RaceRacer racers[8];
    /* B0 */ u8 unkB0[0xC];
    /* BC */ u8 jiggyResult;
    /* BD */ u8 unkBD[3];
    /* C0 */ s32 raceTime;       /* in 1/4 frames */
    /* C4 */ s32 lapTime;
    /* C8 */ s32 lapTimes[5];
    /* DC */ s32 lapCount;
    /* E0 */ u8 unkE0[6];
    /* E6 */ s16 racerCount;
    /* E8 */ s32 startPage;
    /* EC */ s32 titleStep;
    /* F0 */ u8 unkF0[0x18];
    /* 108 */ u8 creditsBg2Shift;
};

struct Object;

struct Player {
    /* 00 */ u8 id;
    /* 01 */ u8 unk1[3];
    /* 04 */ u8 finished;
    /* 08 */ s32 time;
    /* 0C */ u8 unkC[0x18];
    /* 24 */ u16 speed;
    /* 26 */ u8 unk26[0x6A];
    /* 90 */ s16 gate;
    /* 92 */ u8 unk92[0xE];
    /* A0 */ u8 lap;
};

extern struct RaceState *gRaceState;
extern struct Object *gPlayerObjects[8];

extern s32 gate_next(s32 gate);
extern s32 gate_prev(s32 gate);
extern s32 gate_side(s32 x, s32 z, s32 gate);
extern s32 gate_distance(s32 x, s32 z, s32 gate);
extern s32 gate_parallel_distance(s32 x, s32 z, s32 gate, s32 px, s32 pz);
extern s32 gate_path_distance(struct Object *a, struct Player *pa, struct Object *b, struct Player *pb);
extern void gate_cut_segment(s32 *segment, s32 gate, s32 *x, s32 *z);
extern void gate_waypoint_average(s32 *x, s32 *z, s32 gate);
extern void gate_load_waypoints(s32 gate, s32 id);
extern void race_estimate_result(struct Object *obj);
extern struct Object *race_last_finished(void);
extern struct Object *race_get_leader(void);
extern s32 point_line_distance(s32 x, s32 z, s32 px, s32 pz, s32 dx, s32 dz);

#endif
