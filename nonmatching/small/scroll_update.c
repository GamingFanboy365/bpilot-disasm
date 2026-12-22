/* The scrolling of the menus and the layers that follow it. Only registers differ: the ROM has goalX, goalY and middle
 * in r0, r4 and r5; here middle is given its register first and gets r0, and the other two and the scratch registers
 * move by one. */
#include "scroll.h"
struct ParallaxLayer {
    u8 unk0[0x2A];
    u16 flags;
    u8 unk2C[4];
    u16 ratio;                  /* of the speed of the screen, 0x100 = 1 */
    s32 offsetX;                /* pixels */
    s32 offsetY;
    s32 driftX;                 /* pixels * 256 */
    s32 driftY;
    s32 x;                      /* pixels */
    s32 y;
    s32 shownX;
    s32 shownY;
};
struct Parallax {
    u8 unk0[0xC];
    s32 width;                  /* pixels */
    s32 height;
    s8 mainLayer;               /* its position counts as that of the screen, -1 none */
    struct ParallaxLayer layers[4];
    s32 screenX;
    s32 screenY;
};
extern struct Parallax *gBgSystem;

#define CLAMP_SPEED(v, min, max) \
    if (v < 0) { \
        if (v > -min) \
            v = -min; \
        if (v < -max) \
            v = -max; \
    } else { \
        if (v < min) \
            v = min; \
        if (v > max) \
            v = max; \
    }
#define ACCELERATE(speed, v, step) \
    if (v < 0) { \
        if (speed - step < v) \
            speed = v; \
        else \
            speed -= step; \
    } else { \
        if (speed + step > v) \
            speed = v; \
        else \
            speed += step; \
    }
#define STOP(speed, pos, screen, size) \
    if (speed < 0) { \
        if (pos < 0) \
            speed = 0; \
    } else { \
        if ((pos >> 8) + screen > size) \
            speed = 0; \
    }

void scroll_update(void)
{
    s32 goalX, goalY;
    s32 middle;
    s32 i;

    gScroll.lastX = gScroll.x;
    gScroll.lastY = gScroll.y;
    switch (gScroll.type) {
    case 0:
        goalX = gScroll.targetX;
        break;
    case 2:
    case 3:
        if (gScroll.mode != 5 && gScroll.mode != 7) {
            gScroll.targetX = gScroll.followed[0];
            gScroll.targetY = gScroll.followed[2];
        }
        break;
    case 4:
        goalY = gScroll.targetY;
        break;
    }
    if (gScroll.type == 3)
        middle = 98;
    else
        middle = 80;
    goalX = gScroll.targetX >> 8;
    goalY = gScroll.targetY >> 8;
    switch (gScroll.type) {
    case 0:
        break;
    case 1:
    case 2:
    case 3: {
        s32 maxX = 0x580;
        s32 maxY = 0x600;
        s32 left, top, offX, offY;
        s32 dx, dy, vx, vy, nx, ny, ex, ey;

        if (gScroll.mode == 7)
            middle = 80;
        offX = gScroll.offsetX;
        offY = gScroll.offsetY;
        left = goalX - 120;
        goalX = (left + offX) << 8;
        top = goalY - middle;
        goalY = (top + offY) << 8;
        if ((goalX >> 8) + 240 >= gBgSystem->width)
            goalX = (gBgSystem->width - 240) << 8;
        if ((goalY >> 8) + 160 >= gBgSystem->height)
            goalY = (gBgSystem->height - 160) << 8;
        if (goalX < 0)
            goalX = 0;
        if (goalY < 0)
            goalY = 0;
        if (gScroll.moveMode == 1) {
            gScroll.x = goalX;
            gScroll.y = goalY;
            gScroll.lastX = goalX;
            gScroll.lastY = goalY;
            gScroll.speedX = 0;
            gScroll.speedY = 0;
        }
        gScroll.goalX = goalX;
        gScroll.goalY = goalY;
        dx = (goalX - gScroll.x) >> 8;
        dy = (goalY - gScroll.y) >> 8;
        vx = dx << 5;
        vy = dy << 5;
        CLAMP_SPEED(vx, 20, maxX)
        CLAMP_SPEED(vy, 20, maxY)
        ACCELERATE(gScroll.speedX, vx, 0x40)
        ACCELERATE(gScroll.speedY, vy, 0x40)
        STOP(gScroll.speedX, gScroll.x, 240, gBgSystem->width)
        STOP(gScroll.speedY, gScroll.y, 160, gBgSystem->height)
        if (gScroll.mode == 6) {
            gScroll.speedX = 0;
            gScroll.speedY = 0;
        } else if (gScroll.moveMode == 2) {
            nx = gScroll.x + gScroll.speedX;
            ny = gScroll.y + gScroll.speedY;
            ex = (goalX - nx) ^ dx;
            ey = ((goalY - ny) >> 8) ^ dy;
            if (ex < 0)
                gScroll.x = goalX;
            else
                gScroll.x = nx;
            if (ey < 0)
                gScroll.y = goalY;
            else
                gScroll.y = ny;
        } else {
            gScroll.x = goalX;
            gScroll.y = goalY;
        }
        break;
    }
    case 4: {
        s32 zero = 0;
        s32 dx, dy, vx, vy, ex, ey;

        goalX = (goalX - 120) << 8;
        goalY = (goalY - middle) << 8;
        if (gScroll.moveMode == 1) {
            gScroll.x = goalX;
            gScroll.y = goalY;
            gScroll.speedX = zero;
            gScroll.speedY = zero;
        }
        dx = (goalX - gScroll.x) >> 8;
        dy = (goalY - gScroll.y) >> 8;
        vx = dx << 4;
        vy = dy << 4;
        CLAMP_SPEED(vx, 16, 0x400)
        CLAMP_SPEED(vy, 16, 0x400)
        ACCELERATE(gScroll.speedX, vx, 0x10)
        ACCELERATE(gScroll.speedY, vy, 0x10)
        STOP(gScroll.speedX, gScroll.x, 240, gBgSystem->width)
        STOP(gScroll.speedY, gScroll.y, 160, gBgSystem->height)
        gScroll.x += gScroll.speedX;
        gScroll.y += gScroll.speedY;
        ex = (goalX - gScroll.x) ^ dx;
        ey = ((goalY - gScroll.y) >> 8) ^ dy;
        if (ex < 0)
            gScroll.x = goalX;
        if (ey < 0)
            gScroll.y = goalY;
        break;
    }
    }
    if ((gScroll.x >> 8) + 240 >= gBgSystem->width)
        gScroll.x = (gBgSystem->width - 240) << 8;
    if ((gScroll.y >> 8) + 160 >= gBgSystem->height)
        gScroll.y = (gBgSystem->height - 160) << 8;
    if (gScroll.x < 0)
        gScroll.x = 0;
    if (gScroll.y < 0)
        gScroll.y = 0;
    for (i = 0; i < 4; i++) {
        struct ParallaxLayer *layer = &gBgSystem->layers[i];

        if (!(layer->flags & 0x200)) {
            layer->x = gScroll.x * layer->ratio >> 16;
            layer->y = gScroll.y * layer->ratio >> 16;
            layer->x += layer->offsetX + (layer->driftX >> 8);
            layer->y += layer->offsetY + (layer->driftY >> 8);
            if (gScroll.moveMode == 1) {
                layer->shownX = layer->x + 0x100;
                layer->shownY = layer->y;
                layer->flags |= 0x20;
            }
        }
    }
    if (gBgSystem->mainLayer == -1) {
        gBgSystem->screenX = 0;
        gBgSystem->screenY = 0;
    } else {
        gBgSystem->screenX = gBgSystem->layers[gBgSystem->mainLayer].x;
        gBgSystem->screenY = gBgSystem->layers[gBgSystem->mainLayer].y;
    }
}
