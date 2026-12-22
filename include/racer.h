#ifndef RACER_H
#define RACER_H

/* The planes of a race: player, computer racers and what they share */
#include "types.h"
#include "object.h"
#include "game.h"

/* RacerInfo.flags */
#define RACER_BOOST 0x40
#define RACER_HIT 0x80
#define RACER_HIT_SPIN 0x100
#define RACER_INVINCIBLE 0x1000
#define RACER_WOBBLE 0x2000
#define RACER_FINISHED 0x8000
#define RACER_ON_ROUTE 0x10000
#define RACER_AIMED_AT 0x20000
#define RACER_OUT 0x40000       /* out of the battle */
#define RACER_REMOVED 0x80000
#define RACER_FLASH 0x200000

/* Object.data of a plane */
struct RacerInfo {
    /* 00 */ u32 flags;
    /* 04 */ s32 index;
    /* 08 */ s32 state;
    /* 0C */ s16 unkC;
    /* 0E */ s16 heading;
    /* 10 */ s16 unk10;
    /* 12 */ s16 unk12;
    /* 14 */ s32 unk14;
    /* 18 */ s32 unk18;
    /* 1C */ s32 unk1C;
    /* 20 */ s32 unk20;
    /* 24 */ s32 unk24;
    /* 28 */ s32 unk28;
    /* 2C */ s32 unk2C;
    /* 30 */ s32 unk30;
    /* 34 */ s32 unk34;
    /* 38 */ s16 unk38;
    /* 3A */ s16 unk3A;
    /* 3C */ s32 unk3C;
    /* 40 */ s32 unk40;
    /* 44 */ s32 unk44;
    /* 48 */ s32 unk48;
    /* 4C */ s32 unk4C;
    /* 50 */ s32 unk50;
    /* 54 */ s32 unk54;
    /* 58 */ s16 unk58;
    /* 5A */ s16 unk5A;
    /* 5C */ s16 unk5C;
    /* 5E */ s16 invincibleTimer;
    /* 60 */ s16 wobbleTimer;
    /* 62 */ s16 unk62;
    /* 64 */ s16 unk64[2];
    /* 68 */ s16 unk68;
    /* 6A */ s16 unk6A;
    /* 6C */ s16 unk6C;
    /* 6E */ s16 boostCount;
    /* 70 */ s16 unk70[2];
    /* 74 */ s16 score;
    /* 76 */ s16 unk76[2];      /* [0]: node of the track */
    /* 7A */ s8 unk7A;          /* place at the end in the upper bits */
    /* 7B */ s8 lap;            /* from 1 */
    /* 7C */ u8 isGhost;
    /* 7D */ u8 unk7D[7];
    /* 84 */ s32 unk84;
    /* 88 */ s32 engineSfx;     /* handle */
    /* 8C */ s32 isAudible;     /* near enough to the local player for an engine sound */
    /* 90 */ s32 distance;      /* from the camera, 0x800: silent */
    /* 94 */ u8 unk94[0xC];
};

/* A racer flown by a player (or a ghost), by RacerInfo.index */
struct Racer {
    /* 000 */ s16 edge[2];      /* the wall of each list it is next to */
    /* 004 */ s32 unk4[2];
#ifndef VERSION_PROTO
    /* 00C */ s32 unkC;         /* every offset from here on is 4 less in the prototype */
#endif
    /* 010 */ s32 edgeList;     /* 0 none, 1 or 2: it touches a wall of that list */
    /* 014 */ s32 edgeTurn;     /* turn away from the wall */
    /* 018 */ s32 unk18[3];
    /* 024 */ s32 boostState;   /* 1 on, 4 cut short */
    /* 028 */ s32 unk28;
    /* 02C */ s32 unk2C[3];
    /* 038 */ s32 unk38;
    /* 03C */ s32 unk3C;
    /* 040 */ s32 unk40;
    /* 044 */ s32 unk44;
    /* 048 */ s32 unk48;
    /* 04C */ s32 unk4C;
    /* 050 */ s32 unk50;
    /* 054 */ s32 hitState;     /* 3 hit, 4 spinning down */
    /* 058 */ s32 unk58;
    /* 05C */ s32 unk5C;
    /* 060 */ s32 unk60;
    /* 064 */ s16 unk64;
    /* 066 */ s16 hitYaw;
    /* 068 */ s32 unk68;
    /* 06C */ s16 unk6C;
    /* 06E */ s16 spinPitch;
    /* 070 */ s32 unk70[2];
    /* 078 */ s32 unk78;
    /* 07C */ s32 unk7C[3];
    /* 088 */ s32 maxY;
    /* 08C */ s32 minY;
    /* 090 */ s32 unk90[4];
    /* 0A0 */ s32 unkA0;
    /* 0A4 */ s32 unkA4[7];
    /* 0C0 */ s32 unkC0[6];
    /* 0D8 */ s32 unkD8;
    /* 0DC */ s32 unkDC;
    /* 0E0 */ s32 speed;
    /* 0E4 */ s32 unkE4;
    /* 0E8 */ s32 unkE8;
    /* 0EC */ s32 unkEC[14];
    /* 124 */ s32 unk124;
    /* 128 */ s32 unk128;
    /* 12C */ s32 unk12C;
    /* 130 */ s32 unk130;
    /* 134 */ s32 unk134;
    /* 138 */ s32 unk138;
    /* 13C */ s32 unk13C;
    /* 140 */ s32 unk140;
    /* 144 */ s32 unk144[2];
    /* 14C */ s32 unk14C;
    /* 150 */ s32 unk150[2];
    /* 158 */ s32 unk158;
    /* 15C */ s16 unk15C;
    /* 160 */ s32 unk160;
    /* 164 */ s32 unk164;
    /* 168 */ s32 unk168;
    /* 16C */ s32 unk16C[4];
    /* 17C */ s32 autopilotSpeed;
    /* 180 */ s32 unk180;
    /* 184 */ s32 unk184;
    /* 188 */ s32 unk188;
    /* 18C */ s32 engineSample;
    /* 190 */ s32 enginePitch;
    /* 194 */ s32 engineVolume;
    /* 198 */ s32 engineState;
    /* 19C */ s32 unk19C[2];
    /* 1A4 */ s32 curvePoint;   /* next point of the autopilot's path to read */
    /* 1A8 */ s32 curveX[4];    /* the last four points of it */
    /* 1B8 */ s32 curveY[4];
    /* 1C8 */ s32 curveZ[4];
    /* 1D8 */ s32 unk1D8;
    /* 1DC */ s32 maxVolume;
    /* 1E0 */ s32 maxVolume2;
    /* 1E4 */ s32 unk1E4;
    /* 1E8 */ s32 unk1E8;
    /* 1EC */ s32 unk1EC;
    /* 1F0 */ s32 hitSpeed;     /* a hit slows the plane down to this */
    /* 1F4 */ s32 unk1F4;
    /* 1F8 */ s32 unk1F8;
    /* 1FC */ s32 unk1FC;       /* 0x10000000 / unk1F4 */
    /* 200 */ const void *unk200;
    /* 204 */ const void *unk204;
};

/* A computer racer, by RacerInfo.index */
struct AiRacer {
    /* 000 */ s16 unk0;
    /* 002 */ s16 unk2;
    /* 004 */ s16 unk4;
    /* 006 */ s16 unk6;
    /* 008 */ s32 unk8;
    /* 00C */ s16 unkC;
    /* 010 */ s32 spread;       /* how far it strays from the ideal line */
    /* 014 */ s32 unk14[2];
    /* 01C */ s32 node;         /* the last of the four gates ahead */
    /* 020 */ s32 gateX[4];     /* where it wants to cross them */
    /* 030 */ s32 gateY[4];
    /* 040 */ s32 gateZ[4];
    /* 050 */ s32 unk50;
    /* 054 */ s32 unk54;
    /* 058 */ s32 unk58;
    /* 05C */ s32 unk5C;
    /* 060 */ s32 unk60;
    /* 064 */ s32 unk64;
    /* 068 */ s32 unk68;
    /* 06C */ s32 unk6C;
    /* 070 */ s32 unk70;
    /* 074 */ s32 unk74;
    /* 078 */ s32 unk78;
    /* 07C */ s32 unk7C;
    /* 080 */ s32 unk80;
    /* 084 */ s32 unk84;
    /* 088 */ s32 unk88;
    /* 08C */ s32 unk8C;
    /* 090 */ s32 unk90[3];
    /* 09C */ s32 speed;
    /* 0A0 */ s32 unkA0;
    /* 0A4 */ s32 unkA4;
    /* 0A8 */ s32 cruiseY;
    /* 0AC */ s32 maxY;
    /* 0B0 */ s32 minY;
    /* 0B4 */ s32 unkB4;
    /* 0B8 */ s32 unkB8;
    /* 0BC */ s32 unkBC[12];
    /* 0EC */ s32 unkEC;
    /* 0F0 */ s32 unkF0;
    /* 0F4 */ s32 unkF4;
    /* 0F8 */ s32 unkF8;
    /* 0FC */ s32 unkFC;
    /* 100 */ s32 unk100;
    /* 104 */ s32 engineSample;
    /* 108 */ s32 enginePitch;
    /* 10C */ s32 engineVolume;
    /* 110 */ s32 engineState;
    /* 114 */ s32 unk114;
    /* 118 */ s16 unk118;
    /* 11C */ s32 boostState;
    /* 120 */ s32 unk120[2];
    /* 128 */ s32 unk128;
    /* 12C */ s32 unk12C;
    /* 130 */ s32 unk130;
    /* 134 */ s32 unk134;
    /* 138 */ s32 unk138;
    /* 13C */ s32 hitSpeed;
    /* 140 */ s32 maxVolume;
    /* 144 */ s32 unk144;
    /* 148 */ s32 unk148;       /* top speed */
    /* 14C */ s32 unk14C;       /* 0x10000000 / unk148 */
    /* 150 */ const void *unk150;
    /* 154 */ const void *unk154;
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
    /* 0A */ u16 unkA[4];
    /* 12 */ u16 fixedHeight;
    /* 14 */ s16 gateX;          /* one end of the gate */
    /* 16 */ s16 gateZ;
    /* 18 */ s16 gateDX;         /* vector to the other end */
    /* 1A */ s16 gateDZ;
    /* 1C */ s16 normalX;        /* of the gate, 8.8 */
    /* 1E */ s16 normalZ;
    /* 20 */ s32 distance;
    /* 24 */ s32 fraction;      /* where to cross the gate, 0-0x10000 */
    /* 28 */ s32 unk28;
};

struct AiPathLink {
    u16 node;
    u16 weight;
};

struct AiPath {
    u16 unk0;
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
#define OBJ_TOUCHED(obj) (*(struct Object **)&(obj)->unk90)

/* Values of a character, all distances and speeds in the game's own units */
struct CharInfo {
    /* 00 */ s32 unk0[3];
    /* 0C */ s32 unkC;
    /* 10 */ s32 unk10;
    /* 14 */ s32 maxVolume;
    /* 18 */ s32 maxVolume2;
    /* 1C */ s32 unk1C;
    /* 20 */ s32 radius;
    /* 24 */ s32 unk24;
    /* 28 */ s32 unk28;
    /* 2C */ s32 unk2C;
    /* 30 */ s32 unk30;
    /* 34 */ s32 unk34;
    /* 38 */ s32 unk38;
    /* 3C */ s32 maxY;
    /* 40 */ s32 minY;
    /* 44 */ s32 unk44;
    /* 48 */ s32 unk48;
    /* 4C */ s32 unk4C;
    /* 50 */ s32 unk50;
    /* 54 */ s32 unk54;
    /* 58 */ s32 unk58;
    /* 5C */ s32 hitSpeed;
    /* 60 */ s32 unk60[3];
    /* 6C */ const void *unk6C;
    /* 70 */ const void *unk70;
};

struct Checkpoint {
    s16 x;
    s16 y;
    s16 z;
    s16 unk6[3];
};

struct AutopilotPath {
    s32 count;
    struct Checkpoint points[1];
};

/* Object.data of a booster */
struct BoosterInfo {
    s32 unk0;
    s32 owner;                  /* -1 none */
    s32 unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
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
    s32 unk4[3];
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
s32 player_hit_spin(struct Object *obj, s32 attacker, s32 weapon, s32 spin);
void player_start_boost(struct Object *obj, s32 a, s32 b, s32 c, s32 d, s32 e);
void player_on_hit(struct Object *obj);
const struct CharInfo *racer_init_character(struct Object *obj);
void ghost_event_add_blue(s32 booster, s32 b, s32 c, s32 d);
void ghost_event_add_autopilot(void);
s32 comp_hit(struct Object *obj, s32 attacker, s32 spin);
void comp_start_boost(struct Object *obj, s32 a, s32 b, s32 c);
void comp_on_hit(struct Object *obj);

#endif
