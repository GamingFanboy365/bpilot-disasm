/* A place of the starting grid: puts the racer there that starts from it. The prototype has a table of racers by
 * place, the others search for the racer. */
#include "racer.h"

/* LevelObject.info */
struct StartPosInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 place;
    /* 02 */ u8 angle;
    /* 04 */ s32 reverse;       /* for the course flown backwards */
};

#define START_POS(obj) ((const struct StartPosInfo *)(obj)->level->info)

s32 ghost_exists(void);

static inline void place_racer(struct Object *racer, struct Object *obj)
{
    s32 angle;

    RACER_INFO(racer)->pitch = 0;
    angle = 128 - START_POS(obj)->angle;
    RACER_INFO(racer)->heading = angle << 8;
    RACER_INFO(racer)->lean = 0;
    racer->y = obj->y;
    if (gGameSetup.mode == 3) {
        racer->x = obj->x - ((s16)sin_fx((s16)(angle << 8)) * 0x56B80 >> 12);
        racer->z = obj->z - ((s16)cos_fx((s16)(angle << 8)) * 0x56B80 >> 12);
    } else {
        racer->x = obj->x - ((s16)sin_fx((s16)(angle << 8)) * 0x2FDA0 >> 12);
        racer->z = obj->z - ((s16)cos_fx((s16)(angle << 8)) * 0x2FDA0 >> 12);
    }
}

void init_start_pos(struct Object *obj)
{
    struct Object *racer;
    s32 i, ghost, used;

    if (START_POS(obj)->place < gGameSetup.racerCount
     && ((gGameSetup.variant == 0 && START_POS(obj)->reverse == 0)
      || (gGameSetup.variant == 1 && START_POS(obj)->reverse == 1))) {
        used = 1;
        ghost = 0;
#ifdef VERSION_PROTO
        i = gGameSetup.startPlace[START_POS(obj)->place];
#else
        for (i = 0; gGameSetup.startPlace[i] != START_POS(obj)->place; i++)
            ;
#endif
        racer = gRacerObjects[i];
        if (gGameSetup.mode == 3) {
            if (i < gRacePlayerCount)
                racer->class = CLASS_BATTLE_PLAYER;
            else
                racer->class = CLASS_BATTLE_COMPUTER;
        } else if (gGameSetup.mode == 1) {
            /* time trial: the player, and the ghost in the same place */
            if (i == 0) {
                racer->class = CLASS_PLAYER;
                if (ghost_exists())
                    ghost = 1;
            } else {
                used = 0;
            }
        } else {
            if (i < gRacePlayerCount)
                racer->class = CLASS_PLAYER;
            else
                racer->class = CLASS_COMPUTER;
        }
        if (used) {
            RACER_INFO(racer)->index = i;
            RACER_INFO(racer)->isGhost = 0;
            place_racer(racer, obj);
            obj_initialise(racer, 2);
            if (ghost) {
                racer = gRacerObjects[i + 1];
                racer->class = CLASS_PLAYER;
                RACER_INFO(racer)->index = i + 1;
                RACER_INFO(racer)->isGhost = 1;
                place_racer(racer, obj);
                obj_initialise(racer, 2);
            }
        }
    }
    obj_free(obj);
}
