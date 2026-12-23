#ifndef VOXEL_DEBUG_H
#define VOXEL_DEBUG_H

#include "types.h"

struct DebugLine {              /* 20 bytes */
    u8 x;
    u8 y;
    u8 text[18];
};

struct DebugText {
    /* 00 */ struct DebugLine *lines;
    /* 04 */ s32 palette;
    /* 08 */ u8 count;
    /* 0A */ u16 tile;
    /* 0C */ u8 off;
    /* 10 */ u8 unk10[0x14];
    /* 24 */ void *unused;       /* 0x40 bytes that nothing uses */
    /* 28 */ u8 unk28[0x34];
};

extern struct DebugText *gDebugText;

extern void debug_text_init(void);
extern void debug_print_num(s32 value, s32 x, s32 y);
extern void debug_print_hex32(u32 value, s32 x, s32 y);
extern void debug_print_hex16(u16 value, s32 x, s32 y);
extern void debug_print_hex8(u8 value, s32 x, s32 y);
extern void debug_print_str(const u8 *text, s32 x, s32 y);
extern void debug_text_draw(void);

#endif
