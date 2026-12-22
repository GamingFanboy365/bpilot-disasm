/* Intro: speed of the moving background. The other builds have a longer version, a draft in nonmatching/small */
#include "types.h"

#ifdef VERSION_PROTO

struct IntroScroll {
    s32 stepX;
    s32 stepY;
    s32 speedX;
    s32 speedY;
};

struct Intro {
    u8 unk0[0x68];
    s32 speedX;                 /* 0x68 */
    s32 speedY;
    s32 x;
    s32 y;
    const struct IntroScroll *scroll;   /* 0x78 */
};

struct BgLayer {
    u8 unk0[0x30];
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
        layer->x = gIntro->x * layer->speed >> 16;
        layer->y = gIntro->y >> 8;
        layer++;
    }
    done = 0;
    if (gIntro->speedX == scroll->speedX && gIntro->speedY == scroll->speedY)
        done = 1;
    return done;
}

#endif
