/* Blending registers */
#include "gba.h"

void blend_set_eva(s32 eva);
void blend_set_evb(s32 evb);

void blend_regs_clear(void)
{
    REG_BLDCNT = 0;
    REG_BLDALPHA = 0;
    REG_BLDY = 0;
}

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
    case 3:
        REG_BLDCNT |= 0xC0;
        break;
    case 2:
        REG_BLDCNT |= 0x80;
        break;
    }
}

/* Layers in the mask: bit 0 sprites, 1-4 BG0-BG3, 5 backdrop */
void blend_set_first(u32 layers, s32 eva)
{
    REG_BLDCNT &= ~0x3F;
    REG_BLDALPHA &= ~0x1F;
    REG_BLDALPHA |= eva;
    if (layers % 2)
        REG_BLDCNT |= 0x10;
    if ((layers >> 1) % 2)
        REG_BLDCNT |= 1;
    if ((layers >> 2) % 2)
        REG_BLDCNT |= 2;
    if ((layers >> 3) % 2)
        REG_BLDCNT |= 4;
    if ((layers >> 4) % 2)
        REG_BLDCNT |= 8;
    if ((layers >> 5) % 2)
        REG_BLDCNT |= 0x20;
}

void blend_set_eva(s32 eva)
{
    REG_BLDALPHA &= ~0x1F;
    REG_BLDALPHA |= eva;
}

void blend_set_second(u32 layers, s32 evb)
{
    REG_BLDCNT &= ~0x3F00;
    REG_BLDALPHA &= ~0x1F00;
    REG_BLDALPHA |= evb << 8;
    if (layers % 2)
        REG_BLDCNT |= 0x1000;
    if ((layers >> 1) % 2)
        REG_BLDCNT |= 0x100;
    if ((layers >> 2) % 2)
        REG_BLDCNT |= 0x200;
    if ((layers >> 3) % 2)
        REG_BLDCNT |= 0x400;
    if ((layers >> 4) % 2)
        REG_BLDCNT |= 0x800;
    if ((layers >> 5) % 2)
        REG_BLDCNT |= 0x2000;
}

void blend_set_evb(s32 evb)
{
    REG_BLDALPHA &= ~0x1F00;
    REG_BLDALPHA |= evb << 8;
}

void blend_set_evy(s32 evy)
{
    REG_BLDY &= ~0x1F;
    REG_BLDY |= evy;
}

/* t: 0 to 0x100 */
void blend_lerp(s32 eva0, s32 evb0, s32 eva1, s32 evb1, s32 t)
{
    s32 a = eva1 - eva0;
    s32 b = evb1 - evb0;

    a <<= 16;
    b <<= 16;
    a >>= 8;
    b >>= 8;
    a *= t;
    b *= t;
    a >>= 16;
    b >>= 16;
    blend_set_eva(eva0 + a);
    blend_set_evb(evb0 + b);
}
