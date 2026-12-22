/* Intro: a racer that flies past; the box of a speech */
#include "frontend.h"

struct Bounce {
    s16 offset;
    s16 amplitude;
    u16 angle;
    u16 speed;
};

struct IntroFlight {
    s32 res;                    /* -1: any of the nine racers */
    s32 layer;
    s32 scale;
    s32 x;
    s32 y;
    s32 speed;
    s32 endX;
};

struct IntroFlyer {
    s32 active;
    struct IntroSprite *sprite;
    s32 x;                      /* 8.8 */
    s32 y;
    struct Bounce bounce;
    const struct IntroFlight *flight;
};

struct IntroSprite {
    u8 unk0[0x12];
    s16 frame;                  /* 8.8 */
};

extern struct IntroSprite *spr_create_ptr(s16 res);
extern s32 spr_res_frame_count(s32 res, s32 anim);
extern void spr_set_layer_p(struct IntroSprite *spr, s32 layer, s32 priority);
extern void spr_set_scale_p(struct IntroSprite *spr, s32 sx, s32 sy, s32 angle);
extern void bounce_init(struct Bounce *b, s32 amplitude, s32 speed);

void intro_flyer_spawn(struct IntroFlyer *flyer, const struct IntroFlight *flight)
{
    s32 res = flight->res;
    struct IntroSprite *spr;

    if (res == -1) {
        res = rand(9);
        switch (res) {
        case 0:
            res = 0;
            break;
        case 1:
            res = 1;
            break;
        case 2:
            res = 2;
            break;
        case 3:
            res = 3;
            break;
        case 4:
            res = 4;
            break;
        case 5:
            res = 5;
            break;
        case 6:
            res = 6;
            break;
        case 7:
            res = 7;
            break;
        case 8:
            res = 8;
            break;
        }
    }
    spr = flyer->sprite = spr_create_ptr(res);
    spr->frame = rand(spr_res_frame_count(res, 0) << 8);
    spr_set_layer_p(flyer->sprite, flight->layer, 0);
    spr_set_scale_p(flyer->sprite, flight->scale, flight->scale, 0);
    flyer->x = flight->x << 8;
    flyer->y = flight->y << 8;
    flyer->flight = flight;
    bounce_init(&flyer->bounce, 0x300, 0x600);
    flyer->bounce.angle = rand(0xFFFF);
    flyer->active = 1;
}
