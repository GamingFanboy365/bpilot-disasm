/* Paths of the computer racers */
#include "racer.h"
#include "gba.h"

s32 ai_choose_next_node(struct Object *obj, struct AiRacer *ai, s32 index)
{
    const struct AiPathNode *node = &gAiPathNodes[index];
    s32 first = node->firstLink;
    s32 count = node->linkCount;
    s32 next = gAiPathLinks[first].node;
    s32 total, scale, pick, i;

    if (count > 1) {
        total = 0;
        for (i = 0; i < count; i++)
            total += gAiPathLinks[first + i].weight;
        scale = sdiv(0x10000, total);
        pick = rng_b_u16();
        total = 0;
        for (i = 0; i < count; i++) {
            total += scale * gAiPathLinks[first + i].weight;
            if (pick < total) {
                next = gAiPathLinks[first + i].node;
                i = count;
            }
        }
    }
    return next;
}

s32 ai_pick_gate_fraction(struct Object *obj, struct AiRacer *ai, const struct AiPathNode *node)
{
    s32 spread = ai->spread;
    s32 hi = node->fraction;
    s32 lo, pick;

    spread >>= 1;
    lo = hi - ((hi * spread) >> 15);
    hi += (spread * (0x10000 - hi)) >> 15;
    pick = rng_b_u16() & 0x7FFF;
    return ((pick * (hi - lo)) >> 15) + lo;
}

s32 ai_pick_gate_height(struct Object *obj, struct AiRacer *ai, const struct AiPathNode *node)
{
    s32 spread, pick;

    if (node->fixedHeight)
        return node->y << 8;
    spread = ai->spread;
    pick = (spread * (s16)rng_b_u16()) >> 16;
    if (pick > 0)
        return ai->cruiseY + ((pick * (ai->maxY - ai->cruiseY)) >> 15);
    if (pick < 0)
        return ai->cruiseY + ((pick * (ai->cruiseY - ai->minY)) >> 15);
    return ai->cruiseY;
}

void aiPlayerInit(void)
{
    const u16 *path;
    u16 zero;

    if (gGameSetup.mode == 6)
        return;
    if (gGameSetup.variant == 1)
        path = gLevelHeaders[gGameSetup.level].aiPaths[1];
    else
        path = gLevelHeaders[gGameSetup.level].aiPaths[0];
    gAiPathHeader = path[0];
    gAiPathCount = path[1];
    path += 2;
    gAiPathNodes = (const struct AiPathNode *)path;
    gAiPathLinks = (const struct AiPathLink *)((const struct AiPathNode *)path + gAiPathCount);
    zero = 0;
    CpuSet(&zero, gAiRacers, CPU_FILL | sizeof(gAiRacers) / 2);
}
