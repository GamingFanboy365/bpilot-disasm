#ifndef RACER_H
#define RACER_H

/* The planes of a race: player, computer racers and what they share */
#include "types.h"
#include "object.h"
#include "game.h"

/* RacerInfo.flags */
/* RacerInfo.flags */
#define RACER_USE_ITEM 0x2
#define RACER_LOOP 0x10
#define RACER_ROLL 0x20
#define RACER_BOOST 0x40
#define RACER_HIT 0x80
#define RACER_HIT_SPIN 0x100
#define RACER_SLOW_FLOOR 0x200
#define RACER_CAUGHT_RED 0x400        /* a zinger circles the plane, a loop shakes it off */
#define RACER_CAUGHT_BLUE 0x800
#define RACER_CAUGHT (RACER_CAUGHT_RED | RACER_CAUGHT_BLUE)
#define RACER_INVINCIBLE 0x1000
#define RACER_WOBBLE 0x2000
#define RACER_LOOP_ESCAPE 0x4000      /* the loop began while a zinger circled the plane */
#define RACER_FINISHED 0x8000
#define RACER_ON_ROUTE 0x10000
#define RACER_AIMED_AT 0x20000
#define RACER_OUT 0x40000       /* out of the battle */
#define RACER_REMOVED 0x80000
#define RACER_FLASH 0x100000          /* the palette flashes */
#define RACER_SHAKE 0x200000          /* the plane shakes after a light hit */
#define RACER_LOOP_REWARD 0x400000    /* escaped at the last moment: a boost at three quarters of the loop */
#define RACER_AUTOPILOT 0x800000
#define RACER_BOOST_HOLDS 0x1000000   /* a boost that does not fade yet: zingers give up behind the plane */
#define RACER_TAKEN_OVER 0x2000000    /* a player's plane that the computer flies on; set, but not read by C so far */
#define RACER_BEATEN 0x4000000        /* boss race: no energy left, falls */
#define RACER_CRASHED 0x8000000       /* boss race: it is down */
#define BIT_OF(flag) __builtin_ctz(flag)

/* Object.data of a plane */
struct RacerInfo {
    /* 00 */ u32 flags;
    /* 04 */ s32 index;
    /* 08 */ s32 state;
    /* 0C */ s16 pitch;
    /* 0E */ s16 heading;
    /* 10 */ s16 lean;          /* into the turn */
    /* 12 */ s16 unk12;
    /* 14 */ s32 loopAngle;
    /* 18 */ s32 leanHeading;   /* the plane points into the turn, 3/8 of lean */
    /* 1C */ s32 extraRoll;     /* added to the roll, always 0 */
    /* 20 */ s32 bobPhase;
    /* 24 */ s32 bobPhaseY;
    /* 28 */ s32 cameraShakeY;  /* added to the height of the camera */
    /* 2C */ s32 cameraDistance;/* more of it, 0x10000 = twice as far */
    /* 30 */ s32 cameraYaw;     /* wanted by the plane, camera_chase limits it to 2000 */
    /* 34 */ s32 cameraHeight;  /* more of it, on autopilot */
    /* 38 */ s16 cameraHeading;
    /* 3A */ s16 unk3A;
    /* 3C */ s32 followX;       /* boss race: where the camera is behind */
    /* 40 */ s32 followY;
    /* 44 */ s32 followZ;
    /* 48 */ s32 relativeSpeed; /* 0x10000 = top speed */
    /* 4C */ s32 mass;
    /* 50 */ s32 inverseMass;   /* 0x10000 / mass; a bump counts it as 0x400 with RACER_HEAVY */
    /* 54 */ s32 bankAndNose;   /* two s16 */
    /* 58 */ s16 flightHeading;
    /* 5A */ s16 keyTime;       /* how long A is held before the start, or let go in boostKind 2 */
    /* 5C */ s16 unk5C;
    /* 5E */ s16 invincibleTimer;
    /* 60 */ s16 wobbleTimer;
    /* 62 */ s16 pellets;       /* left to fire, up to 6 */
    /* 64 */ s16 pelletTimer;   /* until the next one comes back */
    /* 66 */ s16 unk66;
    /* 68 */ s16 hitShakeTimer; /* the plane shakes after a light hit, while RACER_SHAKE is set */
    /* 6A */ s16 item;          /* ITEM_... in weapon.h */
    /* 6C */ s16 letters;       /* KONG letters, see RacerData */
    /* 6E */ s16 boostCount;
    /* 70 */ s32 nodeDistance;  /* to the line of the next track node, negative before it */
    /* 74 */ s16 progress;      /* track nodes passed */
    /* 76 */ u16 trackNode;
    /* 78 */ u8 lapBack;        /* see RacerData */
    /* 79 */ u8 wrongWay;
    /* 7A */ s8 lapFlags;       /* newLap and, in the upper bits, finished of RacerData */
    /* 7B */ s8 lap;            /* from 1 */
    /* 7C */ u8 isGhost;
    /* 80 */ s32 lastTicks;     /* time in the last place, 2 per call: over 1199 the computer slows down */
    /* 84 */ s32 energy;        /* battle and boss race, 0x10000 full */
    /* 88 */ s32 engineSfx;     /* handle */
    /* 8C */ s32 isAudible;     /* near enough to the local player for an engine sound */
    /* 90 */ s32 distance;      /* from the camera, 0x800: silent */
    /* 94 */ u8 unk94[0xC];
};

/* A racer flown by a player (or a ghost), by RacerInfo.index */
struct Racer {
    /* 000 */ s16 edge[2];      /* the wall of each list it is next to */
    /* 004 */ s32 unk4[2];       /* 0xEFFFFFFF at the start; nothing reads them */
#ifndef VERSION_PROTO
    /* 00C */ s32 edgeSteer;    /* how much of the steering against the wall counts, 0x100 all; fades */
#endif
    /* 010 */ s32 edgeList;     /* 0 none, 1 or 2: it touches a wall of that list */
    /* 014 */ s32 edgeTurn;     /* turn away from the wall */
    /* 018 */ s32 unk18[3];
    /* 024 */ s32 boostState;   /* 1 on, 4 cut short */
    /* 028 */ s32 boostTime;
    /* 02C */ s32 trailTimer;
    /* 030 */ s32 boostPower;   /* 0-0x10000, adds up to 0x780 to the speed */
    /* 034 */ s32 unk34;
    /* 038 */ s32 boostHeading;
    /* 03C */ s32 boostSteers;  /* the boost turns the plane to boostHeading */
    /* 040 */ s32 trailKind;
    /* 044 */ s32 boostBase;    /* time of the boost */
    /* 048 */ s32 boostExtra;   /* more of it with a higher item level */
    /* 04C */ s32 boostKind;    /* 1 throttle up, 2 throttle down at the start, 3 perfect timing */
    /* 050 */ s32 repressStage; /* boostKind 2: 0 A held, 1 let go, 2 pressed again */
    /* 054 */ s32 hitState;     /* 3 hit, 4 spinning down */
    /* 058 */ s32 stuntAccel;
    /* 05C */ s32 stuntSpeed;
    /* 060 */ s32 hitBounces;
    /* 064 */ s16 hitStage;
    /* 066 */ s16 hitYaw;
    /* 068 */ s32 spinBounces;
    /* 06C */ s16 spinPitchSpeed;
    /* 06E */ s16 spinPitch;
    /* 070 */ s32 slideSpeed;   /* sideways, during a barrel roll */
    /* 074 */ s32 rollAngle;
    /* 078 */ s32 boostStunt;
    /* 07C */ s32 boostRollAngle;
    /* 080 */ s32 boostRollEnds;
    /* 084 */ s32 loopY;
    /* 088 */ s32 maxY;
    /* 08C */ s32 minY;
    /* 090 */ s32 unk90[2];
    /* 098 */ s32 turnRate;
    /* 09C */ s32 bankSpeed;
    /* 0A0 */ s32 bank;
    /* 0A4 */ s32 bankSwings;   /* the plane banks past the wanted angle this many times */
    /* 0A8 */ s32 bankWanted;
    /* 0AC */ s32 bankOvershoot; /* added to bankWanted */
    /* 0B0 */ s32 bankScale;    /* of the acceleration when no swing is left, 0x100 all */
    /* 0B4 */ s32 noseSpeed;
    /* 0B8 */ s32 nose;         /* nose down is positive */
    /* 0BC */ s32 noseView;     /* nose / 4, for the camera */
    /* 0C0 */ s32 climbSpeed;
    /* 0C4 */ s32 diveSpeed;
    /* 0C8 */ s32 climbAccel;
    /* 0CC */ s32 diveAccel;
    /* 0D0 */ s32 riseAccel;    /* without a key */
    /* 0D4 */ s32 sinkAccel;
    /* 0D8 */ s32 atBottom;
    /* 0DC */ s32 atTop;
    /* 0E0 */ s32 speed;
    /* 0E4 */ s32 sideSpeed;
    /* 0E8 */ s32 verticalSpeed;
    /* 0EC */ s32 unkEC[5];
    /* 100 */ s32 wobbleRollTarget; /* these are added to the angles while RACER_WOBBLE is set */
    /* 104 */ s32 wobbleRoll;
    /* 108 */ s32 wobbleRollSpeed;
    /* 10C */ s32 wobbleYawTarget;
    /* 110 */ s32 wobbleYaw;
    /* 114 */ s32 wobbleYawSpeed;
    /* 118 */ s32 wobblePitchTarget;
    /* 11C */ s32 wobblePitch;
    /* 120 */ s32 wobblePitchSpeed;
    /* 124 */ s32 wobbling;
    /* 128 */ s32 shakeRollTarget; /* the same after a light hit */
    /* 12C */ s32 shakeRoll;
    /* 130 */ s32 shakeYawTarget;
    /* 134 */ s32 shakeYaw;
    /* 138 */ s32 shakePitchTarget;
    /* 13C */ s32 shakePitch;
    /* 140 */ s32 shaking;
    /* 144 */ s32 floorType;    /* index of gFloorParticlePictures */
    /* 148 */ s32 outTimer;     /* until a plane that is out of the battle disappears */
    /* 14C */ s32 autopilotStage; /* 0 on the path, 1 on its way out, 2 after the last point */
    /* 150 */ s32 autopilotTimer; /* stage 1 */
    /* 154 */ s32 viewTurnStep; /* turns the camera back meanwhile */
    /* 158 */ s32 unk158;        /* only set to 0 */
    /* 15C */ s16 autopilotHeading; /* the way it flies */
    /* 160 */ s32 autopilotBank;
    /* 164 */ s32 autopilotNose;
    /* 168 */ s32 autopilotShownHeading;
    /* 16C */ s32 autopilotAimX; /* vector to the point it follows */
    /* 170 */ s32 autopilotAimY;
    /* 174 */ s32 autopilotAimZ;
    /* 178 */ s32 leaveHeading;
    /* 17C */ s32 autopilotSpeed;
    /* 180 */ s32 hitShake;     /* of the camera, fades */
    /* 184 */ s32 floorShake;   /* of the camera */
    /* 188 */ s32 rollSample;   /* sound of engineState 3 to 6 */
    /* 18C */ s32 engineSample;
    /* 190 */ s32 enginePitch;
    /* 194 */ s32 engineVolume;
    /* 198 */ s32 engineState;
    /* 19C */ s32 aimSpeed;
    /* 1A0 */ s32 aimTime;      /* place of the aim between the middle two points, 0-0x1000 */
    /* 1A4 */ s32 curvePoint;   /* next point of the autopilot's path to read */
    /* 1A8 */ s32 curveX[4];    /* the last four points of it */
    /* 1B8 */ s32 curveY[4];
    /* 1C8 */ s32 curveZ[4];
    /* 1D8 */ s32 firstPoint;   /* oldest of the four, they are a ring */
    /* 1DC */ s32 maxVolume;
    /* 1E0 */ s32 maxVolume2;
    /* 1E4 */ s32 turnFactor;
    /* 1E8 */ s32 turnAccel;
    /* 1EC */ s32 levelAccel;   /* of the bank, without a key */
    /* 1F0 */ s32 hitSpeed;     /* a hit slows the plane down to this */
    /* 1F4 */ s32 topSpeed;     /* world speed of speed 0x10000 */
    /* 1F8 */ s32 cruiseSpeed;  /* speed without the throttle */
    /* 1FC */ s32 speedScale;   /* 0x10000000 / topSpeed */
    /* 200 */ const s32 *throttleCurve;
    /* 204 */ const s32 *brakeCurve;
};

/* A computer racer, by RacerInfo.index */
struct AiRacer {
    /* 000 */ u16 state;        /* 0 to be set up, 1 before the start, 2 flying */
    /* 002 */ s16 bank;
    /* 004 */ s16 nose;         /* nose down is positive */
    /* 006 */ s16 shownHeading;
    /* 008 */ s32 turnSpeed;
    /* 00C */ s16 heading;
    /* 010 */ s32 spread;       /* how far it strays from the ideal line */
    /* 014 */ s32 aimSpeed;
    /* 018 */ s32 aimTime;      /* place of the aim between the middle two gates, 0-0x1000 */
    /* 01C */ s32 node;         /* the last of the four gates ahead */
    /* 020 */ s32 gateX[4];     /* where it wants to cross them */
    /* 030 */ s32 gateY[4];
    /* 040 */ s32 gateZ[4];
    /* 050 */ s32 firstGate;    /* oldest of the four, they are a ring */
    /* 054 */ s32 yellowAhead;  /* the gates ahead are in a yellowZone */
    /* 058 */ s32 yellowNow;    /* the plane is in it */
    /* 05C */ s32 yellowEnter;  /* node where it begins, -1 none */
    /* 060 */ s32 yellowLeave;
    /* 064 */ s32 redAhead;     /* the gates ahead are in a redZone */
    /* 068 */ s32 redNow;       /* the plane is in it */
    /* 06C */ s32 redEnter;     /* node where it begins, -1 none */
    /* 070 */ s32 redLeave;
    /* 074 */ s32 turboAhead;   /* the gates ahead are in a turboZone */
    /* 078 */ s32 turboNow;     /* the plane is in it */
    /* 07C */ s32 turboEnter;   /* node where it begins, -1 none */
    /* 080 */ s32 turboLeave;
    /* 084 */ s32 itemNow;       /* the plane is where it may use yellow or blue zingers and invincibility */
    /* 088 */ s32 itemEnter;     /* node where that begins, -1 none */
    /* 08C */ s32 itemLeave;     /* set to the same node */
    /* 090 */ s32 unk90[3];      /* [1], [2]: first node with byte 0x13 set and the one after the last; nothing uses them */
    /* 09C */ s32 speed;
    /* 0A0 */ s32 sideSpeed;
    /* 0A4 */ s32 verticalSpeed;
    /* 0A8 */ s32 cruiseY;
    /* 0AC */ s32 maxY;
    /* 0B0 */ s32 minY;
    /* 0B4 */ s16 hitYaw;
    /* 0B8 */ s32 hitStage;     /* 0 falls, then counts the bounces */
    /* 0BC */ s32 handicap;     /* +0x10000: factor of the speed */
    /* 0C0 */ s32 wobbleRollTarget; /* these are added to the angles while RACER_WOBBLE is set */
    /* 0C4 */ s32 wobbleRoll;
    /* 0C8 */ s32 wobbleRollSpeed;
    /* 0CC */ s32 wobbleYawTarget;
    /* 0D0 */ s32 wobbleYaw;
    /* 0D4 */ s32 wobbleYawSpeed;
    /* 0D8 */ s32 wobblePitchTarget;
    /* 0DC */ s32 wobblePitch;
    /* 0E0 */ s32 wobblePitchSpeed;
    /* 0E4 */ s32 wobbling;
    /* 0E8 */ s32 shakeRollTarget;      /* the same after a light hit */
    /* 0EC */ s32 shakeRoll;
    /* 0F0 */ s32 shakeYawTarget;
    /* 0F4 */ s32 shakeYaw;
    /* 0F8 */ s32 shakePitchTarget;
    /* 0FC */ s32 shakePitch;
    /* 100 */ s32 shaking;
    /* 104 */ s32 engineSample;
    /* 108 */ s32 enginePitch;
    /* 10C */ s32 engineVolume;
    /* 110 */ s32 engineState;
    /* 114 */ s32 spinBounces;
    /* 118 */ s16 spinPitchSpeed;
    /* 11A */ s16 spinPitch;
    /* 11C */ s32 boostState;
    /* 120 */ s32 boostPower;   /* 0-0x10000, adds up to 0x780 to the speed */
    /* 124 */ s32 boostTime;
    /* 128 */ s32 trailTimer;
    /* 12C */ s32 boostBase;    /* time of the boost */
    /* 130 */ s32 boostExtra;   /* more of it for the racers behind */
    /* 134 */ s32 boostShort;   /* only 0.8 of that time */
    /* 138 */ s32 trailKind;
    /* 13C */ s32 hitSpeed;
    /* 140 */ s32 maxVolume;
    /* 144 */ s32 cruiseSpeed;
    /* 148 */ s32 topSpeed;     /* world speed of speed 0x10000 */
    /* 14C */ s32 speedScale;   /* 0x10000000 / topSpeed */
    /* 150 */ const s32 *throttleCurve;
    /* 154 */ const s32 *brakeCurve;
};

/* gPlayerPads: the keys of one player */
struct Pad {
    u16 held;
    u16 pressed;
    s32 steer;                  /* -0x100, 0, 0x100 */
    s32 pitch;
};

/* the flight paths of the computer racers */
struct AiPathNode {
    /* 00 */ s16 x;
    /* 02 */ s16 y;
    /* 04 */ s16 z;
    /* 06 */ u16 firstLink;
    /* 08 */ u16 linkCount;
    /* 0A */ u16 heading;       /* across the gate, 0x10000 a full turn */
    /* 0C */ u16 turboZone;    /* here a computer racer may use this item */
    /* 0E */ u16 redZone;      /* red zingers; in a boss race the pellets that the boss fires here */
    /* 10 */ u16 yellowZone;   /* yellow zingers; in a boss race a boss shot */
    /* 12 */ u16 fixedHeight;   /* act_comp_player reads two bytes here, the first one switches AiRacer.itemNow on */
    /* 14 */ s16 gateX;          /* one end of the gate */
    /* 16 */ s16 gateZ;
    /* 18 */ s16 gateDX;         /* vector to the other end */
    /* 1A */ s16 gateDZ;
    /* 1C */ s16 normalX;        /* of the gate, 8.8 */
    /* 1E */ s16 normalZ;
    /* 20 */ s32 distance;
    /* 24 */ s32 fraction;      /* where to cross the gate, 0-0x10000 */
    /* 28 */ u8 marker;         /* boss fights: markers stand at both ends of this gate */
    /* 29 */ u8 passing;        /* the planes change places here */
    /* 2A */ u8 markerSide;     /* compared with PlayerBoss.markerSide */
    /* 2B */ u8 unk2B;          /* always 0 */
};

struct AiPathLink {
    u16 node;
    u16 weight;
};

struct AiPath {
    u16 startNode;
    s16 nodeCount;
    struct AiPathNode nodes[1];
};

/* A wall of the track, 0x34 bytes; the level has two lists. The walls of a list are joined to
   closed lines. All vectors here are of length 1 and 24.8. */
struct Edge {
    /* 00 */ s32 normalX;       /* distance from the wall: x * normalX + z * normalZ + distance */
    /* 04 */ s32 normalZ;
    /* 08 */ s32 distance;
    /* 0C */ s32 startX;        /* the same for the line across its first end */
    /* 10 */ s32 startZ;
    /* 14 */ s32 startDistance;
    /* 18 */ s32 x1;
    /* 1C */ s32 z1;
    /* 20 */ s32 x2;
    /* 24 */ s32 z2;
    /* 28 */ s32 dirX;          /* 16.16 */
    /* 2C */ s32 dirZ;
    /* 30 */ u16 prev;
    /* 32 */ u16 next;
};

struct EdgeList {
    s32 count;
    struct Edge edges[1];
};

/* the grid cells that an edge touches */
struct EdgeCells {
    u32 x;
    u32 z;
};

struct Particle {
    /* 00 */ s32 x;
    /* 04 */ s32 y;
    /* 08 */ s32 z;
    /* 0C */ s32 vx;
    /* 10 */ s32 vy;
    /* 14 */ s32 vz;
    /* 18 */ s32 life;
    /* 1C */ u32 flags;
};

/* what a plane touched last */
#define OBJ_TOUCHED(obj) (*(struct Object **)&(obj)->touched)

/* Values of a character, all distances and speeds in the game's own units */
struct CharInfo {
    /* 00 */ s32 unk0;
    /* 04 */ s32 sprite;        /* index into gSpriteTable */
    /* 08 */ s32 scale;
    /* 0C */ s32 engineSample;
    /* 10 */ s32 rollSample;
    /* 14 */ s32 maxVolume;
    /* 18 */ s32 maxVolume2;
    /* 1C */ s32 mass;
    /* 20 */ s32 radius;
    /* 24 */ s32 turnFactor;
    /* 28 */ s32 turnAccel;
    /* 2C */ s32 levelAccel;    /* of the bank, without a key */
    /* 30 */ s32 unk30;
    /* 34 */ s32 topSpeed;      /* world speed of speed 0x10000 */
    /* 38 */ s32 cruiseSpeed;   /* speed without the throttle */
    /* 3C */ s32 maxY;
    /* 40 */ s32 minY;
    /* 44 */ s32 climbSpeed;
    /* 48 */ s32 climbAccel;
    /* 4C */ s32 riseAccel;     /* without a key */
    /* 50 */ s32 diveSpeed;
    /* 54 */ s32 diveAccel;
    /* 58 */ s32 sinkAccel;     /* without a key */
    /* 5C */ s32 hitSpeed;
    /* 60 */ s32 pelletUp;      /* where its pellets start */
    /* 64 */ s32 pelletFront;
    /* 68 */ s32 unk68;
    /* 6C */ const s32 *throttleCurve;  /* acceleration by speed >> 11 */
    /* 70 */ const s32 *brakeCurve;
};

struct Checkpoint {
    s16 x;
    s16 y;
    s16 z;
    s16 next;                   /* -1 after the last */
    s16 end;                    /* the last point holds the heading to leave with: from there */
    s16 leave;                  /* the autopilot starts to let go here */
};

struct AutopilotPath {
    s32 count;
    struct Checkpoint points[1];
};

/* Object.data of a booster */
struct BoosterInfo {
    s32 id;
    s32 next;                   /* id of the next one in the chain, -1 none */
    s32 unk8;
    s32 boostTime;
    s32 unk10;
    s32 stunt;                  /* only in the last of a chain: Racer.boostStunt */
};

/* Object.data of a weapon */
struct WeaponInfo {
    s32 unk0[2];
    s32 owner;                  /* racer who fired it */
};

#define RACER_INFO(obj) ((struct RacerInfo *)(obj)->data)

extern struct Racer gRacerData[8];
extern struct EdgeCells gTrackEdgeCells[100];
extern struct EdgeCells gTrackEdgeCells2[100];
extern s32 gAreaMinX;
extern s32 gAreaSizeX;
extern s32 gAreaMinZ;
extern s32 gAreaSizeZ;
extern s32 gAutopilotPointCount;
extern const struct Checkpoint *gAutopilotPoints;
extern struct AiRacer gAiRacers[8];
extern struct Pad gPlayerPads[4];
extern const struct AiPathNode *gAiPathNodes;
extern const struct AiPathLink *gAiPathLinks;
extern s16 gAiPathHeader;
extern s16 gAiPathCount;

struct CompSpeed {
    s32 factor;                 /* 16.16 */
    s32 slowFactor;             /* the same for a racer with full spread (prototype) */
    s32 spreadRandom;
    s32 spreadFactor;           /* 24.8 */
};

extern const struct CompSpeed gCompSpeedByClass[6];

/* mathematical functions: the result depends on the arguments only. The compiler moves such calls and
   gives other odds to the branches around them. */
#ifndef MATH_CODE
#define MATH_CODE __attribute__((long_call, const))
#endif

extern s32 sin_fx(s32 angle) MATH_CODE;
extern s32 cos_fx(s32 angle) MATH_CODE;
extern u32 ram_divide(u32 num, u32 denom) MATH_CODE;
extern s32 isqrt(s32 x) MATH_CODE;
extern s16 ram_atan2(s32 x, s32 y) IWRAM_CODE;
extern s16 angle_diff_iwram(u16 a, u16 b) MATH_CODE;

static inline s32 absolute(s32 x)
{
    if (x > 0)
        return x;
    return -x;
}

static inline s32 absolute2(s32 x)
{
    return x < 0 ? -x : x;
}

/* ram_divide knows no signs */
static inline s32 sdiv(s32 num, s32 denom)
{
    s32 r = ram_divide(num < 0 ? -num : num, denom < 0 ? -denom : denom);

    if ((num ^ denom) < 0)
        r = -r;
    return r;
}

s32 ai_choose_next_node(struct Object *obj, struct AiRacer *ai, s32 index);
s32 ai_pick_gate_fraction(struct Object *obj, struct AiRacer *ai, const struct AiPathNode *node);
s32 ai_pick_gate_height(struct Object *obj, struct AiRacer *ai, const struct AiPathNode *node);
u32 grid_span_mask_sorted(s32 a, s32 b, s32 min, s32 size);
struct Particle *particle_new_reserved(void);
s32 div(s32 denom, s32 num);
u32 rng_a_u16(void);
s32 rng_a_range(s32 min, s32 max);
u32 rng_b_u16(void);

s32 gamesfx_play(s32 sfx, s32 volume, s32 pitch, s32 loop, s32 priority, s32 unk);
s32 gamesfx_play_at(s32 x, s32 y, s32 z, s32 sfx, s32 volume, s32 pitch, s32 loop, s32 priority, s32 unk);
void gamesfx_play_voice(struct Object *obj, s32 clip, s32 unk);
void gamesfx_stop(s32 *handle);
void gamesfx_release(s32 *handle);
s32 gamesfx_play_endcb(void (*end)(void), s32 unk, s32 sfx, s32 volume, s32 pitch, s32 loop, s32 priority, s32 unk2);
s32 gamesfx_play_cb(s32 (*volume)(struct Object *obj), s32 (*pitch)(struct Object *obj), struct Object *obj,
                    s32 sfx, s32 startVolume, s32 startPitch, s32 loop, s32 priority, s32 unk);
s32 gamesfx_play_cb_endcb(s32 (*volume)(struct Object *obj), s32 (*pitch)(struct Object *obj), void (*end)(struct Object *obj),
                          struct Object *obj, s32 sfx, s32 startVolume, s32 startPitch, s32 loop, s32 priority, s32 unk);
s32 player_engine_vol(struct Object *obj);
s32 player_sfx_local_vol_cb1(struct Object *obj);
s32 player_sfx_local_vol_cb2(struct Object *obj);
s32 player_sfx_local_pitch_cb(struct Object *obj);
s32 player_sfx_remote_vol_cb1(struct Object *obj);
s32 player_sfx_remote_vol_cb2(struct Object *obj);
s32 player_engine_pitch_remote(struct Object *obj);
s32 player_sfx_remote_pitch_cb1(struct Object *obj);
s32 player_sfx_remote_pitch_cb2(struct Object *obj);
s32 comp_sfx_vol_cb1(struct Object *obj);
s32 comp_sfx_vol_cb2(struct Object *obj);
s32 comp_sfx_pitch_cb1(struct Object *obj);
s32 comp_sfx_pitch_cb2(struct Object *obj);
void comp_engine_sample_end(struct Object *obj);
s32 sfx_doppler(struct Object *listener, struct Object *source, s32 pitch);
void sound_set_music_volume(s32 volume);
void music_play_jingle(s32 song, s32 time);
void voice_hit_victim(struct Object *attacker, struct Object *victim);
void voice_hit_attacker(struct Object *attacker, struct Object *victim);

void racer_pal_pulse_reset(struct Object *obj);
void racer_pal_pulse_update(struct Object *obj);
void racer_pal_pulse_end(struct Object *obj);
void racer_flash_palette(struct Object *obj);
s32 weaponAllocate(struct Object *obj);
void racer_take_damage(struct Object *obj, s32 damage);

void player_engine_sample_end(struct Object *obj);
s32 racer_item_level(struct Object *obj);
s32 player_track_edges(struct Object *obj, struct Racer *racer);
void player_hit(struct Object *obj, struct Racer *racer, s32 pieces);
s32 player_hit_spin(struct Object *obj, s32 attacker, s32 shake, s32 spin);
void player_start_boost(struct Object *obj, s32 a, s32 b, s32 c, s32 d, s32 e);
void player_on_hit(struct Object *obj);
const struct CharInfo *racer_init_character(struct Object *obj);
void ghost_event_add_blue(s32 booster, s32 b, s32 c, s32 d);
void ghost_event_add_autopilot(void);
s32 comp_hit(struct Object *obj, s32 attacker, s32 spin);
void comp_start_boost(struct Object *obj, s32 a, s32 b, s32 c);
void comp_on_hit(struct Object *obj);

#endif
