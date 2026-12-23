/* A Glowbo (a balloon in Diddy Kong Pilot): comes, stands still, goes and pops */
#include "object.h"
#include "main.h"
#include "animation.h"

struct BalloonInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 kind;           /* 0 blue booster, 1 autopilot booster */
    /* 04 */ s32 unk4;
    /* 08 */ s32 laps[3];       /* there in lap 1, 2, 3 */
    /* 14 */ u16 unk14;
    /* 16 */ u16 returns;
    /* 18 */ u16 booster;
    /* 1C */ s32 present;       /* in sky 0 */
    /* 20 */ s32 present2;      /* in sky 1 */
};

struct BalloonData {
    /* 00 */ s32 state;         /* 0 hidden, 1 there, 2 goes away, 3 pops */
    /* 04 */ s32 scale;
    /* 08 */ s32 unk8;          /* only set, to 48 */
    /* 0C */ s32 radius;
    /* 10 */ s32 near;          /* a player is */
    /* 14 */ s32 nearness;
    /* 18 */ s32 swayTime;      /* the sway is left from Diddy Kong Pilot: set here, but nothing moves the balloon */
    /* 1C */ s32 x;
    /* 20 */ s32 y;
    /* 24 */ s32 z;
    /* 28 */ s32 swayX;         /* how far */
    /* 2C */ s32 swayY;
    /* 30 */ s32 swayZ;
    /* 34 */ s32 swaySpeedX;    /* angle a step; sine for x and y, cosine for z */
    /* 38 */ s32 swaySpeedY;
    /* 3C */ s32 swaySpeedZ;
    /* 40 */ s32 unk40[3];
    /* 4C */ s32 booster;       /* id */
    /* 50 */ s32 kind;          /* 0 blue booster, 1 autopilot booster */
    /* 54 */ s32 laps;          /* a bit for each lap in which the balloon is there */
    /* 58 */ s32 lapsShown;
};

#ifdef VERSION_PROTO
#define SPRITE_BLUE 0x74
#define SPRITE_AUTOPILOT 0x76
#else
#define SPRITE_BLUE 0x75
#define SPRITE_AUTOPILOT 0x77
#endif

#define INFO(obj) ((const struct BalloonInfo *)(obj)->level->info)
#define DATA(obj) ((struct BalloonData *)(obj)->data)

struct Position {
    s32 x;
    s32 y;
    s32 z;
};
#define PREV(obj) ((struct Position *)&(obj)->prevX)

void act_balloon(struct Object *obj)
{
    s32 i, bit, near, nearest, distance, dx, dz, count, shown;
    s32 lap, sprite, gone;
    struct Object *racer;

    switch (DATA(obj)->state) {
    case 0:
        bit = 0; shown = 0;
        if (gGameSetup.mode == 0 || gGameSetup.mode == 1 || gGameSetup.mode == 2) {
            racer = gRacerObjects[gLocalPlayerIndex];
            lap = ((struct RacerData *)racer->data)->lap;
            if (lap > 0) {
                bit = 1 << (lap - 1);
                if ((DATA(obj)->laps & bit) && !(DATA(obj)->lapsShown & bit))
                    shown = 1;
            }
        } else if (gGameSetup.mode == 4 || gGameSetup.mode == 5) {
            for (i = 0; i < gRacePlayerCount; i++) {
                racer = gRacerObjects[i];
                lap = ((struct RacerData *)racer->data)->lap;
                if (lap > 0) {
                    bit = 1 << (lap - 1);
                    if ((DATA(obj)->laps & bit) && !(DATA(obj)->lapsShown & bit)) {
                        shown = 1;
                        i = gRacePlayerCount;
                    }
                }
            }
        }
        if (shown && !DATA(obj)->near) {
            obj->x = obj->level->x << 8;
            obj->y = 0;
            obj->z = obj->level->z << 8;
            DATA(obj)->swayTime = 0;
            if (DATA(obj)->kind == 0) {
                DATA(obj)->x = obj->x;
                DATA(obj)->y = obj->y;
                DATA(obj)->z = obj->z;
                DATA(obj)->swayX = 8;
                DATA(obj)->swayY = 0;
                DATA(obj)->swayZ = 8;
                DATA(obj)->swaySpeedX = 256;
                DATA(obj)->swaySpeedY = 0;
                DATA(obj)->swaySpeedZ = 192;
                sprite = SPRITE_BLUE;
            } else if (DATA(obj)->kind == 1) {
                DATA(obj)->x = obj->x;
                DATA(obj)->y = obj->y;
                DATA(obj)->z = obj->z;
                DATA(obj)->swayX = 16;
                DATA(obj)->swayY = 0;
                DATA(obj)->swayZ = 16;
                DATA(obj)->swaySpeedX = 512;
                DATA(obj)->swaySpeedY = 0;
                DATA(obj)->swaySpeedZ = 384;
                sprite = SPRITE_AUTOPILOT;
            } else {
                DATA(obj)->x = obj->x;
                DATA(obj)->y = obj->y;
                DATA(obj)->z = obj->z;
                DATA(obj)->swayX = 0;
                DATA(obj)->swayY = 0;
                DATA(obj)->swayZ = 0;
                DATA(obj)->swaySpeedX = 0;
                DATA(obj)->swaySpeedY = 0;
                DATA(obj)->swaySpeedZ = 0;
                sprite = -1;
            }
            obj->speedX = 0;
            obj->speedY = 0;
            obj->speedZ = 0;
            obj_setup_sprite(obj, sprite, SETUP_ANIM | SETUP_PALETTE);
            gSprites[obj->sprite].scale = DATA(obj)->scale;
            obj_set_hitbox(obj, DATA(obj)->radius << 8, 0, 0, 0x400);
            obj_add_vector_hit(obj);
            DATA(obj)->state = 1;
            DATA(obj)->lapsShown |= bit;
        }
        break;
    case 1:
        gone = 0;
        if (gGameSetup.mode == 0 || gGameSetup.mode == 1 || gGameSetup.mode == 2) {
            racer = gRacerObjects[gLocalPlayerIndex];
            lap = ((struct RacerData *)racer->data)->lap;
            if (lap > 0) {
                bit = 1 << (lap - 1);
                if (!(DATA(obj)->laps & bit))
                    gone = 1;
            }
        } else if (gGameSetup.mode == 4 || gGameSetup.mode == 5) {
            count = 0;
            for (i = 0; i < gRacePlayerCount; i++) {
                racer = gRacerObjects[i];
                lap = ((struct RacerData *)racer->data)->lap;
                if (lap > 0) {
                    bit = 1 << (lap - 1);
                    if (!(DATA(obj)->laps & bit))
                        count++;
                }
            }
            if (count == gRacePlayerCount)
                gone = 1;
        }
        if (gone) {
            DATA(obj)->state = 2;
            obj_remove_vector_hit(obj);
        }
        break;
    case 2:
        obj_destroy_sprite(obj);
        DATA(obj)->state = 0;
        break;
    case 3:
        i = gSprites[obj->sprite].anim & 0x7FFF;
        gSprites[obj->sprite].scale += 12;
        if (gAnims[i].flags & 1) {
            if (INFO(obj)->returns == 0) {
                obj_free(obj);
            } else {
                obj_destroy_sprite(obj);
                DATA(obj)->state = 0;
            }
        }
        break;
    }
obj->startX = obj->x;
    obj->startY = obj->y;
    obj->startZ = obj->z;
    PREV(obj)->x = obj->x;
    PREV(obj)->y = obj->y;
    PREV(obj)->z = obj->z;
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
    obj_update_sweep_box(obj);
    if ((u32)DATA(obj)->state <= 1) {
        near = 0;
        nearest = 0x4000;
        for (i = 0; i < 8; i++) {
            racer = gRacerObjects[i];
            if (racer->class == CLASS_PLAYER) {
                dx = (racer->x - DATA(obj)->x) >> 8;
                dz = (racer->z - DATA(obj)->z) >> 8;
                distance = dx * dx + dz * dz;
                if (distance < nearest) {
                    near = 1;
                    nearest = distance;
                }
            }
        }
        if (near) {
            DATA(obj)->near = 1;
            DATA(obj)->nearness = 0x4000 - nearest;
        } else {
            DATA(obj)->near = 0;
            DATA(obj)->nearness = 0;
        }
    }
}
