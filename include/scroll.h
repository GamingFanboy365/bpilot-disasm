#ifndef SCROLL_H
#define SCROLL_H

#include "types.h"

/* Positions are pixels * 256 */
struct Scroll {
    u32 type;
    s32 mode;
    s32 moveMode;           /* 2 = move smoothly to the target, 0 and 1 = jump */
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
