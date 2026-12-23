/* Glowbos, balloons in Diddy Kong Pilot: shooting one switches on a booster. Purple for the blue ones, green for the autopilot */
#ifdef VERSION_PROTO
#define gamesfx_play_at_endcb gamesfx_play_endcb
#endif
#include "object.h"
#include "main.h"
#include "animation.h"
#include "gamesfx.h"

/* Numbers of unlocks and of the balloons' sprites: one lower in the prototype */
#ifdef VERSION_PROTO
#define BALLOON_UNLOCK(n) ((n) - 1)
#define SPRITE_BALLOON_POP 0x75
#else
#define BALLOON_UNLOCK(n) (n)
#define SPRITE_BALLOON_POP 0x76
#endif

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

/* Object.data of a shot */
struct ShotData {
    s32 unk0[2];
    s32 racer;
};

#define INFO(obj) ((const struct BalloonInfo *)(obj)->level->info)
#define DATA(obj) ((struct BalloonData *)(obj)->data)

s32 is_unlocked(s32 id);
void booster_blue_set(s32 id, s32 racer);
void booster_autopilot_set(s32 id, s32 racer);

void init_balloon(struct Object *obj)
{
    struct BalloonData *data;
    s32 unlocked = 0;

    switch (gRaceParams.mode) {
    case 1:
    case 5:
        if ((is_unlocked(BALLOON_UNLOCK(155)) && INFO(obj)->kind == 1) || (is_unlocked(BALLOON_UNLOCK(156)) && INFO(obj)->kind == 0))
            unlocked = 1;
        break;
    case 2:
    case 7:
        if ((is_unlocked(BALLOON_UNLOCK(157)) && INFO(obj)->kind == 1) || (is_unlocked(BALLOON_UNLOCK(158)) && INFO(obj)->kind == 0))
            unlocked = 1;
        break;
    case 3:
        if ((is_unlocked(BALLOON_UNLOCK(159)) && INFO(obj)->kind == 1) || (is_unlocked(BALLOON_UNLOCK(160)) && INFO(obj)->kind == 0))
            unlocked = 1;
        break;
    }
    if (!unlocked || !((gGameSetup.variant == 0 && INFO(obj)->present == 1)
                       || (gGameSetup.variant == 1 && INFO(obj)->present2 == 1))) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    data = obj->data;
    data->state = 0;
    data->scale = 128;
    data->unk8 = 48;
    data->radius = 10;
    data->booster = INFO(obj)->booster;
    data->kind = INFO(obj)->kind;
    if (INFO(obj)->laps[0])
        data->laps |= 1 << 0;
    if (INFO(obj)->laps[1])
        data->laps |= 1 << 1;
    if (INFO(obj)->laps[2])
        data->laps |= 1 << 2;
}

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
            sprite = SPRITE_BALLOON_POP;
        else if (DATA(obj)->kind == 1)
            sprite = SPRITE_BALLOON_POP + 2;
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
#ifdef VERSION_PROTO
            if (((struct RacerData *)racer->data)->racer == gLocalPlayerIndex)
                gamesfx_play_at_endcb(balloon_pop_sfx, obj, 0xF9, 127, 0x10000, 1, -1, 0);
            else
                gamesfx_play_at(obj->x, obj->y, obj->z, 0xF9, 127, 0x10000, 1, -1, 0);
#else
            gamesfx_play(0xF9, 127, 0x10000, 1, -1, 0);
#endif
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
