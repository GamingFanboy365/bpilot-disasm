/* Random numbers: the generator is rng_core, ARM code in the RAM */
#include "types.h"

struct Rng {
    u32 state;
    u32 high;                   /* bit 0 is bit 32 of the state; the bits above are older ones and unused */
};

extern u32 gRandSync;
extern u32 gRandSyncHigh;

extern u32 rng_core_veneer(u32 state, u32 *carry);

u32 rand_sync_next(void)
{
    return gRandSync = rng_core_veneer(gRandSync, &gRandSyncHigh);
}

u32 rng_next(struct Rng *rng)
{
    return rng->state = rng_core_veneer(rng->state, &rng->high);
}
