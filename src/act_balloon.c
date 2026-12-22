/* Balloons of the time trial laps: popping one switches on a booster */
#include "object.h"
#include "main.h"
#include "animation.h"
#include "gamesfx.h"

struct BalloonData {
    /* 00 */ s32 state;         /* 0 hidden, 1 there, 2 goes away, 3 pops */
    /* 04 */ s32 scale;
    /* 08 */ s32 unk8;
    /* 0C */ s32 radius;
    /* 10 */ s32 near;          /* a player is */
    /* 14 */ s32 nearness;
    /* 18 */ s32 unk18;
    /* 1C */ s32 x;
    /* 20 */ s32 y;
    /* 24 */ s32 z;
    /* 28 */ s32 unk28;
    /* 2C */ s32 unk2C;
    /* 30 */ s32 unk30;
    /* 34 */ s32 unk34;
    /* 38 */ s32 unk38;
    /* 3C */ s32 unk3C;
    /* 40 */ s32 unk40[3];
    /* 4C */ s32 booster;       /* id */
    /* 50 */ s32 kind;          /* 0 blue booster, 1 autopilot booster */
    /* 54 */ s32 laps;          /* a bit for each lap in which the balloon is there */
    /* 58 */ s32 lapsShown;
};

/* Object.data of a shot */
struct ShotData {
    s32 unk0[2];
    s32 racer;
};

#define DATA(obj) ((struct BalloonData *)(obj)->data)

void booster_blue_set(s32 id, s32 racer);
void booster_autopilot_set(s32 id, s32 racer);

void balloon_pop_sfx(void *arg)
{
    gamesfx_play(0xE3, 127, 0x10000, 1, -1, 0);
}

void react_balloon(struct Object *obj, struct Object *other)
{
    if (other->class == 0x2B) {
        struct Object *racer;
        s32 sprite;

        obj_destroy_sprite(obj);
        if (DATA(obj)->kind == 0)
            sprite = 0x76;
        else if (DATA(obj)->kind == 1)
            sprite = 0x78;
        else
            sprite = -1;
        obj_setup_sprite(obj, sprite, SETUP_OWN_ANIM | SETUP_ANIM | SETUP_PALETTE);
        gSprites[obj->sprite].scale = DATA(obj)->scale;
        DATA(obj)->state = 3;
        obj_remove_vector_hit(obj);
        switch (DATA(obj)->kind) {
        case 0:
            racer = gRacerObjects[((struct ShotData *)other->data)->racer];
            booster_blue_set(DATA(obj)->booster, ((struct RacerData *)racer->data)->racer);
            gamesfx_play(0xF9, 127, 0x10000, 1, -1, 0);
            break;
        case 1:
            racer = gRacerObjects[((struct ShotData *)other->data)->racer];
            booster_autopilot_set(DATA(obj)->booster, ((struct RacerData *)racer->data)->racer);
            if (((struct RacerData *)racer->data)->racer == gLocalPlayerIndex)
                gamesfx_play_at_endcb(balloon_pop_sfx, obj, 0xF9, 127, 0x10000, 1, -1, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0xF9, 127, 0x10000, 1, -1, 0);
            break;
        }
    }
}
