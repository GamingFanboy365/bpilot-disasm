/* The wipe made of 6 x 4 cubes that fall into the screen, and out of it */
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
extern const s32 gCubeWipeTable[4];
extern const s32 gCubeWipeColumnDelays[6];
extern const s32 gCubeWipeColumnX[6];
extern const s32 gCubeWipeRowY[4];

#ifdef VERSION_PROTO
extern s32 counter_anim_step(void);
#define CUBE_STEP(sound) counter_anim_step()    /* silent */
#else
extern s32 counter_anim_step(s32 sound);
#define CUBE_STEP(sound) counter_anim_step(sound)
#endif

/* The cubes fall out of the screen; 1 = done */
s32 counter_anim_update(void)
{
    if (gCubeWipe) {
        if (CUBE_STEP(0)) {
            mem_free(gCubeWipe);
            gCubeWipe = NULL;
        } else {
            return 0;
        }
    }
    return 1;
}

/* The cubes fall into the screen; 1 = it is covered */
s32 fe_cube_wipe_update(void)
{
    struct Cube *cube;
    s32 i, j;

    if (gCubeWipe == NULL) {
        gCubeWipe = mem_alloc(sizeof(struct CubeWipe), 8);
        if (spr_res_is_compressed(SPRITE_ID(0x6A)) && !spr_res_is_loaded(SPRITE_ID(0x6A)))
            spr_res_load(SPRITE_ID(0x6A));
        spr_res_set_shared(SPRITE_ID(0x6A));
        for (i = 0; i < 6; i++) {
            gCubeWipe->columns[i].delay = gCubeWipeColumnDelays[i];
            gCubeWipe->columns[i].x = gCubeWipeColumnX[i];
            for (j = 0; j < 4; j++) {
                cube = &gCubeWipe->columns[i].cubes[j];
                cube->state = 0;
                cube->sprite = spr_create(SPRITE_ID(0x6A));
                spr_set_layer(cube->sprite, 0, 0);
                spr_set_pos(cube->sprite, 0, 0, 0x40);
                cube->delay = gCubeWipeTable[j];
                cube->y = (gCubeWipeRowY[j] - 184) << 8;
                cube->targetY = gCubeWipeRowY[j] << 8;
                cube->speed = 0x800;
                cube->acceleration = 0;
                cube->maxSpeed = 0x800;
            }
        }
    }
    if (CUBE_STEP(1)) {
        for (i = 0; i < 6; i++) {
            gCubeWipe->columns[i].delay = gCubeWipeColumnDelays[i];
            for (j = 0; j < 4; j++) {
                cube = &gCubeWipe->columns[i].cubes[j];
                cube->state = 0;
                cube->delay = gCubeWipeTable[j];
                cube->targetY = (gCubeWipeRowY[j] + 192) << 8;
                cube->speed = 0;
                cube->acceleration = 0x80;
                cube->maxSpeed = 0xC00;
            }
        }
        fe_bg_scroll_reset();
        return 1;
    }
    return 0;
}
