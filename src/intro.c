/* Intro: the racers that fly past and the moving background */
#include "types.h"

/* Up and down on a sine */
struct Bounce {
    s16 offset;
    s16 amplitude;              /* 8.8 */
    u16 angle;
    u16 speed;
};

struct IntroFlight {
    u8 unk0[0x14];
    s32 speed;
    s32 endX;
};

struct IntroFlyer {
    s32 active;
    struct Sprite *sprite;
    s32 x;                      /* 8.8 */
    s32 y;
    struct Bounce bounce;
    const struct IntroFlight *flight;
};

struct IntroScroll {
    s32 stepX;
    s32 stepY;
    s32 speedX;
    s32 speedY;
};

struct IntroObjects {
    u8 unk0[0x2C];
    struct IntroFlyer flyers[9];
};

struct Intro {
    u8 unk0[0x70];
    struct IntroObjects objects;        /* 0x70 */
    u8 unk198[0x1AC - 0x198];
    s32 speedX;                 /* 0x1AC */
    s32 speedY;
    s32 x;
    s32 y;
    const struct IntroScroll *scroll;   /* 0x1BC */
    u8 unk1C0[0x1D4 - 0x1C0];
};

struct BgMap {
    u16 width;                  /* in blocks of 32 pixels */
    u16 height;
};

struct BgLayer {
    u8 unk0[4];
    const struct BgMap *map;
    u8 unk8[0x28];
    u16 speed;                  /* 0x30 */
    u8 unk32[0x12];
    s32 x;                      /* 0x44 */
    s32 y;
    u8 unk4C[8];
};

struct BgSystem {
    u8 unk0[0x18];
    struct BgLayer layers[4];
};

extern struct Intro *gIntro;
extern struct BgSystem *gBgSystem;

extern s32 sin_lerp(u16 angle);
extern s32 spr_index(struct Sprite *sprite);
extern void spr_anim_pingpong(s32 sprite, s32 speed);
extern void spr_set_pos_flags_p(struct Sprite *sprite, s32 x, s32 y, s32 flip);

void intro_reset(void)
{
    gIntro = NULL;
}

void bounce_init(struct Bounce *b, s32 amplitude, s32 speed)
{
    b->offset = 0;
    b->angle = 0;
    b->amplitude = amplitude;
    b->speed = speed;
}

void bounce_update(struct Bounce *b, s32 *y)
{
    *y -= b->offset;
    b->angle += b->speed;
    b->offset = sin_lerp(b->angle) * b->amplitude >> 8;
    *y += b->offset;
}

/* 1 while no racer is on the screen */
s32 intro_flyer_find_free(void)
{
    struct IntroObjects *o = &gIntro->objects;
    s32 free = 0;

    if (!o->flyers[0].active && !o->flyers[1].active && !o->flyers[2].active
        && !o->flyers[3].active && !o->flyers[4].active && !o->flyers[5].active
        && !o->flyers[6].active && !o->flyers[7].active && !o->flyers[8].active)
        free = 1;
    return free;
}

void intro_flyer_update(struct IntroFlyer *flyer)
{
    if (flyer->active) {
        bounce_update(&flyer->bounce, &flyer->y);
        spr_anim_pingpong(spr_index(flyer->sprite), 0x30);
        flyer->x += flyer->flight->speed;
        if (flyer->flight->speed > 0) {
            if (flyer->x >> 8 >= flyer->flight->endX)
                flyer->active = 0;
            spr_set_pos_flags_p(flyer->sprite, flyer->x >> 8, flyer->y >> 8, 1);
        } else {
            if (flyer->x >> 8 <= flyer->flight->endX)
                flyer->active = 0;
            spr_set_pos_flags_p(flyer->sprite, flyer->x >> 8, flyer->y >> 8, 0);
        }
    }
}
