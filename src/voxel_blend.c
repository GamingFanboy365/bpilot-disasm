/* Blending registers */
#ifdef VERSION_VOXEL
#include "gba.h"

void blend_set_eva(s32 eva);
void blend_set_evb(s32 evb);

/* 0 off, 1 alpha, 2 to white, 3 to black */
void blend_set_mode(u32 mode)
{
    REG_BLDCNT &= ~0xC0;
    switch (mode) {
    case 0:
        return;
    case 1:
        REG_BLDCNT |= 0x40;
        break;
    case 2:
        REG_BLDCNT |= 0x80;
        break;
    case 3:
        REG_BLDCNT |= 0xC0;
        break;
    }
}

/* Layers in the mask: bit 0 sprites, 1-4 BG0-BG3, 5 backdrop */
void blend_set_first(u32 layers, s32 eva)
{
    REG_BLDCNT &= ~0x3F;
    REG_BLDALPHA &= ~0x1F;
    REG_BLDALPHA |= eva;
    if (layers & 1)
        REG_BLDCNT |= 0x10;
    if (layers & (1 << 1))
        REG_BLDCNT |= 1;
    if (layers & (1 << 2))
        REG_BLDCNT |= 2;
    if (layers & (1 << 3))
        REG_BLDCNT |= 4;
    if (layers & (1 << 4))
        REG_BLDCNT |= 8;
    if (layers & (1 << 5))
        REG_BLDCNT |= 0x20;
}

void blend_set_second(u32 layers, s32 evb)
{
    REG_BLDCNT &= ~0x3F00;
    REG_BLDALPHA &= ~0x1F00;
    REG_BLDALPHA |= evb << 8;
    if (layers & 1)
        REG_BLDCNT |= 0x1000;
    if (layers & (1 << 1))
        REG_BLDCNT |= 0x100;
    if (layers & (1 << 2))
        REG_BLDCNT |= 0x200;
    if (layers & (1 << 3))
        REG_BLDCNT |= 0x400;
    if (layers & (1 << 4))
        REG_BLDCNT |= 0x800;
    if (layers & (1 << 5))
        REG_BLDCNT |= 0x2000;
}

/* t: 0 to 0x100 */
void blend_lerp(s32 eva0, s32 evb0, s32 eva1, s32 evb1, s32 t)
{
    s32 a = (eva1 - eva0) << 16;
    s32 b = (evb1 - evb0) << 16;

    a >>= 8;
    b >>= 8;
    a *= t;
    b *= t;
    a >>= 16;
    b >>= 16;
    blend_set_eva(eva0 + a);
    blend_set_evb(evb0 + b);
}

extern s32 (*gIsqrtFunc)(s32 square);
extern s32 div(s32 divisor, s32 dividend);

/* Distance of a point from a line through another point */
static inline s32 square_sum(s32 x, s32 y)
{
    return x * x + y * y;
}

static inline s32 sq(s32 x)
{
    return x * x;
}

static inline s32 vec_length(s32 x, s32 y)
{
    return gIsqrtFunc(abs((x * x + y * y) << 8));
}

s32 point_line_distance(s32 x, s32 y, s32 lineX, s32 lineY, s32 dirX, s32 dirY)
{
    s32 square = dirY * dirY + dirX * dirX;
    s32 scale;
    s32 nx;
    s32 ny;

    scale = div(gIsqrtFunc(abs(square << 8)), 0x1000000);
    nx = dirX * scale >> 8;
    ny = dirY * scale >> 8;
    return (-(ny * x) + nx * y + ny * lineX - nx * lineY) >> 12;
}
#endif
