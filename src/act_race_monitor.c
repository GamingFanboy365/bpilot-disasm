/* The object that watches over a race; the path of the blue zinger; scenery that moves now and then */
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"
#include "act_race_monitor.h"

struct ZingerData {
    /* 00 */ s32 unk0[2];
    /* 08 */ s32 racer;
    /* 0C */ s32 target;
    /* 10 */ s32 unk10[4];
    /* 20 */ s32 node;
    /* 24 */ s32 unk24[3];
    /* 30 */ s32 progress;
    /* 34 */ s32 unk34[5];
    /* 48 */ s32 x[4];          /* points of the curve that is followed */
    /* 58 */ s32 z[4];
    /* 68 */ s32 nextNode;
    /* 6C */ s32 unk6C;
    /* 70 */ s32 unk70;
};

/* LevelObject.info */
struct RandomInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 sprite;
    /* 02 */ u16 scale;
};

struct RandomData {
    /* 00 */ s32 state;         /* 0 set the timer, 1 wait, 2 moving */
    /* 04 */ s32 timer;
};

extern void destroy_blue_zinger(struct Object *obj, s32 unk);

/* Not 0 when it is level with the racer it is after */
s32 racemonitorBlueZingerProgress(struct Object *obj)
{
    s32 target = gGameSetup.ranking.order[0];
    struct ZingerData *data = obj->data;
    s32 reached = 0;
    s32 distance;

    if (data->racer != target) {
        distance = ((struct RacerData *)gRacerObjects[target]->data)->progress - data->progress;
        if (distance < 0) {
            destroy_blue_zinger(obj, 0);
        } else if ((u32)distance <= 1) {
            data->target = target;
            reached = 1;
        }
    }
    return reached;
}

void init_random(struct Object *obj)
{
    struct RandomData *data;

    obj->flags = 1;
    data = obj->data;
    data->state = 0;
    data->timer = 0;
    obj_setup_sprite(obj, ((const struct RandomInfo *)obj->level->info)->sprite, SETUP_PALETTE);
    gSprites[obj->sprite].scale = ((const struct RandomInfo *)obj->level->info)->scale << 2;
}

void act_random(struct Object *obj)
{
    struct RandomData *data = obj->data;
    const u8 *script;
    s32 sprite;

    switch (data->state) {
    case 0:
        data->state = 1;
        data->timer = (rng_a_u16() >> 11) + 32;
        break;
    case 1:
        if (data->timer > 0) {
            data->timer--;
        } else {
            sprite = obj->sprite;
            script = gSpriteTable[((const struct RandomInfo *)obj->level->info)->sprite].anim;
            if (script) {
                anim_get(sprite, (s32)obj, script);
                ((struct RandomData *)obj->data)->state = 2;
            }
        }
        break;
    case 2:
        sprite = obj->sprite;
        if (gAnims[gSprites[sprite].anim & 0x7FFF].flags & 1) {
            data->state = 0;
            spr_release_anim(sprite);
        }
        break;
    }
}
