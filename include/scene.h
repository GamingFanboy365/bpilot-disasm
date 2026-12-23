#ifndef SCENE_H
#define SCENE_H

#include "types.h"

/* What the consoles send each other */
struct ScenePacket {
    u8 type;
    u8 full;
    u16 pressed;
    u16 held;
    u8 unk6[10];
};

/* Race loop of an earlier version (scene_main_old); the real race does not use it */
struct Scene {
    u8 flags;
    u8 unk1[3];
    u16 brightness;
    s16 brightnessShown;        /* as in struct Brightness */
    u8 unk8[0xC];
    s32 exit;                   /* 0x14 */
    u8 paused;                  /* 0x18 */
    u8 player;
    u8 pausePressed;
    u8 previousState;
    u8 state;                   /* 0x1C */
    u8 blinkDone;
    vu8 wipe;
    u8 unk1F[9];
    s32 timer;                  /* 0x28 */
    u8 unk2C[0x1F4 - 0x2C];
    s32 inputDelay;             /* 0x1F4 */
    struct ScenePacket packet;  /* 0x1F8 */
    u16 keysPressed[4][10];     /* 0x208: per player, last frames */
    u16 keysHeld[4][10];
    u8 inputCount[4];           /* 0x2A8 */
};

extern struct Scene *gScene;

extern void scene_set_state(s32 state);
extern void scene_change_state(s32 state);

#endif
