/* Lightning strikes the other racers */
#include "racer.h"
#include "weapon.h"

extern vu32 gRaceFlags;         /* bit 12: the palette is white */
extern vu32 gPalDirty;
extern s32 boss_take_hit(struct Object *obj, s32 attacker, s32 damage);

/* Object.data */
struct Lightning {
    /* 00 */ s32 state;
    /* 04 */ s32 timer;
    /* 08 */ s32 owner;
    /* 0C */ s32 struck[3];     /* sounds of the three flashes started */
};
#define LIGHTNING(obj) ((struct Lightning *)(obj)->data)

void weapon_cast_lightning(struct Object *obj)
{
    struct Object *lightning = obj_new(0x24);

    LIGHTNING(lightning)->owner = RACER_INFO(obj)->index;
    obj_initialise(lightning, 0);
}

void init_lightning(struct Object *obj)
{
    obj->flags = 1;
}
