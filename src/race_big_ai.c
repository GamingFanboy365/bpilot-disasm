/* The computer racers: the start, and taking over a racer that a player flew */
#include "racer.h"

u32 rng_b_u16(void);
const struct CharInfo *char_info(s32 character);

struct Position {
    s32 x;
    s32 y;
    s32 z;
};
#define PREV(obj) ((struct Position *)&(obj)->prevX)

#define GATE_X(node, f) (((node)->gateX << 8) + (((node)->gateDX * (f)) >> 8))
#define GATE_Z(node, f) (((node)->gateZ << 8) + (((node)->gateDZ * (f)) >> 8))

/* Clears the fields from 0x78, returns the value of the one at 0x80 */
static inline s32 ai_reset_from_78(struct AiRacer *ai)
{
    ai->itemNow = 0;
    ai->itemEnter = -1;
    ai->itemLeave = -1;
    ai->turboNow = 0;
    ai->turboEnter = -1;
    return -1;
}

void init_comp_player(struct Object *obj)
{
    struct AiRacer *ai;
    const struct CharInfo *character;
    const struct CompSpeed *speed;
    const struct AiPathNode *node0, *node1, *node2, *node3;
    s32 f0, f1, f2, f3, index, row, top, class;
#ifdef VERSION_PROTO
    s32 high, low;
#endif
    s16 heading;

    if (gAiPathCount == 0) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    ai = &gAiRacers[RACER_INFO(obj)->index];
    character = racer_init_character(obj);
    ai->throttleCurve = character->throttleCurve;
    ai->brakeCurve = character->brakeCurve;
    speed = NULL;
    switch (gGameSetup.mode) {
    case 0:
    case 2:
    case 4:
        row = -1;
        if (gRaceParams.mode == 1 || gRaceParams.mode == 5) {
            class = gGameSetup.raceKind;
            if ((u32)class <= 3)
                row = class;
        } else if (gRaceParams.mode == 3) {
            if (gGameSetup.variant == 1)
                row = 5;
            else
                row = 4;
        }
        speed = &gCompSpeedByClass[row];
        break;
    }
#ifdef VERSION_PROTO
    /* (one scratch register differs from the ROM) */
    ai->spread = gGameSetup.spread[gGameSetup.character[RACER_INFO(obj)->index]];
    if (ai->spread != 0) {
        ai->spread += (rng_b_u16() * (speed->spreadRandom << 1) >> 16) - speed->spreadRandom;
        ai->spread = ai->spread * speed->spreadFactor >> 8;
        if (ai->spread < 0)
            ai->spread = 0;
        else if (ai->spread > 0x10000)
            ai->spread = 0x10000;
    }
    high = (character->topSpeed * speed->factor) >> 16;
    low = (character->topSpeed * speed->slowFactor) >> 16;
    ai->topSpeed = top = high - ((high - low) * ai->spread >> 16);
#else
    ai->spread = 0;
    top = (character->topSpeed * speed->factor) >> 16;
    ai->topSpeed = top;
#endif
    ai->speedScale = sdiv(0x10000000, top);
    ai->cruiseSpeed = character->cruiseSpeed;
    ai->hitSpeed = character->hitSpeed;
    ai->speed = sdiv(0x2BC0000, top);
    ai->maxY = character->maxY;
    ai->minY = character->minY;
    ai->cruiseY = character->minY + ((character->maxY - character->minY) >> 1);
    heading = RACER_INFO(obj)->heading;
    ai->heading = heading;
    ai->shownHeading = heading;
    ai->state = 0;
    index = gAiPathHeader;
    node0 = &gAiPathNodes[index];
    f0 = ai_pick_gate_fraction(obj, ai, node0);
    index = ai_choose_next_node(obj, ai, index);
    node1 = &gAiPathNodes[index];
    f1 = ai_pick_gate_fraction(obj, ai, node1);
    index = ai_choose_next_node(obj, ai, index);
    node2 = &gAiPathNodes[index];
    f2 = ai_pick_gate_fraction(obj, ai, node2);
    index = ai_choose_next_node(obj, ai, index);
    node3 = &gAiPathNodes[index];
    f3 = ai_pick_gate_fraction(obj, ai, node3);
    ai->gateX[0] = GATE_X(node0, f0);
    ai->gateX[1] = GATE_X(node1, f1);
    ai->gateX[2] = GATE_X(node2, f2);
    ai->gateX[3] = GATE_X(node3, f3);
    ai->gateY[0] = ai_pick_gate_height(obj, ai, node0);
    ai->gateY[1] = ai_pick_gate_height(obj, ai, node1);
    ai->gateY[2] = ai_pick_gate_height(obj, ai, node2);
    ai->gateY[3] = ai_pick_gate_height(obj, ai, node3);
    ai->gateZ[0] = GATE_Z(node0, f0);
    ai->gateZ[1] = GATE_Z(node1, f1);
    ai->gateZ[2] = GATE_Z(node2, f2);
    ai->gateZ[3] = GATE_Z(node3, f3);
    ai->firstGate = 0;
    ai->node = index;
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    obj->speedX = 0;
    obj->speedY = 0;
    obj->speedZ = 0;
    obj->yaw = 0;
    obj->pitch = ai->heading;
    obj->roll = 0;
    ai->engineState = 0;
    ai->engineSample = character->engineSample;
    ai->maxVolume = character->maxVolume;
    RACER_INFO(obj)->engineSfx = -1;
    RACER_INFO(obj)->item = 0;
    ai->yellowAhead = 0;
    ai->yellowNow = 0;
    ai->yellowEnter = -1;
    ai->yellowLeave = -1;
    ai->redAhead = 0;
    ai->redNow = 0;
    ai->redEnter = -1;
    ai->redLeave = -1;
    ai->turboAhead = 0;
    ai->turboLeave = ai_reset_from_78(ai);
}

void racer_ai_drive(struct Object *obj)
{
    struct AiRacer *ai = &gAiRacers[RACER_INFO(obj)->index];
    const struct CharInfo *character = char_info(gGameSetup.character[RACER_INFO(obj)->index]);
    const struct AiPathNode *node, *node1, *node2, *node3;
    struct RacerInfo *info;
    s32 f0, f1, f2, f3, index, done, distance, nx, nz, d;
    s16 heading;

    info = RACER_INFO(obj);
    ai->heading = heading = info->heading;
    ai->shownHeading = heading;
    ai->state = 2;
    ai->bank = obj->roll;
    ai->nose = obj->yaw;
    ai->speed = info->relativeSpeed;
    ai->sideSpeed = obj->sideSpeed;
    ai->verticalSpeed = obj->verticalSpeed;
    obj->class = CLASS_COMPUTER;
    ai->topSpeed = character->topSpeed;
    ai->speedScale = sdiv(0x10000000, character->topSpeed);
    ai->throttleCurve = character->throttleCurve;
    ai->brakeCurve = character->brakeCurve;
    ai->cruiseSpeed = character->cruiseSpeed;
    info->flags |= RACER_TAKEN_OVER;
    ai->spread = rng_b_u16();
    ai->maxY = character->maxY;
    ai->minY = character->minY;
    ai->cruiseY = character->minY + ((character->maxY - character->minY) >> 1);
    /* the node whose line the racer has just passed */
    done = 0;
    index = gAiPathHeader;
    while (!done) {
        node = &gAiPathNodes[index];
        nx = node->normalX;
        nz = node->normalZ;
        d = node->distance;
        distance = (obj->x * nx >> 8) + (obj->z * nz >> 8) + d;
        if (distance >= 0) {
            index = ai_choose_next_node(obj, ai, index);
            node = &gAiPathNodes[index];
            nx = node->normalX;
            nz = node->normalZ;
            d = node->distance;
            distance = (obj->x * nx >> 8) + (obj->z * nz >> 8) + d;
            if (distance <= 0)
                done = 1;
        } else {
            index = ai_choose_next_node(obj, ai, index);
            if (index == gAiPathHeader)
                done = 1;
        }
    }
    index = ai_choose_next_node(obj, ai, index);
    node = &gAiPathNodes[index];
    f0 = ai_pick_gate_fraction(obj, ai, node);
    index = ai_choose_next_node(obj, ai, index);
    node1 = &gAiPathNodes[index];
    f1 = ai_pick_gate_fraction(obj, ai, node1);
    index = ai_choose_next_node(obj, ai, index);
    node2 = &gAiPathNodes[index];
    f2 = ai_pick_gate_fraction(obj, ai, node2);
    index = ai_choose_next_node(obj, ai, index);
    node3 = &gAiPathNodes[index];
    f3 = ai_pick_gate_fraction(obj, ai, node3);
    ai->gateX[0] = GATE_X(node, f0);
    ai->gateX[1] = GATE_X(node1, f1);
    ai->gateX[2] = GATE_X(node2, f2);
    ai->gateX[3] = GATE_X(node3, f3);
    ai->gateY[0] = ai_pick_gate_height(obj, ai, node);
    ai->gateY[1] = ai_pick_gate_height(obj, ai, node1);
    ai->gateY[2] = ai_pick_gate_height(obj, ai, node2);
    ai->gateY[3] = ai_pick_gate_height(obj, ai, node3);
    ai->gateZ[0] = GATE_Z(node, f0);
    ai->gateZ[1] = GATE_Z(node1, f1);
    ai->gateZ[2] = GATE_Z(node2, f2);
    ai->gateZ[3] = GATE_Z(node3, f3);
    ai->firstGate = 0;
    ai->node = index;
    RACER_INFO(obj)->flags &= ~RACER_CAUGHT;
    ai->engineState = 1;
    ai->engineSample = character->engineSample;
    ai->maxVolume = character->maxVolume;
    ai->yellowAhead = 0;
    ai->yellowNow = 0;
    ai->yellowEnter = -1;
    ai->yellowLeave = -1;
    ai->redAhead = 0;
    ai->redNow = 0;
    ai->redEnter = -1;
    ai->redLeave = -1;
    ai->turboAhead = 0;
    ai->turboLeave = ai_reset_from_78(ai);
}
