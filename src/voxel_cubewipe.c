/* The wipe made of 6 x 4 cubes that fall into the screen, and out of it */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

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
extern const s32 gCubeWipeRowDelay[4];
extern const s32 gCubeWipeColumnDelay[6];
extern const s32 gCubeWipeColumnX[6];
extern const s32 gCubeWipeRowY[4];

void fe_cube_wipe_draw(void)
{
    s32 i, j;

    for (i = 0; i < 6; i++) {
        for (j = 0; j < 4; j++) {
            struct Cube *cube = &gCubeWipe->columns[i].cubes[j];

            sprite_draw_at(cube->sprite, gCubeWipe->columns[i].x << 8, cube->y, 0x80);
        }
    }
}

/* 1: every cube is at its place */
s32 fe_cube_wipe_step(void)
{
    s32 i, j, done;

    for (i = 0; i < 6; i++) {
        if (gCubeWipe->columns[i].delay == 0) {
            for (j = 0; j < 4; j++) {
                struct Cube *cube = &gCubeWipe->columns[i].cubes[j];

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
                        cube->y = cube->targetY;
                        cube->speed = 0;
                        cube->state = 3;
                    }
                    break;
                case 3:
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
            struct Cube *cube = &gCubeWipe->columns[i].cubes[j];

            if (cube->state != 3)
                done = 0;
        }
    }
    return done;
}

/* The cubes fall into the screen; 1 = it is covered */
s32 fe_cube_wipe_cover(void)
{
    struct Cube *cube;
    s32 i, j;

    if (gCubeWipe == NULL) {
        gCubeWipe = heap_alloc(sizeof(struct CubeWipe), 8);
        if (sprite_gfx_is_compressed(0xA8) && !sprite_gfx_is_loaded(0xA8))
            sprite_gfx_load(0xA8);
        sprite_res_set_shared(0xA8);
        for (i = 0; i < 6; i++) {
            gCubeWipe->columns[i].delay = gCubeWipeColumnDelay[i];
            gCubeWipe->columns[i].x = gCubeWipeColumnX[i];
            for (j = 0; j < 4; j++) {
                cube = &gCubeWipe->columns[i].cubes[j];
                cube->state = 0;
                cube->sprite = sprite_create(0xA8);
                sprite_set_layer(cube->sprite, 0, 0);
                sprite_draw_at(cube->sprite, 0, 0, 0x40);
                cube->delay = gCubeWipeRowDelay[j];
                cube->y = (gCubeWipeRowY[j] - 184) << 8;
                cube->targetY = gCubeWipeRowY[j] << 8;
                cube->speed = 0x800;
                cube->acceleration = 0;
                cube->maxSpeed = 0x800;
            }
        }
    }
    if (fe_cube_wipe_step()) {
        for (i = 0; i < 6; i++) {
            gCubeWipe->columns[i].delay = gCubeWipeColumnDelay[i];
            for (j = 0; j < 4; j++) {
                cube = &gCubeWipe->columns[i].cubes[j];
                cube->state = 0;
                cube->delay = gCubeWipeRowDelay[j];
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

/* The cubes fall out of the screen; 1 = done */
s32 fe_cube_wipe_uncover(void)
{
    if (gCubeWipe == NULL)
        return 1;
    if (fe_cube_wipe_step()) {
        heap_free(gCubeWipe);
        gCubeWipe = NULL;
        return 1;
    }
    return 0;
}
#endif
