/* Characters, random numbers, memory helpers */
#include "types.h"

struct Rng {
    u32 state;
    u32 high;
};

extern u32 gRandSync;
extern u32 gRandSyncHigh;       /* bit 0: bit 32 of the generator */
extern u8 gHeap[0x23000];

extern s32 rand(s32 n);
extern s32 rng_below(s32 n, struct Rng *rng);
extern void mem_free(void *p);

/* a-z, and the accented small letters of the font */
s32 char_is_lower(u16 c)
{
    if ((c >= 'a' && c <= 'z') || c >= 0xDD)
        return 1;
    return 0;
}

s32 char_is_upper(u16 c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDC))
        return 1;
    return 0;
}

s32 rand_range(s32 lo, s32 hi)
{
    return lo + rand(hi - lo + 1);
}

void rand_sync_seed(u32 seed)
{
    gRandSync = seed;
    gRandSyncHigh = 0;
}

u32 rand_sync_get(void)
{
    return gRandSync;
}

void rng_seed(struct Rng *rng, u32 seed)
{
    rng->state = seed;
    rng->high = 0;
}

u32 rng_get(struct Rng *rng)
{
    return rng->state;
}

s32 rng_range(s32 lo, s32 hi, struct Rng *rng)
{
    return lo + rng_below(hi - lo + 1, rng);
}

/* Frees p if it lies in the heap or in the free part of IWRAM */
s32 mem_free_checked(void *p)
{
    if (((u8 *)p >= gHeap && (u8 *)p < gHeap + 0x23000) || ((u32)p >= 0x03000000 && (u32)p < 0x030078C8)) {
        mem_free(p);
        return 1;
    }
    return 0;
}
