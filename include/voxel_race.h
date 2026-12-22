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
    s32 kind;                   /* 0 goes on, 1 one of several ways, 2-5 leads to id kind - 2 */
    s32 x;
    s32 z;
    s16 id;
    s16 height;
    s16 heightKind;             /* for the AI: 0 any height, 1 above, 2 near it */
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

struct RaceMotion {             /* 0x18 bytes; x, height, z */
    s32 pos[3];
    s32 velocity[3];
};

/* Which plane a missile is after, for the cursor on that plane */
struct RaceTarget {
    struct Object *missile;
    struct Object *plane;
    s32 kind;                   /* 1 fire egg, 2 ice egg, 3 saucer */
};

struct RaceHitPair {            /* planes that touched in this frame */
    s8 a;
    s8 b;
    u8 unk2[2];
};

/* The keys of this console since the last packet */
struct RacePacket {
    u8 unk0;
    u8 count;
    u16 keys[7];
};

struct RaceState {
    /* 000 */ u8 flags;         /* 0x10: the credits text */
    /* 001 */ u8 unk1[3];
    /* 004 */ s16 brightness;
    /* 006 */ u16 brightnessShown;
    /* 008 */ u8 unk8[0xC];
    /* 014 */ s32 nextMode;     /* main mode after the race */
    /* 018 */ u8 paused;
    /* 019 */ u8 player;        /* number of this console */
    /* 01A */ u8 pauseRequest;
    /* 01B */ u8 oldState;
    /* 01C */ u8 state;         /* 1 wipe in, 2 on, 3 credits, 4 title screen, 5 wipe out */
    /* 01D */ u8 frameDone;     /* cleared by the vblank interrupt */
    /* 01E */ vu8 wipe;         /* 1 wipe, 2 pulse, 3 hold, 4 lines, 5 lens flare */
    /* 01F */ vu8 wipeLines;
    /* 020 */ s16 pulse;        /* brightness of palette 0x4E */
    /* 022 */ s16 pulseUp;
    /* 024 */ s16 pulse2;       /* and of 0x4F */
    /* 026 */ s16 pulse2Up;
    /* 028 */ s32 stateStep;
    /* 02C */ u8 unk2C[0x14];
    /* 040 */ s32 gateCount;
    /* 044 */ struct Gate *gates;
    /* 048 */ s32 waypointCount;
    /* 04C */ struct Waypoint *waypoints;
    /* 050 */ u32 phase;        /* 0 and 1 start lights, 2 race */
    /* 054 */ s16 startBoost;
    /* 056 */ s16 startDelay;
    /* 058 */ struct RaceMotion motion[8];
    /* 118 */ s32 targetCount;
    /* 11C */ struct RaceTarget targets[4];
    /* 14C */ u8 sfxOn;
    /* 14E */ s16 sfxRequestCount;
    /* 150 */ s32 sfxNextId;
    /* 154 */ struct Sfx3dVoice sfxVoices[4];
    /* 1E4 */ struct Sfx3dRequest sfxRequests[10];
    /* 2FC */ s16 hitPairCount;
    /* 300 */ struct RaceHitPair hitPairs[8];
    /* 320 */ s32 linkWait;
    /* 324 */ struct RacePacket packet;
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
    /* E0 */ u8 localPlace;
    /* E1 */ u8 unkE1[3];
    /* E4 */ u8 myLinkId;
    /* E5 */ u8 playerCount;
    /* E6 */ s16 racerCount;
    /* E8 */ s32 startPage;
    /* EC */ s32 titleStep;
    /* F0 */ u8 notesLeft[2];    /* red, blue */
    /* F2 */ u8 unkF2[0x16];
    /* 108 */ u8 creditsBg2Shift;
};

struct Object;

/* What the init function of a player finds */
struct PlayerInit {
    /* 00 */ s8 character;
    /* 04 */ s32 plane;
    /* 08 */ s32 input;
    /* 0C */ u8 invertY;
};

/* How a plane flies; from a table by character and plane, for the AI at random between two limits */
struct PlaneTurn {
    u16 step;
    u16 accel;
    u16 gain;                   /* 8.8: with the distance to the wanted turn */
    u16 max;
};

struct PlaneStats {             /* 0x30 bytes */
    /* 00 */ u16 turnReturn;
    /* 02 */ u16 speed;
    /* 04 */ u16 topSpeed;      /* with A */
    /* 06 */ u16 accel;
    /* 08 */ u16 brake;
    /* 0A */ u16 diveAccel;
    /* 0C */ s16 climbSlow;
    /* 0E */ s16 diveFast;
    /* 10 */ u16 climbScale;    /* 8.8 */
    /* 12 */ u16 climbStep;
    /* 14 */ u16 pitchStep;
    /* 16 */ u16 pitchMax;
    /* 18 */ struct PlaneTurn normal;
    /* 20 */ struct PlaneTurn tight;    /* R and a direction */
    /* 28 */ u16 rollSpeed;
    /* 2A */ u16 rollTime;
    /* 2C */ u16 rollSlow;
    /* 2E */ u8 spinFrames;     /* for one turn */
};

struct PlaneStatsRange {        /* 0x60 bytes: least and most of each */
    u16 values[6][2];
    s16 values2[2][2];
    u16 values3[15][2];
    u8 spinFrames[2];
};

/* A direction key pressed twice */
struct DoubleTap {
    u8 state;
    u8 timer;
    u8 left;
    u8 right;
};

struct Player {
    /* 000 */ u8 id;
    /* 001 */ s8 character;
    /* 002 */ u8 ai;
    /* 003 */ u8 guiding;       /* steers the egg, not the plane */
    /* 004 */ u8 finished;
    /* 008 */ s32 time;
    /* 00C */ s32 oldX;
    /* 010 */ s32 oldY;         /* height */
    /* 014 */ s32 oldZ;
    /* 018 */ s32 input;        /* 1 this console, 2 and up the linked ones */
    /* 01C */ u16 keys;
    /* 020 */ struct PlaneStats stats;
    /* 050 */ s32 pitchSpeed;
    /* 054 */ s32 pitch;        /* 0x4000: level */
    /* 058 */ s16 turnWanted;
    /* 05A */ s16 turn;
    /* 05C */ u16 yaw;
    /* 060 */ s32 speed;
    /* 064 */ s32 speedNow;     /* half of it when on fire */
    /* 068 */ s32 bank;
    /* 06C */ struct DoubleTap roll;
    /* 070 */ s32 rollAngle;    /* its cosine slows the roll down */
    /* 074 */ s16 rollTimer;
    /* 078 */ u32 rollStep;     /* 0 none, 1 starts, 2 full speed, 3 slows down */
    /* 07C */ u16 spin;
    /* 080 */ s32 spinStep;
    /* 084 */ u16 spinTimer;
    /* 086 */ u8 boost;
    /* 087 */ u8 ringState;
    /* 088 */ s32 ringY;
    /* 08C */ u16 sparkleTimer;
    /* 08E */ u16 ringYaw;
    /* 090 */ s16 gate;
    /* 094 */ struct Waypoint *waypoint;
    /* 098 */ s16 heightTimer;  /* the AI keeps its height that long */
    /* 09C */ s32 height;       /* the one it wants */
    /* 0A0 */ u8 lap;
    /* 0A1 */ u8 forward;
    /* 0A2 */ s16 startWait;    /* -1: not chosen yet */
    /* 0A4 */ u8 startKey;      /* A before the green light */
    /* 0A8 */ s32 startSpeed;
    /* 0AC */ s16 startTimer;   /* the start boost lasts that long */
    /* 0B0 */ u32 weaponState;  /* 0 none, 1 roulette, 2 ready */
    /* 0B4 */ s32 weapon;
    /* 0B8 */ s8 rouletteStep;
    /* 0BA */ u16 rouletteTimer;
    /* 0BC */ u8 fire;
    /* 0C0 */ struct Object *guidedEgg;
    /* 0C4 */ u8 release;
    /* 0C5 */ u8 ammo;
    /* 0C6 */ s16 eggWait;
    /* 0C8 */ struct Object *feathers;
    /* 0CC */ struct Object *eggShield;
    /* 0D0 */ struct Object *flames;
    /* 0D4 */ s16 fireTimer;
    /* 0D8 */ struct Object *iceBlock;
    /* 0DC */ s16 freezeTimer;
    /* 0DE */ s16 iceShake;      /* the ice block trembles before it breaks */
    /* 0E0 */ s16 turboTimer;
    /* 0E4 */ struct Object *targetCursor;
    /* 0E8 */ s16 bump;         /* 8.8: how much of the thrown velocity is left */
    /* 0EC */ s32 bumpVelocity[3];
    /* 0F8 */ s32 velocity[3];
    /* 104 */ s32 sfx;
    /* 108 */ u32 placeStep;    /* 2 finish call, 3 it plays, 4 place call */
    /* 10C */ s32 placeSound;
    /* 110 */ s32 lockSound;
    /* 114 */ s8 viewKeyTimer;
    /* 115 */ u8 invertY;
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
