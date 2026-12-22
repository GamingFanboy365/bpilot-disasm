/* The hoop above the start: seven balls on an arc */
#include "object.h"
#include "main.h"

struct HoopInfo {
    u8 class;
    u16 angle;
};

/* Sets a sprite relative to the object and goes on to the next one */
#define HOOP_BALL(image, dx, dy, dz, size)                      \
    gSprites[sprite].gfx = gSpriteTable[image].gfx;             \
    gSprites[sprite].palette = gSpriteTable[image].palette;     \
    gSprites[sprite].x = dx;                                    \
    gSprites[sprite].y = dy;                                    \
    gSprites[sprite].z = dz;                                    \
    gSprites[sprite].scale = size;                              \
    sprite = gSpriteNext[sprite]

void init_starthoop(struct Object *obj)
{
    s32 sine, cosine, sprite;

    obj->flags = 1;
    obj->pitch = ((const struct HoopInfo *)obj->level->info)->angle;
    sine = (s16)sin_fx(obj->pitch);
    cosine = (s16)cos_fx(obj->pitch);
    obj->sprite = spr_get_info(7);
    sprite = obj->sprite;
    HOOP_BALL(41, 0, 32, 0, 0x50);
    HOOP_BALL(42, 14 * cosine >> 12, 30, 14 * sine >> 12, 0x38);
    HOOP_BALL(42, -(14 * cosine >> 12), 30, -(14 * sine >> 12), 0x38);
    HOOP_BALL(42, 22 * cosine >> 12, 22, 22 * sine >> 12, 0x38);
    HOOP_BALL(42, -(22 * cosine >> 12), 22, -(22 * sine >> 12), 0x38);
    HOOP_BALL(42, 30 * cosine >> 12, 11, 30 * sine >> 12, 0x38);
    HOOP_BALL(42, -(30 * cosine >> 12), 11, -(30 * sine >> 12), 0x38);
    obj_add_draw(obj);
}
