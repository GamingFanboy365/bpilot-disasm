/* Scenery, and hiding the messages while the race is paused */
#include "object.h"
#include "main.h"

/* LevelObject.info of scenery */
struct StaticInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 sprite;
    /* 02 */ u16 scale;         /* 0: 0xC0 */
    /* 04 */ u8 hitbox;         /* 1 sphere, 2 column */
    /* 05 */ u8 radius;
    /* 06 */ u8 height;
};

void init_static(struct Object *obj)
{
    s32 scale;
    const struct StaticInfo *info;

    if (race_flag_get(RACE_FADING)) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    info = (const struct StaticInfo *)obj->level->info;
    scale = info->scale;
    if (scale == 0)
        scale = 0x30;
    obj_setup_sprite(obj, info->sprite, SETUP_PALETTE | SETUP_ANIM);
    gSprites[obj->sprite].scale = scale << 2;
    info = (const struct StaticInfo *)obj->level->info;
    switch (info->hitbox) {
    case 1:
        obj_set_hitbox(obj, info->radius << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
        obj_add_static_hit(obj);
        break;
    case 2:
        obj_set_hitbox(obj, info->radius << 8, info->height << 8, 0, 1 << OBJ_HIT_COLUMN);
        obj_add_static_hit(obj);
        break;
    }
}

void react_static(struct Object *obj, struct Object *other)
{
}

void react_palmtree(struct Object *obj, struct Object *other)
{
}

void react_lava_flame(struct Object *obj, struct Object *other)
{
    switch (other->class) {
    case 1:
    case 2:
        other->verticalSpeed += 0x60;
        other->forwardSpeed -= 0x50;
        if (other->forwardSpeed < 0)
            obj->forwardSpeed = 0;
    }
}

void hud_messages_hide(void)
{
    struct Object *obj;

    obj = obj_find_class(13);
    if (obj && obj->flags & 1 << OBJ_DRAW)
        obj_remove_draw(obj);
    obj = obj_find_class(31);
    if (obj && obj->flags & 1 << OBJ_DRAW)
        obj_remove_draw(obj);
    obj = obj_find_class(29);
    if (obj && obj->flags & 1 << OBJ_DRAW)
        obj_remove_draw(obj);
    obj = obj_find_class(28);
    if (obj && obj->flags & 1 << OBJ_DRAW)
        obj_remove_draw(obj);
#ifndef VERSION_PROTO
    obj = obj_find_class(66);
    if (obj && obj->flags & 1 << OBJ_DRAW)
        obj_remove_draw(obj);
#endif
}

void hud_messages_show(void)
{
    struct Object *obj;

    obj = obj_find_class(13);
    if (obj && ((u16 *)obj->data)[1] == 2)
        obj_add_draw(obj);
    obj = obj_find_class(31);
    if (obj && !(obj->flags & 1 << OBJ_DRAW))
        obj_add_draw(obj);
    obj = obj_find_class(29);
    if (obj && !(obj->flags & 1 << OBJ_DRAW))
        obj_add_draw(obj);
    obj = obj_find_class(28);
    if (obj && !(obj->flags & 1 << OBJ_DRAW))
        obj_add_draw(obj);
}

/* The marks of the racers on the map */
const u16 *minimap_marker_palette(s32 character)
{
    const u16 *result;

    switch (character) {
    default:
        result = NULL;
        break;
    case 0:
    case 8:
        result = gSpriteTable[157].palette;
        break;
    case 1:
        result = gSpriteTable[155].palette;
        break;
    case 2:
        result = gSpriteTable[156].palette;
        break;
    case 3:
        result = gSpriteTable[162].palette;
        break;
    case 4:
        result = gSpriteTable[161].palette;
        break;
    case 5:
        result = gSpriteTable[154].palette;
        break;
    case 6:
        result = gSpriteTable[160].palette;
        break;
    case 7:
        result = gSpriteTable[158].palette;
        break;
    }
    return result;
}

const void *minimap_marker_gfx(s32 character)
{
    const void *result;

    switch (character) {
    default:
        result = NULL;
        break;
    case 0:
    case 8:
        result = gSpriteTable[157].gfx;
        break;
    case 1:
        result = gSpriteTable[155].gfx;
        break;
    case 2:
        result = gSpriteTable[156].gfx;
        break;
    case 3:
        result = gSpriteTable[162].gfx;
        break;
    case 4:
        result = gSpriteTable[161].gfx;
        break;
    case 5:
        result = gSpriteTable[154].gfx;
        break;
    case 6:
        result = gSpriteTable[160].gfx;
        break;
    case 7:
        result = gSpriteTable[158].gfx;
        break;
    }
    return result;
}

/* The same for computer racers */
const void *minimap_marker_gfx_2(s32 character)
{
    const void *result;

    switch (character) {
    default:
        result = NULL;
        break;
    case 0:
    case 8:
        result = gSpriteTable[167].gfx;
        break;
    case 1:
        result = gSpriteTable[165].gfx;
        break;
    case 2:
        result = gSpriteTable[166].gfx;
        break;
    case 3:
        result = gSpriteTable[172].gfx;
        break;
    case 4:
        result = gSpriteTable[171].gfx;
        break;
    case 5:
        result = gSpriteTable[164].gfx;
        break;
    case 6:
        result = gSpriteTable[170].gfx;
        break;
    case 7:
        result = gSpriteTable[168].gfx;
        break;
    }
    return result;
}
