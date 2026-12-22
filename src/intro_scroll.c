/* Intro: speed of the moving background */
#include "bg.h"

struct IntroScroll {
    s32 stepX;
    s32 stepY;
    s32 speedX;
    s32 speedY;
};

struct Intro {
#ifdef VERSION_PROTO
    u8 unk0[0x68];
#else
    u8 unk0[0x1AC];
#endif
    s32 speedX;                 /* 0x1AC, prototype 0x68 */
    s32 speedY;
    s32 x;
    s32 y;
    const struct IntroScroll *scroll;
};

extern struct Intro *gIntro;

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
#ifndef VERSION_PROTO
        s32 width, height;
#endif
        layer->bgX = gIntro->x * layer->parallax >> 16;
        layer->bgY = gIntro->y >> 8;
#ifndef VERSION_PROTO
        /* back to the first copy of the picture */
        width = layer->map[0] * 32;
        height = layer->map[1] * 32;
        while (layer->bgX >= width)
            layer->bgX -= width;
        while (layer->bgX < 0)
            layer->bgX += width;
        while (layer->bgY < 0)
            layer->bgY += height;
#endif
        layer++;
    }
    done = 0;
    if (gIntro->speedX == scroll->speedX && gIntro->speedY == scroll->speedY)
        done = 1;
    return done;
}
