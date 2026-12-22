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

/* Brings the speeds to those of the current script and moves the layers. 1 = speeds reached */
s32 intro_scroll_update(void)
{
    const struct IntroScroll *scroll = gIntro->scroll;
    struct BgLayer *layer;
    s32 done = 0;
    s32 i;

    if (gIntro->speedX != scroll->speedX) {
        if (gIntro->speedX < scroll->speedX) {
            gIntro->speedX += scroll->stepX;
            if (gIntro->speedX > scroll->speedX)
                gIntro->speedX = scroll->speedX;
        } else {
            gIntro->speedX -= scroll->stepX;
            if (gIntro->speedX < scroll->speedX)
                gIntro->speedX = scroll->speedX;
        }
    }
    if (gIntro->speedY != scroll->speedY) {
        if (gIntro->speedY < scroll->speedY) {
            gIntro->speedY += scroll->stepY;
            if (gIntro->speedY > scroll->speedY)
                gIntro->speedY = scroll->speedY;
        } else {
            gIntro->speedY -= scroll->stepY;
            if (gIntro->speedY < scroll->speedY)
                gIntro->speedY = scroll->speedY;
        }
    }
    gIntro->x += gIntro->speedX;
    gIntro->y += gIntro->speedY;
    layer = gBgSystem->layers;
    for (i = 0; i < 4; i++) {
        s32 y, width, height;
        layer->x = gIntro->x * layer->speed >> 16;
        y = gIntro->y >> 8;
        width = layer->map->width * 32;
        height = layer->map->height * 32;
        while (layer->x >= width)
            layer->x -= width;
        while (layer->x < 0)
            layer->x += width;
        layer->y = y;
        while (y < 0) {
            y = height;
            y += layer->y;
            layer->y = y;
        }
        layer++;
    }
    done = 0;
    if (gIntro->speedX == scroll->speedX && gIntro->speedY == scroll->speedY)
        done = 1;
    return done;
}
