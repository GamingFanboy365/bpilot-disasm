/* The boss */
#include "boss.h"

extern vu32 gRaceFlags;
extern u32 gRaceTicks;
extern const s32 gCharVoices[9][12];

void racer_setup_sprite(struct Object *obj);
void racer_flash_update(struct Object *obj);
s32 weaponbossManager(struct Object *obj);
s32 boss_engine_vol_cb(struct Object *obj);
s32 boss_engine_pitch2_cb(struct Object *obj);
void boss_weave(struct Object *obj, struct BossAi *ai);

s32 boss_engine_vol2_cb(struct Object *obj)
{
    s32 volume;

    if (gBossAi.hitSpeed > 0)
        volume = gBossAi.hitSpeed * 0xA0 >> 8;
    else
        volume = 0xA0;
    gBossAi.engineVolume -= (gBossAi.engineVolume - volume) >> 3;
    return (0x10000 - BOSS_DISTANCE(obj)) * gBossAi.engineVolume >> 16;
}

s32 boss_engine_pitch_cb(struct Object *obj)
{
    struct BossAi *ai = &gBossAi;
    struct Object *listener;
    s32 pitch;

    if (ai->hitSpeed > 0)
        pitch = ai->hitSpeed * 0x30000 >> 8;
    else
        pitch = 0x30000;
    ai->enginePitch -= (ai->enginePitch - pitch) >> 3;
    if (((struct CameraData *)gCamera->data)->mode == 4)
        listener = gCamera;
    else
        listener = gRacerObjects[gLocalPlayerIndex];
    return sfx_doppler(listener, obj, ai->enginePitch);
}

#define NODE_SIDE(node, x, z) (((x) * (node)->normalX >> 8) + ((z) * (node)->normalZ >> 8) + (node)->distance)

#define CROSSED(obj, node) (NODE_SIDE(node, (obj)->prevX, (obj)->prevZ) < 0 && NODE_SIDE(node, (obj)->x, (obj)->z) >= 0)

static inline void boss_turn_to(s32 x, s32 z)
{
    struct BossAi *ai = &gBossAi;
    s32 angle = ram_atan2(x - ai->x, z - ai->z);

    ai->heading -= angle_diff_iwram(ai->heading, angle) >> 3;
}

/* A point of the path moves along ahead of the plane, which turns to it */
static inline void boss_follow_path(struct Object *obj, struct BossAi *ai)
{
    s32 x0, x1, x2, x3, t, x, z, dx, dz, accel, node;
    const struct AiPathNode *next;

    t = ai->pathTime;
    x0 = ai->pathX[ai->pathFirst];
    x1 = ai->pathX[(ai->pathFirst + 1) % 4];
    x2 = ai->pathX[(ai->pathFirst + 2) % 4];
    x3 = ai->pathX[(ai->pathFirst + 3) % 4];
    x = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    x0 = ai->pathZ[ai->pathFirst];
    x1 = ai->pathZ[(ai->pathFirst + 1) % 4];
    x2 = ai->pathZ[(ai->pathFirst + 2) % 4];
    x3 = ai->pathZ[(ai->pathFirst + 3) % 4];
    z = (((((x1 * 3 - x0 - x2 * 3 + x3) * t >> 12) * t >> 12) * t >> 12) + (((x0 * 2 - x1 * 5 + x2 * 4 - x3) * t >> 12) * t >> 12)
        + ((x2 - x0) * t >> 12) + x1 * 2) >> 1;
    dx = (x - obj->x) >> 8;
    dz = (z - obj->z) >> 8;
    accel = (dx * dx >> 8) + (dz * dz >> 8) > 50 ? -0x20 : 0x20;
    if (ai->pathSpeed + ai->pathSpeed + accel * 2 > 0)
        ai->pathTime += ai->pathSpeed + ai->pathSpeed + accel * 2;
    if (ai->pathTime > 0xFFF) {
        node = boss_choose_next_node(obj, ai, ai->node);
        next = &gCompBossPathNodes[node];
        ai->node = node;
        ai->pathX[ai->pathFirst] = next->x << 8;
        ai->pathY[ai->pathFirst] = next->y << 8;
        ai->pathZ[ai->pathFirst] = next->z << 8;
        ai->pathFirst = (ai->pathFirst + 1) % 4;
        ai->pathTime = 0;
        if (ai->passNode == -1 && ((const u8 *)next)[0x29])
            gBossAi.passNode = node;
        if (next->yellowZone) {
            ai->shotNodes[ai->shotWrite] = node;
            if (++ai->shotWrite > 9)
                ai->shotWrite = 0;
        }
        if (next->redZone) {
            ai->aimNodes[ai->aimWrite] = node;
            if (++ai->aimWrite > 9)
                ai->aimWrite = 0;
        }
    }
    ai->pathSpeed += accel * 2;
    if (ai->pathSpeed < 0)
        ai->pathSpeed = 0;
    boss_turn_to(x, z);
}

static inline void boss_bank(struct BossAi *ai, s32 angle)
{
    ai->bank -= angle_diff_iwram(ai->bank, angle) >> 4;
    ai->bank -= angle_diff_iwram(ai->bank, angle) >> 4;
}

/* Away from the path to the sides: at random, or towards the player */
static inline void boss_move_sideways(struct Object *obj, struct BossAi *ai)
{
    s32 angle, move, half, from, to, sine, timer, sin, cos, x;
    struct Object *player;

    if (ai->aiming == 1) {
        player = gRacerObjects[0];
        angle = (s16)(ram_atan2(player->x - obj->x, player->z - obj->z) - ai->heading);
        ai->turn -= angle_diff_iwram(ai->turn, angle) >> 4;
        ai->turn -= angle_diff_iwram(ai->turn, angle) >> 4;
        move = (s16)sin_fx((s16)ai->turn) * 200 >> 12;
        ai->side += move;
        half = move >> 1;
        boss_bank(ai, half * 100);
    } else {
        timer = ai->sideTimer;
        sine = (s16)sin_fx((s16)(timer << 8));
        sine = sine * sine >> 12;
        from = sine * ai->sideMove;
        timer += 2;
        ai->sideTimer = timer;
        sine = (s16)sin_fx((s16)(timer << 8));
        sine = sine * sine >> 12;
        to = sine * ai->sideMove;
        from >>= 12;
        to >>= 12;
        move = to - from;
        half = move >> 1;
        ai->side += move;
        ai->turn -= angle_diff_iwram(ai->turn, half * 100) >> 4;
        ai->turn -= angle_diff_iwram(ai->turn, half * 100) >> 4;
        ai->bank -= angle_diff_iwram(ai->bank, half * 100) >> 4;
        ai->bank -= angle_diff_iwram(ai->bank, half * 100) >> 4;
        if (timer >= 0x40) {
            x = (rng_b_u16() * 8000 >> 16) - 4000;
            ai->sideTimer = 0;
            ai->sideMove = x - ai->side;
        }
    }
    angle = (s16)ai->heading;
    cos = (s16)cos_fx(angle);
    sin = (s16)sin_fx(angle);
    ai->pathPosX = ai->x + (cos * ai->side >> 12);
    ai->pathPosZ = ai->z - (sin * ai->side >> 12);
}

static inline void boss_nose_by_speed(struct BossAi *ai, s32 angle)
{
    if (angle > 0x3000)
        ai->noseTarget = 0x3000;
    else if (angle < -0x3000)
        ai->noseTarget = -0x3000;
    else
        ai->noseTarget = angle;
    ai->nose -= angle_diff_iwram(ai->nose, ai->noseTarget) >> 3;
}

static inline void boss_set_nose(s32 *nose, s32 angle)
{
    *nose = angle;
    if (angle > 0x3000)
        *nose = 0x3000;
    else if (angle < -0x3000)
        *nose = -0x3000;
}

/* Hit by a zinger: falls to y -3000, then climbs back to its height */
static inline void boss_spin(struct Object *obj, struct BossAi *ai)
{
    s32 y, rise, accel, angle;
    s32 *nose;

    accel = ai->hitSpeed;
    y = ai->pathPosY + (ai->spinSpeed + accel) * 2;
    if (ai->spin == 0 && ai->hitSpeed < 0 && ai->spinSpeed < 0) {
        if (y <= -3000) {
            ai->spinSpeed = 15;
            ai->engineState = 9;
            ai->spin = 1;
        }
    } else if (ai->spin == 1 && ai->hitSpeed > 0 && ai->spinSpeed > 0) {
        rise = sdiv(-(ai->hitSpeed * ai->hitSpeed), -40);
        if (y + rise >= ai->minY + 500)
            ai->spinSpeed = sdiv(-(ai->hitSpeed * ai->hitSpeed), ai->minY - y + 560);
    } else if (ai->spin == 1 && ai->hitSpeed > 0 && ai->spinSpeed <= 0) {
        accel = sdiv(-(ai->hitSpeed * ai->hitSpeed), ai->minY - y + 560);
        if (y >= ai->minY + 500) {
            ai->hitSpeed = 0;
            ai->spinSpeed = 0;
            ai->spin = 0;
            RACER_INFO(obj)->flags &= ~RACER_HIT;
            ai->engineState = 1;
        } else {
            ai->spinSpeed = accel;
        }
    }
    ai->hitSpeed += ai->spinSpeed * 2;
    ai->pathPosY = y;
    angle = ai->hitSpeed * -100;
    boss_set_nose(&ai->noseTarget, ai->hitSpeed * -100);
    ai->nose -= angle_diff_iwram(ai->nose, ai->noseTarget) >> 3;
}

/* No energy left: smokes for 80 steps, then falls into the ground */
static inline void boss_fall(struct Object *obj, struct BossAi *ai)
{
    s32 y, angle, speed;
    s32 *nose;
    struct Object *smoke;

    if (ai->spin < 80) {
        if (ai->spin == 0)
            gamesfx_play_at(obj->x, obj->y, obj->z, gCharVoices[gGameSetup.character[RACER_INFO(obj)->index]][9], 127, 0x10000, 1, 10, 0);
        ai->spin++;
        if (ai->spin == 80) {
            ai->hitSpeed = 0;
            ai->spinSpeed = -1;
        }
    } else {
        speed = ai->hitSpeed;
        y = ai->pathPosY + (ai->spinSpeed + speed) * 2;
        if (y <= -3000) {
            ai->hitSpeed = 0;
            ai->spinSpeed = 0;
            ai->spin = 0;
            RACER_INFO(obj)->flags = (RACER_INFO(obj)->flags & ~RACER_BEATEN) | RACER_CRASHED;
        }
        ai->hitSpeed += ai->spinSpeed * 2;
        ai->pathPosY = y;
        nose = &ai->noseTarget;
        angle = ai->hitSpeed * -100;
        if (angle > 0x3000)
            *nose = 0x3000;
        else if (angle < -0x3000)
            *nose = -0x3000;
        else
            *nose = angle;
        ai->nose -= angle_diff_iwram(ai->nose, ai->noseTarget) >> 3;
    }
    if ((gRaceTicks & 3) == 0) {
        smoke = obj_new(0x3E);
        ((s32 *)smoke->data)[2] = RACER_INFO(obj)->index;
        obj_initialise(smoke, 0);
    }
}

/* Up and down: at random, or to the height of the player */
static inline void boss_move_up_down(struct Object *obj, struct BossAi *ai)
{
    s32 dx, dy, dz, angle, move, half, from, to, sine, timer, y;

    if (ai->aiming == 1) {
        dx = gRacerObjects[0]->x - obj->x;
        dy = gRacerObjects[0]->y - obj->y;
        dz = gRacerObjects[0]->z - obj->z;
        angle = -ram_atan2(dy, isqrt(dx * dx + dz * dz));
        ai->nose -= angle_diff_iwram(ai->nose, angle) >> 4;
        ai->nose -= angle_diff_iwram(ai->nose, angle) >> 4;
        ai->pathPosY -= (s16)sin_fx((s16)ai->nose) * 200 >> 12;
    } else {
        timer = ai->riseTimer;
        sine = (s16)sin_fx((s16)(timer << 8));
        sine = sine * sine >> 12;
        from = sine * ai->riseMove;
        timer += 2;
        ai->riseTimer = timer;
        sine = (s16)sin_fx((s16)(timer << 8));
        sine = sine * sine >> 12;
        to = sine * ai->riseMove;
        from >>= 12;
        to >>= 12;
        move = to - from;
        half = move >> 1;
        angle = half * -100;
        ai->nose -= angle_diff_iwram(ai->nose, angle) >> 4;
        ai->nose -= angle_diff_iwram(ai->nose, angle) >> 4;
        ai->climb = half;
        if (timer >= 0x40) {
            y = rng_b_u16() * 5000 >> 16;
            if (RACER_INFO(obj)->state == 4)
                y = ai->minY + y + 3000;
            else
                y = ai->minY + y + 500;
            ai->riseTimer = 0;
            ai->riseMove = y - ai->pathPosY;
        }
        ai->pathPosY += move;
    }
}

/* A pellet has hit: the plane shakes until the flashing ends */
static inline void boss_shake(struct Object *obj, struct BossAi *ai)
{
    if (RACER_INFO(obj)->flags & RACER_SHAKE) {
        if (ai->hitTimer == 0) {
            ai->hitTimer = 1;
            ai->shakeRollTarget = (s16)rng_b_u16() >> 2;
            ai->shakeYawTarget = (s16)rng_b_u16() >> 2;
            ai->shakePitchTarget = (s16)rng_b_u16() >> 2;
        }
        ai->shakeRoll -= (ai->shakeRoll - ai->shakeRollTarget) >> 3;
        ai->shakeYaw -= (ai->shakeYaw - ai->shakeYawTarget) >> 3;
        ai->shakePitch -= (ai->shakePitch - ai->shakePitchTarget) >> 3;
        ai->shakeRoll -= (ai->shakeRoll - ai->shakeRollTarget) >> 3;
        ai->shakeYaw -= (ai->shakeYaw - ai->shakeYawTarget) >> 3;
        ai->shakePitch -= (ai->shakePitch - ai->shakePitchTarget) >> 3;
    } else {
        ai->shakeRoll -= ai->shakeRoll >> 3;
        ai->shakeYaw -= ai->shakeYaw >> 3;
        ai->shakePitch -= ai->shakePitch >> 3;
        ai->shakeRoll -= ai->shakeRoll >> 3;
        ai->shakeYaw -= ai->shakeYaw >> 3;
        ai->shakePitch -= ai->shakePitch >> 3;
    }
}

static inline void boss_engine_sound(struct Object *obj, struct BossAi *ai)
{
    s32 pitch, volume;

    if (RACER_INFO(obj)->isAudible) {
        if (ai->engineState == 1) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->enginePitch = 0x4000;
            ai->engineVolume = 0;
            pitch = boss_engine_pitch2_cb(obj);
            volume = boss_engine_vol_cb(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(boss_engine_vol_cb, boss_engine_pitch2_cb, obj, ai->engineSample,
                                                         volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 2;
        } else if (ai->engineState == 5) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            volume = boss_engine_vol_cb(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(boss_engine_vol_cb, NULL, obj, 0xCD, volume, 0x10000, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 6;
        } else if (ai->engineState == 7) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(NULL, NULL, obj, 4, 127, 0x10000, 1, -1, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 8;
        } else if (ai->engineState == 9) {
            gamesfx_release(&RACER_INFO(obj)->engineSfx);
            ai->enginePitch = 0x4000;
            ai->engineVolume = 0x40;
            pitch = boss_engine_pitch_cb(obj);
            volume = boss_engine_vol2_cb(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(boss_engine_vol2_cb, boss_engine_pitch_cb, obj, ai->engineSample,
                                                         volume, pitch, 1, -1, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 10;
        }
    } else {
        if (ai->engineState == 2) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 1;
        } else if (ai->engineState == 6) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 5;
        } else if (ai->engineState == 8) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 7;
        } else if (ai->engineState == 10) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 9;
        }
    }
}

/* The nodes it passes give the orders to fire: ahead of the player a boss shot, behind him pellets */
static inline void boss_orders(struct Object *obj, struct BossAi *ai)
{
    const struct AiPathNode *node;

    if (ai->shotNodes[ai->shotRead] != -1) {
        node = &gCompBossPathNodes[ai->shotNodes[ai->shotRead]];
        if (CROSSED(obj, node)) {
        if (RACER_INFO(obj)->state == 3)
            RACER_INFO(obj)->flags |= ITEMF_USE;
        ai->shotNodes[ai->shotRead] = -1;
        if (++ai->shotRead > 9)
            ai->shotRead = 0;
        }
    }
    if (ai->aimNodes[ai->aimRead] != -1) {
        node = &gCompBossPathNodes[ai->aimNodes[ai->aimRead]];
        if (CROSSED(obj, node)) {
        if (RACER_INFO(obj)->state == 1) {
            ai->aiming = 1;
            RACER_INFO(obj)->pellets = node->redZone;
        }
        ai->aimNodes[ai->aimRead] = -1;
        if (++ai->aimRead > 9)
            ai->aimRead = 0;
        }
    }
    if (ai->aiming) {
        if (RACER_INFO(obj)->pellets > 0) {
            RACER_INFO(obj)->flags |= ITEMF_USE;
        } else {
            ai->aiming = 0;
            ai->riseMove = 0;
            ai->sideMove = 0;
            ai->riseTimer = 0x40;
            ai->sideTimer = 0x40;
        }
    }
}

/* Past the marked node the boss and the player change places */
static inline void boss_change_places(struct Object *obj, struct BossAi *ai)
{
    const struct AiPathNode *node;

    if (ai->passNode == -1)
        return;
    node = &gCompBossPathNodes[ai->passNode];
    if (CROSSED(obj, node)) {
        ai->passNode = -1;
        if (RACER_INFO(obj)->state == 3) {
            RACER_INFO(obj)->state = 4;
            ai->dashSpeed = 0x5C8;
            ai->dashAccel = -7;
            ai->dashTimer = 0;
            ai->riseTimer = 0x40;
            ai->riseMove = 0;
            RACER_INFO(obj)->item = ITEM_NONE;
        } else if (RACER_INFO(obj)->state == 1) {
            RACER_INFO(obj)->state = 2;
            ai->passTimer = 0;
            ai->passStep = 1;
            RACER_INFO(obj)->item = ITEM_BOSS_SHOT;
            ai->riseMove = 0;
            ai->riseTimer = 0x40;
            if (ai->aiming == 1) {
                ai->aiming = 0;
                ai->riseMove = 0;
                ai->sideMove = 0;
                ai->riseTimer = 0x40;
                ai->sideTimer = 0x40;
            }
        }
    }
}

static inline void boss_glide(struct BossAi *ai, s32 heading, s32 step)
{
    s32 angle = (s16)heading;

    ai->x += (s16)sin_fx(angle) * step >> 12;
    ai->z += (s16)cos_fx(angle) * step >> 12;
}

struct Pos16 {
    s16 x, y, z;
};

/* States: 0 before the start, 1 behind the player, 2 overtakes, 3 ahead, 4 drops back */
void act_comp_boss(struct Object *obj)
{
    struct BossAi *ai = &gBossAi;
    s32 step, angle, sin, cos;

    switch (RACER_INFO(obj)->state) {
    case -1:
        racer_setup_sprite(obj);
        ai->engineState = 1;
        RACER_INFO(obj)->state = 0;
        break;
    case 0:
        ai->speed = 0x10000;
        boss_glide(ai, ai->heading, 0xB90);
        ai->pathPosX = ai->x;
        ai->pathPosY = ai->y;
        ai->pathPosZ = ai->z;
        obj->yaw = 0;
        obj->pitch = ai->heading;
        obj->roll = 0;
        ((s16 *)&RACER_INFO(obj)->bankAndNose)[0] = 0;
        ((s16 *)&RACER_INFO(obj)->bankAndNose)[1] = 0;
        RACER_INFO(obj)->flightHeading = ai->heading;
        if (gRaceFlags & 2)
            RACER_INFO(obj)->state = 3;
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        boss_follow_path(obj, ai);
        boss_move_sideways(obj, ai);
        if (RACER_INFO(obj)->state == 4) {
            if (ai->dashAccel < 0) {
                ai->dashTimer += 2;
                if (ai->dashTimer >= 0x40) {
                    ai->dashAccel = -ai->dashAccel;
                    ai->dashTimer = 0x40;
                }
            } else if (ai->dashAccel > 0) {
                ai->dashTimer -= 2;
                if (ai->dashTimer <= 0) {
                    RACER_INFO(obj)->state = 1;
                    ai->dashSpeed = 0x5C8;
                    ai->dashAccel = 0;
                    ai->dashTimer = 0;
                }
            }
            step = ai->dashSpeed + ai->dashSpeed + ai->dashAccel * 2;
            ai->dashSpeed += ai->dashAccel * 2;
            angle = (s16)ai->heading;
            cos = (s16)cos_fx(angle);
            sin = (s16)sin_fx(angle);
            ai->x += sin * step >> 12;
            ai->z += cos * step >> 12;
        } else if (RACER_INFO(obj)->state == 2) {
            if (ai->passStep > 0) {
                ai->passTimer += 2;
                if (ai->passTimer >= 0x40) {
                    ai->passStep = -1;
                    ai->passTimer = 0x40;
                }
            } else if (ai->passStep < 0) {
                ai->passTimer -= 2;
                if (ai->passTimer <= 0) {
                    RACER_INFO(obj)->state = 3;
                    ai->passStep = 0;
                    ai->passTimer = 0;
                }
            }
            boss_weave(obj, ai);
        } else {
            boss_weave(obj, ai);
        }
        if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_HIT)))
            boss_spin(obj, ai);
        else if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_BEATEN)))
            boss_fall(obj, ai);
        else
            boss_move_up_down(obj, ai);
        boss_shake(obj, ai);
        break;
    }
    if (!(RACER_INFO(obj)->flags & RACER_ON_ROUTE)) {
        obj->startX = obj->x;
        obj->startY = obj->y;
        obj->startZ = obj->z;
    }
    obj->prevX = obj->x;
    obj->prevY = obj->y;
    obj->prevZ = obj->z;
    obj->x = gBossAi.pathPosX;
    obj->y = gBossAi.pathPosY;
    obj->z = gBossAi.pathPosZ;
    obj->speedX = obj->x - obj->prevX;
    obj->speedY = obj->y - obj->prevY;
    obj->speedZ = obj->z - obj->prevZ;
    obj_update_sweep_box(obj);
    if (obj->y < 0 && bit_get(obj->flags, OBJ_DRAW))
        obj_remove_draw(obj);
    else if (obj->y > 0 && !bit_get(obj->flags, OBJ_DRAW))
        obj_add_draw(obj);
    obj->yaw = ai->nose + ai->unkE8[1] + ai->shakeYaw;
    obj->pitch = ai->heading + ai->turn + ai->shakePitch;
    obj->roll = ai->bank + ai->shakeRoll;
    ((struct Pos16 *)&RACER_INFO(obj)->bankAndNose)->x = 0;
    ((struct Pos16 *)&RACER_INFO(obj)->bankAndNose)->y = 0;
    ((struct Pos16 *)&RACER_INFO(obj)->bankAndNose)->z = ai->heading;
    RACER_INFO(obj)->bobPhase += ai->speed << 12 >> 16;
    RACER_INFO(obj)->bobPhaseY += ai->speed << 11 >> 16;
    if (RACER_INFO(obj)->flags & RACER_SHAKE) {
        if ((s16)(RACER_INFO(obj)->hitShakeTimer - 2) <= 0) {
            RACER_INFO(obj)->hitShakeTimer = 0;
            RACER_INFO(obj)->flags &= ~RACER_SHAKE;
            ai->hitTimer = 0;
        } else {
            RACER_INFO(obj)->hitShakeTimer -= 2;
        }
    }
    if (RACER_INFO(obj)->flags & RACER_FLASH)
        racer_flash_update(obj);
    boss_engine_sound(obj, ai);
    if ((u32)gGameSetup.phase > 6)
        boss_orders(obj, ai);
    if (weaponbossManager(obj)) {
        if (RACER_INFO(obj)->state == 3)
            RACER_INFO(obj)->item = ITEM_BOSS_SHOT;
        else
            RACER_INFO(obj)->item = ITEM_NONE;
    }
    RACER_INFO(obj)->isAudible = 0;
    boss_change_places(obj, ai);
}

/* Hit by a zinger; 1 when it spins */
s32 boss_take_hit(struct Object *obj, s32 attacker, s32 damage)
{
    s32 i;
    struct BossAi *ai = &gBossAi;
    s32 factor;
    s32 result = 0;

    if (!(RACER_INFO(obj)->flags & (RACER_HIT | RACER_HIT_SPIN | RACER_INVINCIBLE | RACER_BEATEN))) {
        i = 0;
        switch (gGameSetup.course - 0x20) {
        case 0:
            i = 0;
            break;
        case 3:
            i = 3;
            break;
        case 2:
            i = 2;
            break;
        case 4:
            i = 4;
            break;
        case 5:
            i = 5;
            break;
        case 6:
            i = 6;
            break;
        case 1:
            i = 1;
            break;
        case 7:
            i = 7;
            break;
        }
        factor = gBossDamageFactor[i];
        BOSS_HEALTH(obj) -= damage * factor >> 12;
        if (BOSS_HEALTH(obj) <= 0) {
            RACER_INFO(obj)->flags |= RACER_BEATEN;
            ai->spinSpeed = 0;
            ai->hitSpeed = 0;
            ai->spin = 0;
            ai->climb = 0;
            ai->engineState = 7;
        } else {
            RACER_INFO(obj)->flags |= RACER_HIT;
            ai->spinSpeed = -15;
            ai->hitSpeed = ai->climb;
            ai->spin = 0;
            ai->engineState = 7;
            ai->riseTimer = 0x40;
            ai->climb = 0;
            ai->riseMove = 0;
            result = 1;
        }
    }
    return result;
}

/* It starts at the end of the path's list of nodes */
void init_comp_boss(struct Object *obj)
{
    struct BossAi *ai = &gBossAi;
    const struct AiPathNode *a, *b, *c, *d;
    const struct CharInfo *info;
    struct RacerInfo *data;
    s32 node, i;

    obj->flags = 1;
    info = racer_init_character(obj);
    node = gCompBossPathHeader;
    a = &gCompBossPathNodes[node];
    node = boss_choose_next_node(obj, ai, node);
    b = &gCompBossPathNodes[node];
    node = boss_choose_next_node(obj, ai, node);
    c = &gCompBossPathNodes[node];
    node = boss_choose_next_node(obj, ai, node);
    d = &gCompBossPathNodes[node];
    ai->pathX[0] = a->x << 8;
    ai->pathX[1] = b->x << 8;
    ai->pathX[2] = c->x << 8;
    ai->pathX[3] = d->x << 8;
    ai->pathY[0] = boss_node_height(obj, ai, a);
    ai->pathY[1] = boss_node_height(obj, ai, b);
    ai->pathY[2] = boss_node_height(obj, ai, c);
    ai->pathY[3] = boss_node_height(obj, ai, d);
    ai->pathZ[0] = a->z << 8;
    ai->pathZ[1] = b->z << 8;
    ai->pathZ[2] = c->z << 8;
    ai->pathZ[3] = d->z << 8;
    ai->pathFirst = 0;
    ai->passNode = -1;
    ai->node = node;
    obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    ai->x = obj->x;
    ai->y = obj->y;
    ai->z = obj->z;
    ai->pathPosX = obj->x;
    ai->pathPosY = obj->y;
    ai->pathPosZ = obj->z;
    data = RACER_INFO(obj);
    data->state = -1;
    BOSS_HEALTH(obj) = 0x10000;
    data->engineSfx = -1;
    ai->engineSample = info->engineSample;
    ai->rollSample = info->rollSample;
    ai->engineState = 0;
    ai->maxVolume = info->maxVolume;
    ai->maxVolume2 = info->maxVolume2;
    data->item = ITEM_BOSS_SHOT;
    obj->pitch = data->heading;
    ((struct BossPlane *)data)->heading2 = data->heading;
    ((struct BossPlane *)data)->x = obj->x;
    ((struct BossPlane *)data)->y = obj->y;
    ((struct BossPlane *)data)->z = obj->z;
    RACER_ITEMS(obj)->pellets = 0;
    ai->heading = data->heading;
    ai->shotWrite = 0;
    ai->shotRead = 0;
    for (i = 0; i < 10; i++)
        ai->shotNodes[i] = -1;
    ai->aimWrite = 0;
    ai->aimRead = 0;
    for (i = 0; i < 10; i++)
        ai->aimNodes[i] = -1;
    ai->turnFactor = info->turnFactor;
    ai->turnAccel = info->turnAccel;
    ai->levelAccel = info->levelAccel;
    ai->climbValues[0] = info->climbSpeed;
    ai->climbValues[1] = info->climbAccel;
    ai->climbValues[2] = info->riseAccel;
    ai->maxY = info->maxY;
    ai->minY = info->minY;
    ai->climbSpeed = info->climbSpeed;
    ai->diveSpeed = info->diveSpeed;
    ai->climbAccel = info->climbAccel;
    ai->diveAccel = info->diveAccel;
    ai->riseAccel = info->riseAccel;
    ai->sinkAccel = info->sinkAccel;
}

void react_comp_boss(struct Object *obj, struct Object *other)
{
    switch (other->class) {
    case 0x15:
        boss_take_hit(obj, YELLOW_ZINGER(other)->owner, 0x2666);
        break;
    case 0x16:
        boss_take_hit(obj, RED_ZINGER(other)->owner, 0x2666);
        break;
    case 0x2B:
        boss_on_hit(obj, other);
        break;
    }
}
