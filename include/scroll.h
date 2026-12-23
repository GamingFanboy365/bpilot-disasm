#ifndef SCROLL_H
#define SCROLL_H

#include "types.h"

/* Scroll.moveMode. A type of its own: with s32 the compiler loads it later in scroll_update */
enum ScrollMove {
    SCROLL_JUMP,
    SCROLL_START,           /* jump, and take the speed and the last position back */
    SCROLL_SMOOTH
};

/* Positions are pixels * 256 */
struct Scroll {
    u32 type;
    s32 mode;
    enum ScrollMove moveMode;
    s32 *followed;          /* x at +0, y at +8 */
    s32 x;
    s32 y;
    s32 lastX;
    s32 lastY;
    s32 speedX;
    s32 speedY;
    s32 targetX;
    s32 targetY;
    s32 goalX;
    s32 goalY;
    s32 offsetX;
    s32 offsetY;
};

extern struct Scroll gScroll;

extern void scroll_update(void);

#endif
