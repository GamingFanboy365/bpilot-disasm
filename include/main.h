#ifndef MAIN_H
#define MAIN_H

/* The race: set-up, main loop, interrupt handlers, random numbers */
#include "types.h"

/* Bits of gRaceFlags */
#define RACE_QUIT 0
#define RACE_BLANK 1
#define RACE_FLYBY 2
#define RACE_RESTART 4
#define RACE_FINISHED 5
#define RACE_REDRAW 7           /* a frame is ready to be shown */
#define RACE_PAUSED 8
#define RACE_LINK 10
#define RACE_FADE_DONE 11
#define RACE_FLASH 12           /* lightning: the palette is white */
#define RACE_RENDERER_B 13      /* boss fights */
#define RACE_RUNNING 14
#define RACE_FRAME_READY 15
#define RACE_FADING 16
#define RACE_CREDITS_LEFT 17    /* race_lines_squeeze_half: the window is on the left half */

extern vu32 gRaceFlags;

static inline s32 race_flag_get(s32 bit)
{
    return (gRaceFlags >> bit) & 1;
}

#define race_flag_set(bit) (gRaceFlags |= 1 << (bit))
#define race_flag_clear(bit) (gRaceFlags &= ~(1 << (bit)))

/* Bits of gFrameCount above the counter */
#define FRAME_PAUSED 15

static inline s32 frame_flag_get(s32 bit)
{
    return (gFrameCount >> bit) & 1;
}

struct Rng {
    u32 state;
    u32 bit32;                  /* the generator shifts 33 bits: the highest one */
};

/* What the race leaves behind for the front end */
struct RaceResults {
    /* 000 */ s32 place[8];
    /* 020 */ s32 lapMarks[8][10];
    /* 160 */ s32 ending;       /* 1 finished, 2 restarted, 3 quit, 4 link error */
    /* 164 */ s32 linkError;
    /* 168 */ u8 coins;         /* silver coins and KONG letters in the race code; the menus use them as Jiggy pages and notes */
    /* 169 */ u8 letters;
};

/* State of the front end, from gGameMode on */
struct GameMode {
    /* 00 */ s32 mode;
    /* 04 */ s32 unk4[3];
    /* 10 */ s32 gpClass;
    /* 14 */ s32 unk14[0x32];
    /* DC */ s8 linkId;
    /* DD */ u8 playerCount;
    /* DE */ s16 racerCount;
};

extern struct GameMode gGameMode;
extern struct RaceResults gRaceResults;
extern u32 gRaceTicks;
extern vu32 gRaceVblankCount;
extern u16 gRaceKeysHeld;
extern u16 gRaceKeysPressed;
extern volatile s32 gDrawBuffer;
extern volatile s32 gShowBuffer;
extern s32 gNextMode;
extern u8 gLinkMode;
extern u16 gPlayerKeysHeld[4];
extern u16 gPlayerKeysPressed[4];
extern s32 gPlayerRacePhase[4];

void race_vblank_common(void);
void rng_a_seed(u32 seed);
void rng_b_seed(u32 seed);
void rng_c_seed(u32 seed);
u32 rng_a_u16(void);
u32 rng_b_u16(void);
u32 rng_c_u16(void);
u16 rng_a_range(s32 lo, s32 hi);
u16 rng_b_range(s32 lo, s32 hi);
void race_shutdown(void);
void game_init(void);
void game_process(void);
void race_vblank(void);
void race_results_export(void);

#endif
