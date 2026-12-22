#ifndef ANIMATION_H
#define ANIMATION_H

/* Characters and the data of a racer */
#include "types.h"
#include "object.h"

struct CharInfo {
    /* 00 */ s32 unk0;
    /* 04 */ s32 sprite;        /* index into gSpriteTable */
    /* 08 */ s32 scale;
    /* 0C */ s32 unkC[4];
    /* 1C */ s32 mass;
    /* 20 */ s32 radius;
    /* 24 */ s32 unk24[20];
    /* 74 */ const u16 *pulsePalette;
    /* 78 */ const u16 *flashPalette;
};

/* Object.data of a racer */
struct RacerData {
    /* 00 */ u32 flags;
    /* 04 */ s32 racer;
    /* 08 */ u8 unk8[4];
    /* 0C */ s16 pitch;
    /* 0E */ s16 yaw;
    /* 10 */ s16 roll;
    /* 12 */ u8 unk12[0x3A];
    /* 4C */ s32 mass;
    /* 50 */ s32 inverseMass;
    /* 54 */ u8 unk54[0xA];
    /* 5E */ s16 pulseTimer;
    /* 60 */ s16 wobbleTimer;
    /* 62 */ s16 pellets;
    /* 64 */ s16 pelletTimer;
    /* 66 */ s16 flashTimer;
    /* 68 */ u8 unk68[4];
    /* 6C */ u16 letters;      /* KONG letters taken; bit 4: a letter is on its way, bit 5: it has arrived */
    /* 6E */ u16 boosterChain; /* blue boosters touched in a row */
    /* 70 */ s32 nodeDistance;  /* to the line of the next track node, negative before it */
    /* 74 */ s16 progress;      /* track nodes passed */
    /* 76 */ u16 trackNode;
    /* 78 */ u8 lapBack;          /* the lap before the plane went back over the start line, or 0 */
    /* 79 */ u8 wrongWay;
    /* 7A */ u8 newLap:4;
             u8 finished:4;       /* not 0: finished */
    /* 7B */ s8 lap;
    /* 7C */ u8 ghost;
    /* 7D */ u8 unk7D[3];
    /* 80 */ s32 lastTicks;      /* time spent at the last place */
    /* 84 */ s32 energy;       /* battle */
    /* 88 */ s32 unk88;
    /* 8C */ s32 inHearing;    /* .hearDistance was set by act_sfx */
    /* 90 */ s32 hearDistance;
    /* 94 */ s32 unk94[3];
};

extern const struct CharInfo *const gCharInfo[9];

const u16 *racer_get_palette(s32 racer);
void racer_restore_palette(struct Object *obj);
void racer_flash_end(struct Object *obj);
void fade_to_black(void);
void fade_to_normal(void);

#endif
