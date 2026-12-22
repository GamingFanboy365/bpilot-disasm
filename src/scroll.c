/* BG scrolling of the front end engine */
#include "scroll.h"

extern s32 div(s32 denom, s32 num);
extern u32 vec2_length_approx(s32 x, s32 y);

void scroll_set_target(s32 x, s32 y)
{
    gScroll.targetX = x;
    gScroll.targetY = y;
}

void scroll_set_target_ptr(s32 *obj)
{
    gScroll.followed = obj;
}

void scroll_set_mode(s32 mode)
{
    gScroll.mode = mode;
}

void scroll_set_move_mode(s32 mode)
{
    gScroll.moveMode = mode;
}

/* Jumps to the target, then follows it smoothly */
void scroll_start(u32 type)
{
    gScroll.moveMode = 1;
    gScroll.type = type;
    scroll_update();
    gScroll.moveMode = 2;
}

void scroll_set_type_smooth(u32 type)
{
    gScroll.type = type;
    gScroll.moveMode = 2;
}

void scroll_set_type(u32 type)
{
    gScroll.type = type;
}

void scroll_set_offset(s32 x, s32 y)
{
    gScroll.offsetX = x;
    gScroll.offsetY = y;
}

s32 scroll_zero_offset(s32 a, s32 b, s32 *x, s32 *y)
{
    *x = 0;
    *y = 0;
    return 0;
}

/* max at the middle of the screen, falling to 0 at a distance of range pixels */
s32 scroll_distance_falloff(s32 x, s32 y, s32 max, s32 range)
{
    s32 dist, value;
    s32 dx = gScroll.x - x + (120 << 8);
    s32 dy = gScroll.y - y + (80 << 8);

    dist = vec2_length_approx(dx >> 8, dy >> 8);
    if (dist > range)
        dist = range;
    value = range - dist;
    value *= max;
    value = range ? div(range, value) : 0;
    return value;
}
