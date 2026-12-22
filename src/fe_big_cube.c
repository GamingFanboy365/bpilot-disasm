/* One step of the wipe made of 6 x 4 cubes; the rest is in cubewipe.c */
#include "frontend.h"

struct Cube {
    s32 state;                  /* 0 waiting, 2 falling, 3 at its place */
    s32 sprite;
    s32 delay;
    s32 y;                      /* 8.8 */
    s32 targetY;
    s32 speed;
    s32 acceleration;
    s32 maxSpeed;
};

struct CubeColumn {
    s32 delay;
    s32 x;
    struct Cube cubes[4];
};

struct CubeWipe {
    s32 unk0;
    struct CubeColumn columns[6];
};

extern struct CubeWipe *gCubeWipe;

/* 1 = all cubes are at their places */
#ifdef VERSION_PROTO
s32 counter_anim_step(void)
#else
s32 counter_anim_step(s32 sound)
#endif
{
    s32 done, i, j;
    struct Cube *cube;

    for (i = 0; i < 6; i++) {
        if (gCubeWipe->columns[i].delay == 0) {
            for (j = 0; j < 4; j++) {
                cube = &gCubeWipe->columns[i].cubes[j];
                switch (cube->state) {
                case 0:
                    if (cube->delay == 0)
                        cube->state = 2;
                    else
                        cube->delay--;
                    break;
                case 2:
                    cube->speed += cube->acceleration;
                    if (cube->speed > cube->maxSpeed) {
                        cube->speed = cube->maxSpeed;
                        cube->acceleration = 0;
                    }
                    cube->y += cube->speed;
                    if (cube->y > cube->targetY) {
#ifndef VERSION_PROTO
                        if (sound)
                            snd_play(0xAB, 0x3C, 0x12800);
#endif
                        cube->y = cube->targetY;
                        cube->speed = 0;
                        cube->state = 3;
                    }
                    break;
                }
            }
        } else {
            gCubeWipe->columns[i].delay--;
        }
    }
    done = 1;
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 4; j++) {
            cube = &gCubeWipe->columns[i].cubes[j];
            if (cube->state != 3)
                done = 0;
        }
    }
    return done;
}
