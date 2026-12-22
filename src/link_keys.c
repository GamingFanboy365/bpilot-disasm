/* Link cable: the keys of all players, and the exchange of data between them */
#include "types.h"

/* struct LinkKeys, with the halfwords of its unk6 */
struct Keys {
    /* 00 */ vu16 held;
    /* 02 */ vu16 pressed;
    /* 04 */ u8 noReset;
    /* 05 */ u8 noLinkReset;
    /* 06 */ vu16 unk6[10];
    /* 1A */ u16 unk1A;
    /* 1C */ u16 unk1C;
};

extern struct Keys gKeysHeld;

void link_keys_clear(void)
{
    s32 i;

    gKeysHeld.noLinkReset = 0;
    for (i = 0; i < 10; i++)
        gKeysHeld.unk6[i] = 0xFFFF;
    gKeysHeld.unk1A = 0;
    gKeysHeld.unk1C = 0;
}

struct LinkXfer {
    s32 size;
    s32 pos;                    /* -1: the name is compared first */
    u8 *src;
    u8 *dst[4];
    u8 name[12];
};

extern void strcpy_w(u8 *dst, s32 a, const u8 *src, s32 b);

void link_xfer_init(struct LinkXfer *xfer, s32 size, void *src, void *dst0, void *dst1, void *dst2, void *dst3, const void *name)
{
    xfer->size = size;
    xfer->src = src;
    xfer->pos = -1;
    xfer->dst[0] = dst0;
    xfer->dst[1] = dst1;
    xfer->dst[2] = dst2;
    xfer->dst[3] = dst3;
    strcpy_w(xfer->name, 0, name, 0);
}
