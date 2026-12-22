/* Flies a computer racer's plane (draft, does not match) */
#include "racer.h"

/* what the code proves about the unknown fields of struct AiRacer */
#define state unk0
#define bank unk2
#define nose unk4                       /* nose down is positive */
#define shownHeading unk6
#define turnSpeed unk8
#define heading unkC
#define aimSpeed unk14[0]
#define aimTime unk14[1]                /* place of the aim between the middle two gates, 0-0x1000 */
#define firstGate unk50
#define sideSpeed unkA0
#define verticalSpeed unkA4
#define hitStage unkB8
#define handicap unkBC[0]               /* +0x10000: factor of the speed */
#define wobbles(ai) (&(ai)->unkBC[1])   /* [3] {wanted, value, speed}: bank, nose, heading */
#define wobbling(ai) ((ai)->unkBC[10])
#define offsets(ai) (&(ai)->unkBC[11])  /* [3] {wanted, value} */
#define offsetsOn unk100
#define spinBounces unk114
#define spinPitchSpeed unk118
#define boostPower unk120[0]
#define boostTime unk120[1]
#define trailTimer unk128
#define boostBase unk12C
#define boostExtra unk130
#define boostStart unk134
#define trailKind unk138
#define slowSpeed unk144
#define topSpeed unk148                 /* world speed of speed 0x10000 */
#define speedScale unk14C
#define throttleCurve(ai) ((const s32 *)(ai)->unk150)
#define brakeCurve(ai) ((const s32 *)(ai)->unk154)
#define HIT_YAW(ai) (*(s16 *)&(ai)->unkB4)
#define SPIN_PITCH(ai) (*(s16 *)((u8 *)(ai) + 0x11A))

#define PLACE(index) gGameSetup.unk30[index]            /* 0 leads */
#define RACER_AT(place) ((u8 *)&gGameSetup)[0x41 + (place)]
#define ABS_BELOW(x, limit) ((u32)((x) + (limit) - 1) <= ((limit) - 1) * 2)

extern vu32 gRaceFlags;
extern s32 gRacePlayerCount;

void racer_setup_sprite(struct Object *obj);
void racer_restore_palette(struct Object *obj);
void racer_flash_update(struct Object *obj);
void weaponManager(struct Object *obj);
void comp_engine_sound(struct Object *obj, struct AiRacer *ai);

#define EASE(value, wanted, shift)                                                      \
    value -= (value - (wanted)) >> shift;                                               \
    value -= (value - (wanted)) >> shift

static inline void ai_sfx(struct Object *obj, s32 volume)
{
    gamesfx_play_at(obj->x, obj->y, obj->z, 0x8E, volume, 0x10000, 2, 10, 0);
}

/* A part of the path with a mark in its nodes: from the node where the mark begins to the one where it ends */
struct AiSection {
    s32 pending;
    s32 inside;
    s32 first;
    s32 last;
};
#define SECTION(ai, n) ((struct AiSection *)&(ai)->unk54 + (n))

static inline void section_note(struct AiSection *section, s32 mark, s32 node)
{
    if (section->pending == 0 && mark) {
        section->first = node;
        section->pending = 1;
    }
    if (section->pending == 1 && !mark) {
        section->pending = 0;
        section->last = node;
    }
}

static inline s32 node_side(const struct AiPathNode *node, s32 x, s32 z)
{
    return (node->normalX * x >> 8) + (node->normalZ * z >> 8) + node->distance;
}

static inline s32 node_crossed(struct Object *obj, s32 index)
{
    const struct AiPathNode *node = &gAiPathNodes[index];

    return node_side(node, obj->prevX, obj->prevZ) < 0 && node_side(node, obj->x, obj->z) >= 0;
}

static inline void section_update(struct Object *obj, struct AiSection *section)
{
    if (!section->inside) {
        if (section->first != -1 && node_crossed(obj, section->first)) {
            section->inside = 1;
            section->first = -1;
        }
    } else if (section->last != -1 && node_crossed(obj, section->last)) {
        section->inside = 0;
        section->last = -1;
    }
}

/* Curve through p1 and p2, t 0-0x1000 */
static inline s32 curve_value(s32 p0, s32 p1, s32 p2, s32 p3, s32 t)
{
    s32 cubic = ((p1 * 3 - p0 - p2 * 3 + p3) * t >> 12) * t >> 12;
    s32 square = (t * (p0 * 2 - p1 * 5 + p2 * 4 - p3) >> 12) * t >> 12;

    return ((t * cubic >> 12) + square + ((p2 - p0) * t >> 12) + p1 * 2) >> 1;
}

/* The next gate of the path takes the place of the oldest one */
static inline void ai_next_gate(struct Object *obj, struct AiRacer *ai)
{
    const struct AiPathNode *node;
    s32 fraction;

    ai->node = ai_choose_next_node(obj, ai, ai->node);
    node = &gAiPathNodes[ai->node];
    fraction = ai_pick_gate_fraction(obj, ai, node);
    ai->gateX[ai->firstGate] = (node->gateX << 8) + (node->gateDX * fraction >> 8);
    ai->gateY[ai->firstGate] = ai_pick_gate_height(obj, ai, node);
    ai->gateZ[ai->firstGate] = (node->gateZ << 8) + (node->gateDZ * fraction >> 8);
    ai->firstGate = (ai->firstGate + 1) % 4;
    ai->aimTime = 0;
    section_note(SECTION(ai, 0), node->unkA[3], ai->node);
    section_note(SECTION(ai, 1), node->unkA[2], ai->node);
    section_note(SECTION(ai, 2), node->unkA[1], ai->node);
    if (ai->unk88 == -1 && ai->unk8C == -1 && ((const u8 *)node)[18]) {
        ai->unk88 = ai->node;
        ai->unk8C = ai->node;
    }
    if (ai->unk90[1] == -1 && ai->unk90[2] == -1 && ((const u8 *)node)[19])
        ai->unk90[1] = ai->node;
    if (ai->unk90[1] != -1 && ai->unk90[2] == -1 && !((const u8 *)node)[19])
        ai->unk90[2] = ai->node;
}

/* The speed of a plane whose axes are turned: to its side, upwards, forwards */
static inline void ai_set_speed(struct Object *obj, struct AiRacer *ai, s32 side, s32 up, s32 forward)
{
    s32 sinB = (s16)sin_fx(ai->bank), cosB = (s16)cos_fx(ai->bank);
    s32 sinN = (s16)sin_fx(ai->nose), cosN = (s16)cos_fx(ai->nose);
    s32 sinH = (s16)sin_fx(ai->heading), cosH = (s16)cos_fx(ai->heading);

    obj->speedX = (side * ((sinN * (sinB * sinH >> 12) >> 12) + (cosH * cosB >> 12)) >> 12)
        + (((sinN * (sinH * cosB >> 12) >> 12) - (sinB * cosH >> 12)) * up >> 12)
        + ((sinH * cosN >> 12) * forward >> 12);
    obj->speedY = (side * (sinB * cosN >> 12) >> 12) + ((cosN * cosB >> 12) * up >> 12) - (forward * sinN >> 12);
    obj->speedZ = (side * ((sinN * (sinB * cosH >> 12) >> 12) - (sinH * cosB >> 12)) >> 12)
        + ((((cosH * cosB >> 12) * sinN >> 12) + (sinB * sinH >> 12)) * up >> 12)
        + ((cosH * cosN >> 12) * forward >> 12);
}

/* value + change, but not past the limit */
static inline s32 step_to(s32 value, s32 change, s32 limit)
{
    value += change * 2;
    if ((change > 0 && value > limit) || (change < 0 && value < limit))
        value = limit;
    return value;
}

/* Turns towards the aim, so that it stops turning when it looks at it */
static inline void ai_aim_at_node(struct Object *obj, struct AiRacer *ai, s32 dx, s32 dz)
{
    s32 accel, wanted, diff, next, stop, speed = ai->turnSpeed;

    if (!(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN))) {
        wanted = ram_atan2(dx, dz);
        diff = angle_diff_iwram(wanted, ai->heading);
        accel = diff > 0 ? 32 : diff < 0 ? -32 : 0;
        next = ai->heading + speed * 2 + accel * 2;
        if ((speed > 0 && diff > 0) || (speed < 0 && diff < 0)) {
            stop = sdiv(-(speed * speed), -accel * 2);
            diff = angle_diff_iwram(wanted, next);
            if ((speed > 0 && stop >= diff) || (speed < 0 && stop <= diff))
                accel = -accel;
        }
    } else {
        accel = speed > 0 ? -32 : speed < 0 ? 32 : 0;
        next = ai->heading + speed * 2 + accel * 2;
    }
    ai->turnSpeed = speed + accel * 2;
    ai->heading = next;
}

/* Rubber band. In mode 4 the racers behind the last one ... are sped up by the points they lack; else the
   distance to the first player counts. */
static inline void ai_handicap(struct Object *obj, struct AiRacer *ai)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct RacerInfo *other;
    s32 i, last, place, lead, limit, change, half, course;

    if (gGameSetup.mode == 4) {
        last = -1;
        place = 0;
        for (i = 0; i < gRacePlayerCount; i++) {
            if (PLACE(RACER_INFO(gRacerObjects[i])->index) > place) {
                last = i;
                place = PLACE(RACER_INFO(gRacerObjects[i])->index);
            }
        }
        other = RACER_INFO(gRacerObjects[last]);
    } else {
        other = RACER_INFO(gRacerObjects[0]);
        if (PLACE(other->index) > 3) {
            course = *(s16 *)gGameSetup.unk14;
            limit = 0;
            change = 0;
            if (course != 1 && course != 2 && course != 3 && course != 4 && course != 5) {
                /* the first player is in the second half of the field: wait for him */
                limit = *(s32 *)((u8 *)other + 0x80) <= 0x4AF ? 0 : -0x8000;
                change = limit > ai->handicap ? 32 : limit < ai->handicap ? -32 : 0;
            }
            ai->handicap = step_to(ai->handicap, change, limit);
            return;
        }
    }
    half = ai->spread >> 1;
    lead = other->score - info->score;
    limit = 0;
    if (lead > 0)
        limit = (0x10000 - half) * lead >> 4;
    else if (lead == 0 && *(s32 *)info->unk70 <= *(s32 *)other->unk70)
        limit = (0x10000 - half) >> 4;
    change = limit > ai->handicap ? 128 : limit < ai->handicap ? -64 : 0;
    ai->handicap = step_to(ai->handicap, change, limit);
}

static inline void ai_boost_trail(struct Object *obj, struct AiRacer *ai)
{
    struct Object *trail;

    ai->trailTimer -= 2;
    if (ai->trailTimer <= 0) {
        trail = obj_new(0x25);
        ((s32 *)trail->data)[2] = RACER_INFO(obj)->index;
        ((s32 *)trail->data)[3] = ai->trailKind;
        obj_initialise(trail, 0);
        ai->trailTimer = 4;
    }
}

/* 1 the power of the boost rises, 2 full power, 3 it fades; no hold-back at the start as for a player */
static inline s32 ai_boost(struct Object *obj, struct AiRacer *ai, s32 forward)
{
    struct RacerInfo *info = RACER_INFO(obj);

    if (ai->boostState == 0)
        return forward;
    switch (ai->boostState) {
    case 1:
        ai->boostPower += 0x3332;
        if (ai->boostPower > 0xFFFF) {
            ai->boostPower = 0x10000;
            ai->boostState = 2;
            ai->boostTime = ai->boostBase + (ai->boostExtra * (PLACE(info->index) * 0x2492) >> 16);
            if (ai->boostStart)
                ai->boostTime = ai->boostTime * 0xCCCC >> 16;
        }
        ai_boost_trail(obj, ai);
        break;
    case 2:
        ai->boostTime -= 2;
        if (ai->boostTime <= 0) {
            ai->boostState = 3;
            info->flags &= ~0x1000000;
        }
        ai_boost_trail(obj, ai);
        break;
    case 3:
        ai->boostPower -= 0x1000;
        if (ai->boostPower <= 0) {
            ai->boostState = 0;
            ai->boostPower = 0;
            info->flags &= ~RACER_BOOST;
        }
        break;
    }
    return forward + (ai->boostPower * 0x780 >> 16);
}

/* Shot down: falls, then rolls over twice */
static inline void ai_tumble(struct Object *obj, struct AiRacer *ai, s32 side, s32 up, s32 forward)
{
    s32 wanted, yaw, sin;

    if (ai->hitStage == 0) {
        wanted = ai->verticalSpeed * -50;
        if (wanted > 0x4000)
            wanted = 0x4000;
        ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
        ai->nose -= angle_diff_iwram(ai->nose, wanted) >> 2;
        ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
        ai_set_speed(obj, ai, side, up, forward);
        if (obj->y + obj->speedY < ai->minY) {
            obj->speedY = ai->minY - obj->y;
            ai->speed = ai->slowSpeed;
            ai->sideSpeed >>= 1;
            ai->hitStage = 1;
            ai->verticalSpeed = 0;
            ai_sfx(obj, 70);
        }
    } else {
        ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
        ai->nose = 0;
        ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
        ai_set_speed(obj, ai, side, up, forward);
        yaw = HIT_YAW(ai);
        HIT_YAW(ai) = yaw + 0x1000;
        sin = (s16)sin_fx((s16)(yaw + 0x1000) >> 1);
        obj->speedY = ((sin * sin >> 12) * 2000 >> 12) - obj->y;
        if (yaw < 0 && yaw + 0x1000 >= 0) {
            ai->hitStage++;
            if (ai->hitStage == 2) {
                ai_sfx(obj, 70);
            } else if (ai->hitStage == 3) {
                ai_sfx(obj, 34);
                obj->speedY = 0;
                ai->hitStage = 0;
                ai->nose = 0;
                RACER_INFO(obj)->flags &= ~RACER_HIT;
                HIT_YAW(ai) = 0;
                ai->engineState = 1;
            }
        }
    }
}

/* Hit and spinning: hops over the ground twice */
static inline void ai_spin(struct Object *obj, struct AiRacer *ai, s32 side, s32 up, s32 forward)
{
    s32 pitch, next;

    ai->bank -= angle_diff_iwram(ai->bank, 0) >> 5;
    ai->nose -= angle_diff_iwram(ai->nose, 0) >> 2;
    ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
    ai_set_speed(obj, ai, side, up, forward);
    if (obj->y + obj->speedY <= ai->minY) {
        ai_sfx(obj, ai->spinBounces ? 34 : 70);
        obj->speedY = ai->minY - obj->y;
        ai->verticalSpeed = 100;
        ai->spinPitchSpeed = ai->spinPitchSpeed > 0 ? 0xCCC : -0xCCC;
        ai->spinBounces++;
    }
    pitch = SPIN_PITCH(ai);
    next = pitch + ai->spinPitchSpeed * 2;
    if (ai->spinBounces == 2 && ((pitch <= 0 && next >= 0) || (pitch >= 0 && next <= 0))) {
        ai->spinBounces = 0;
        RACER_INFO(obj)->flags &= ~RACER_HIT_SPIN;
        next = 0;
    }
    SPIN_PITCH(ai) = next;
}

/* The nose points at the aim, that is how the plane climbs and dives; the bank follows from the turning */
static inline void ai_fly(struct Object *obj, struct AiRacer *ai, s32 side, s32 up, s32 forward, s32 dx, s32 dy, s32 dz)
{
    ai->bank -= angle_diff_iwram(ai->bank, ai->turnSpeed << 6) >> 5;
    ai->nose -= angle_diff_iwram(ai->nose, ram_atan2(-dy, isqrt(dx * dx + dz * dz))) >> 4;
    ai->shownHeading -= angle_diff_iwram(ai->shownHeading, ai->heading) >> 4;
    ai_set_speed(obj, ai, side, up, forward);
    if (obj->y + obj->speedY < ai->minY) {
        if (obj->y > ai->minY)
            ai_sfx(obj, 70);
        obj->speedY = ai->minY - obj->y;
        ai->verticalSpeed = -(ai->verticalSpeed >> 1);
        ai->speed = ai->slowSpeed;
        ai->sideSpeed >>= 1;
    }
}

static inline void ai_forward(struct Object *obj, struct AiRacer *ai, s32 dx, s32 dy, s32 dz)
{
    struct RacerInfo *info = RACER_INFO(obj);
    s32 speed, accel, limit, side, up, forward, change;

    if (info->flags & RACER_ON_ROUTE)
        speed = ai->speedScale * obj->unk50 >> 12;
    else
        speed = ai->speed;
    if (bit_get(info->flags, 8) || (bit_get(info->flags, 7) && ai->hitStage > 0)) {
        limit = ai->slowSpeed;
        if (speed < 0)
            accel = 655;
        else if (speed <= limit)
            accel = throttleCurve(ai)[speed >> 11];
        else if (speed <= 0x10000)
            accel = brakeCurve(ai)[speed >> 11];
        else
            accel = brakeCurve(ai)[32];
    } else if (info->flags & RACER_INVINCIBLE) {
        limit = 0x13333;
        accel = speed > 0x13333 ? -655 : 655;
    } else if (bit_get(info->flags, 13)) {
        limit = 0x8000;
        if (speed < 0 || speed <= ai->slowSpeed)
            accel = 655;
        else if (speed <= 0x8000)
            accel = throttleCurve(ai)[speed >> 11];
        else if (speed <= 0x10000)
            accel = brakeCurve(ai)[speed >> 11];
        else
            accel = brakeCurve(ai)[32];
    } else {
        limit = 0x10000;
        if (speed < 0)
            accel = 655;
        else if (speed <= 0x10000)
            accel = throttleCurve(ai)[speed >> 11];
        else
            accel = brakeCurve(ai)[32];
    }
    forward = ai->topSpeed * (speed * 2 + accel * 2) >> 16;
    ai->speed = step_to(speed, accel, limit);

    side = info->flags & RACER_ON_ROUTE ? obj->unk48 : ai->sideSpeed;
    change = side > 0 ? -5 : side < 0 ? 5 : 0;
    ai->sideSpeed = side + change * 2;
    if ((change <= 0 && ai->sideSpeed < 0) || (change > 0 && ai->sideSpeed > 0))
        ai->sideSpeed = 0;
    side = side * 2 + change * 2;

    if ((info->flags & RACER_ON_ROUTE) && !(info->flags & (RACER_HIT | RACER_HIT_SPIN)))
        up = obj->unk4C;
    else
        up = ai->verticalSpeed;
    limit = 0;
    if ((bit_get(info->flags, 7) && ai->hitStage == 0) || bit_get(info->flags, 8)) {
        change = -10;
        limit = -300;
    } else {
        change = up > 0 ? -5 : up < 0 ? 5 : 0;
    }
    ai->verticalSpeed = step_to(up, change, limit);
    up = up * 2 + change * 2;

    ai_handicap(obj, ai);
    forward = (ai->handicap + 0x10000) * forward >> 16;
    forward = ai_boost(obj, ai, forward);

    if (bit_get(RACER_INFO(obj)->flags, 7))
        ai_tumble(obj, ai, side, up, forward);
    else if (bit_get(RACER_INFO(obj)->flags, 8))
        ai_spin(obj, ai, side, up, forward);
    else
        ai_fly(obj, ai, side, up, forward, dx, dy, dz);
    obj->unk50 = forward >> 1;
}

static inline void ai_wobble_axis(s32 *axis)
{
    s32 old = axis[1];
    s32 change = axis[0] > old ? 32 : axis[0] < old ? -32 : 0;
    s32 speed = axis[2] + change * 2;

    axis[1] = old + axis[2] * 2 + change * 2;
    axis[2] = speed > 512 ? 512 : speed < -512 ? -512 : speed;
    if ((axis[0] >= old && axis[0] <= axis[1]) || (axis[0] <= old && axis[0] >= axis[1]))
        axis[0] = (s16)rng_b_u16() >> 3;
}

static inline void ai_wobble(struct Object *obj, struct AiRacer *ai)
{
    if (bit_get(RACER_INFO(obj)->flags, 13) && !bit_get(RACER_INFO(obj)->flags, 8)) {
        if (!wobbling(ai)) {
            wobbling(ai) = 1;
            wobbles(ai)[0] = (s16)rng_b_u16() >> 3;
            wobbles(ai)[3] = (s16)rng_b_u16() >> 3;
            wobbles(ai)[6] = (s16)rng_b_u16() >> 3;
        }
        ai_wobble_axis(&wobbles(ai)[0]);
        ai_wobble_axis(&wobbles(ai)[3]);
        ai_wobble_axis(&wobbles(ai)[6]);
    } else {
        EASE(wobbles(ai)[4], 0, 3);
        EASE(wobbles(ai)[1], 0, 3);
        wobbles(ai)[7] -= wobbles(ai)[7] >> 3;
        wobbles(ai)[7] -= wobbles(ai)[7] >> 30;         /* surely 3 was meant */
    }
}

static inline void ai_ease_offsets(struct Object *obj, struct AiRacer *ai)
{
    if (bit_get(RACER_INFO(obj)->flags, 21)) {
        if (!ai->offsetsOn) {
            ai->offsetsOn = 1;
            offsets(ai)[0] = (s16)rng_b_u16() >> 2;
            offsets(ai)[2] = (s16)rng_b_u16() >> 2;
            offsets(ai)[4] = (s16)rng_b_u16() >> 2;
        }
        EASE(offsets(ai)[1], offsets(ai)[0], 3);
        EASE(offsets(ai)[3], offsets(ai)[2], 3);
        EASE(offsets(ai)[5], offsets(ai)[4], 3);
    } else {
        EASE(offsets(ai)[3], 0, 3);
        EASE(offsets(ai)[1], 0, 3);
        EASE(offsets(ai)[5], 0, 3);
    }
}

/* Somebody close behind that flies in the same direction */
static inline void ai_followed(struct Object *obj)
{
    struct Object *other;
    s32 i, dx, dz;

    for (i = PLACE(RACER_INFO(obj)->index) + 1; i < gGameSetup.racerCount; i++) {
        other = gRacerObjects[RACER_AT(i)];
        dx = obj->x - other->x;
        dz = obj->z - other->z;
        if ((dx >> 8) * (dx >> 8) + (dz >> 8) * (dz >> 8) <= 1999
            && ABS_BELOW(obj->pitch - ram_atan2(dx, dz), 0x1000) && ABS_BELOW(obj->pitch - other->pitch, 0x1000))
            RACER_INFO(obj)->flags |= 2;
    }
}

/* When to use the item */
static inline void ai_use_item(struct Object *obj, struct AiRacer *ai)
{
    struct RacerInfo *info = RACER_INFO(obj);

    switch (info->unk6A) {
    case 1:
    case 2:
    case 9:
        if (info->flags & 0xC00) {
            info->flags |= 2;
            break;
        }
        if (RACER_AT(info->index) && ai->unk84)
            info->flags |= 2;
        ai_followed(obj);
        if (!bit_get(info->flags, 1) && SECTION(ai, 0)->inside && obj->y <= 6000 && (rng_b_u16() & 0xFFFF) < 1000)
            info->flags |= 2;
        break;
    case 3:
    case 4:
    case 10:
        if (SECTION(ai, 1)->inside)
            info->flags |= 2;
        break;
    case 5:
        if (SECTION(ai, 2)->inside && !bit_get(info->flags, 6) && (rng_b_u16() & 0xFFFF) < 1000)
            info->flags |= 2;
        break;
    case 6:
        if (PLACE(info->index) || ai->unk84 || (info->flags & 0xC00))
            info->flags |= 2;
        break;
    case 7:
        info->flags |= 2;
        break;
    case 8:
        if (PLACE(info->index) || ai->unk84)
            info->flags |= 2;
        break;
    }
}

static inline void ai_update_sections(struct Object *obj, struct AiRacer *ai)
{
    const struct AiPathNode *node;

    section_update(obj, SECTION(ai, 0));
    section_update(obj, SECTION(ai, 1));
    section_update(obj, SECTION(ai, 2));
    if (!ai->unk84 && ai->unk88 != -1) {
        node = &gAiPathNodes[ai->unk88];
        if (node_side(node, obj->prevX, obj->prevZ) < -60000 && node_side(node, obj->x, obj->z) >= -60000) {
            ai->unk84 = 1;
            ai->unk88 = -1;
        }
    } else if (ai->unk84 && ai->unk8C != -1) {
        node = &gAiPathNodes[ai->unk8C];
        if (node_side(node, obj->prevX, obj->prevZ) < -20000 && node_side(node, obj->x, obj->z) >= -20000) {
            ai->unk84 = 0;
            ai->unk8C = -1;
        }
    }
}

void act_comp_player(struct Object *obj)
{
    struct RacerInfo *info = RACER_INFO(obj);
    struct AiRacer *ai = &gAiRacers[info->index];
    s32 p0, p1, p2, p3, x, y, z, dx, dy, dz, accel, step, yaw, forward;

    if (ai->state == 0) {
        ai->state = 1;
        racer_setup_sprite(obj);
        racer_restore_palette(obj);
    }
    if (bit_get(gRaceFlags, 1) && ai->state == 1) {
        ai->state = 2;
        ai->engineState = 1;
    }

    /* the aim flies ahead on a curve through the gates: faster when the plane is near, slower when it is far */
    p0 = ai->firstGate;
    p1 = (p0 + 1) % 4;
    p2 = (p0 + 2) % 4;
    p3 = (p0 + 3) % 4;
    x = curve_value(ai->gateX[p0], ai->gateX[p1], ai->gateX[p2], ai->gateX[p3], ai->aimTime);
    y = curve_value(ai->gateY[p0], ai->gateY[p1], ai->gateY[p2], ai->gateY[p3], ai->aimTime);
    z = curve_value(ai->gateZ[p0], ai->gateZ[p1], ai->gateZ[p2], ai->gateZ[p3], ai->aimTime);
    dx = (x - obj->x) >> 8;
    dz = (z - obj->z) >> 8;
    accel = (dx * dx >> 8) + (dz * dz >> 8) <= 50 ? 32 : -32;
    step = ai->aimSpeed * 2 + accel * 2;
    if (step > 0)
        ai->aimTime += step;
    if (ai->aimTime > 0xFFF)
        ai_next_gate(obj, ai);
    ai->aimSpeed += accel * 2;
    if (ai->aimSpeed < 0)
        ai->aimSpeed = 0;
    dx = x - obj->x;
    dy = y - obj->y;
    dz = z - obj->z;

    if (bit_get(gRaceFlags, 1)) {
        ai_aim_at_node(obj, ai, dx, dz);
        ai_forward(obj, ai, dx, dy, dz);
        ai_wobble(obj, ai);
        ai_ease_offsets(obj, ai);
    } else {
        forward = (ai->topSpeed * ai->speed >> 16) * 2;
        obj->speedX = forward * (s16)sin_fx(ai->heading) >> 12;
        obj->speedY = 0;
        obj->speedZ = forward * (s16)cos_fx(ai->heading) >> 12;
    }

    yaw = (s16)(offsets(ai)[3] + wobbles(ai)[4] + ai->nose * 8 + HIT_YAW(ai));
    obj->yaw = yaw > 0x3000 ? 0x3000 : yaw < -0x3000 ? -0x3000 : yaw;
    obj->pitch = offsets(ai)[5] + wobbles(ai)[7] + ai->shownHeading + SPIN_PITCH(ai);
    obj->roll = offsets(ai)[1] + wobbles(ai)[1] + ai->bank;
    info->unk54 = ai->bank;
    *(s16 *)((u8 *)info + 0x56) = ai->nose;
    info->unk58 = ai->heading;
    obj->unk84 = obj->x;
    obj->unk88 = obj->y;
    obj->unk8C = obj->z;
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
    info->flags &= ~(RACER_ON_ROUTE | RACER_AIMED_AT);
    OBJ_TOUCHED(obj) = NULL;

    if ((u32)gGameSetup.phase > 6) {
        ai_update_sections(obj, ai);
        ai_use_item(obj, ai);
    }
    weaponManager(obj);
    if (info->flags & RACER_INVINCIBLE) {
        if ((s16)(info->invincibleTimer - 2) > 0) {
            info->invincibleTimer -= 2;
            racer_pal_pulse_update(obj);
        } else {
            info->invincibleTimer = 0;
            info->flags &= ~RACER_INVINCIBLE;
            ai->engineState = 1;
            racer_pal_pulse_end(obj);
        }
    }
    if (info->flags & RACER_WOBBLE) {
        if ((s16)(info->wobbleTimer - 2) > 0) {
            info->wobbleTimer -= 2;
        } else {
            info->wobbleTimer = 0;
            info->flags &= ~RACER_WOBBLE;
            wobbling(ai) = 0;
            ai->engineState = 1;
        }
    }
    if (info->flags & RACER_FLASH) {
        if ((s16)(info->unk68 - 2) > 0) {
            info->unk68 -= 2;
        } else {
            info->unk68 = 0;
            info->flags &= ~RACER_FLASH;
            ai->offsetsOn = 0;
        }
    }
    if (info->flags & 0x100000)
        racer_flash_update(obj);
    if ((u32)gGameSetup.phase > 6)
        comp_engine_sound(obj, ai);
    info->isAudible = 0;
    if (info->isGhost)
        racer_pal_pulse_update(obj);
}
