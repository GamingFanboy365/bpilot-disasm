/* The 32 ghosts of Rare's own times, by course * 2 + class: recorded keys, run-length coded */
#include "types.h"

extern const u8 gRareGhost0[0x1B0];
extern const u8 gRareGhost1[0x1F0];
extern const u8 gRareGhost2[0x240];
extern const u8 gRareGhost3[0x250];
extern const u8 gRareGhost4[0x230];
extern const u8 gRareGhost5[0x280];
extern const u8 gRareGhost6[0x320];
extern const u8 gRareGhost7[0x2A0];
extern const u8 gRareGhost8[0x200];
extern const u8 gRareGhost9[0x240];
extern const u8 gRareGhost10[0x250];
extern const u8 gRareGhost11[0x290];
extern const u8 gRareGhost12[0x230];
extern const u8 gRareGhost13[0x230];
extern const u8 gRareGhost14[0x250];
extern const u8 gRareGhost15[0x300];
extern const u8 gRareGhost16[0x200];
extern const u8 gRareGhost17[0x270];
extern const u8 gRareGhost18[0x250];
extern const u8 gRareGhost19[0x220];
extern const u8 gRareGhost20[0x1C0];
extern const u8 gRareGhost21[0x250];
extern const u8 gRareGhost22[0x310];
extern const u8 gRareGhost23[0x250];
extern const u8 gRareGhost24[0x200];
extern const u8 gRareGhost25[0x260];
extern const u8 gRareGhost26[0x260];
extern const u8 gRareGhost27[0x310];
extern const u8 gRareGhost28[0x200];
extern const u8 gRareGhost29[0x280];
extern const u8 gRareGhost30[0x280];
extern const u8 gRareGhost31[0x2A0];

#define GHOST(n) \
    case n: \
        *data = gRareGhost##n; \
        *size = sizeof(gRareGhost##n); \
        break;

void rare_ghost_get(s32 index, const u8 **data, s32 *size)
{
    switch (index) {
    GHOST(0)
    GHOST(1)
    GHOST(2)
    GHOST(3)
    GHOST(4)
    GHOST(5)
    GHOST(6)
    GHOST(7)
    GHOST(8)
    GHOST(9)
    GHOST(10)
    GHOST(11)
    GHOST(12)
    GHOST(13)
    GHOST(14)
    GHOST(15)
    GHOST(16)
    GHOST(17)
    GHOST(18)
    GHOST(19)
    GHOST(20)
    GHOST(21)
    GHOST(22)
    GHOST(23)
    GHOST(24)
    GHOST(25)
    GHOST(26)
    GHOST(27)
    GHOST(28)
    GHOST(29)
    GHOST(30)
    GHOST(31)
    }
}
