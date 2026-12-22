/* The counter of jiggies and Cheato pages that slides in, counts and leaves */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"
#include "voxel_piece.h"

struct Object;

/* struct Object with the data of this class */
struct Counter {
    /* 00 */ s32 x;             /* 24.8 */
    /* 04 */ u8 unk4[0x24];
    /* 28 */ struct Piece *pieces;
    /* 2C */ u8 unk2C[0x10];
    /* 3C */ s32 type;
    /* 40 */ u8 unk40[0x10];
    /* 50 */ void (*update)(struct Counter *obj);
    /* 54 */ s32 value;
    /* 58 */ s32 target;
    /* 5C */ s32 stopX;
    /* 60 */ s32 timer;
    /* 64 */ char *text;
    /* 68 */ s32 stay;
};

#define COUNTER_JIGGIES 0x36
#define COUNTER_PAGES 0x37

extern const char gFmtCounter[];

extern void piece_add(struct Piece **list, s32 res, s32 a2);
extern void piece_destroy(struct Piece **list, struct Piece *piece);
extern struct Sprite *sprite_ptr(s32 id);
extern struct Counter *obj_create_hud(s32 type, s32 memflags, s32 x, s32 y);
extern void obj_kill(struct Counter *obj);
void counter_state_slide_in(struct Counter *obj);
void counter_state_count(struct Counter *obj);
void counter_state_hold(struct Counter *obj);
void counter_state_slide_out(struct Counter *obj);

void counter_obj_init(struct Counter *obj)
{
    s32 icon;

    obj->text = heap_alloc(0x100, 8);
    if (sprite_gfx_is_compressed(0x55) && !sprite_gfx_is_loaded(0x55))
        sprite_gfx_load(0x55);
    sprite_res_set_shared(0x55);
    obj->pieces->priority = 1;
    obj->pieces->layer = 4;
    obj->pieces->offsetX = 24;
    switch (obj->type) {
    case COUNTER_JIGGIES:
        obj->value = gSaveData.jiggies[gGameMode.cup][tt_class_index()];
        icon = 0x92;
        break;
    case COUNTER_PAGES:
        obj->value = gSaveData.cheatoPages;
        icon = 0x91;
        break;
    default:
        icon = -1;
        break;
    }
    piece_add(&obj->pieces, 0, 0);
    str_format(obj->text, gFmtCounter, obj->value);
    obj->pieces->next->sprite = sprite_ptr(text_create(obj->text, 2));
    obj->pieces->next->clipTop = -40;
    obj->pieces->next->clipLeft = -40;
    obj->pieces->next->clipRight = 40;
    obj->pieces->next->clipBottom = 40;
    obj->pieces->next->anim = 0;
    obj->pieces->next->frame = 0;
    obj->pieces->next->priority = obj->pieces->priority;
    obj->pieces->next->layer = 2;
    obj->pieces->next->seqPos = 0;
    obj->pieces->next->offsetX = 0;
    obj->pieces->next->offsetY = -8;
    if (sprite_gfx_is_compressed(icon) && !sprite_gfx_is_loaded(icon))
        sprite_gfx_load(icon);
    piece_add(&obj->pieces, icon, 0);
    obj->pieces->next->next->clipTop = -40;
    obj->pieces->next->next->clipLeft = -40;
    obj->pieces->next->next->clipRight = 40;
    obj->pieces->next->next->clipBottom = 40;
    obj->pieces->next->next->anim = 0;
    obj->pieces->next->next->frame = 0;
    obj->pieces->next->next->priority = obj->pieces->priority;
    obj->pieces->next->next->layer = 2;
    obj->pieces->next->next->seqPos = 0;
    obj->pieces->next->next->offsetY = 0;
    obj->stopX = (226 - gTextWidth) << 8;
    obj->update = counter_state_slide_in;
}

void counter_obj_update(struct Counter *obj)
{
    obj->update(obj);
}

void counter_obj_destroy(struct Counter *obj)
{
    piece_destroy(&obj->pieces, obj->pieces->next->next);
    piece_destroy(&obj->pieces, obj->pieces->next);
    heap_free(obj->text);
}

struct Counter *counter_obj_create(s32 type, s32 target, s32 stay)
{
    struct Counter *obj = obj_create_hud(type, 0, 270, 22);

    obj->target = target;
    obj->stay = stay;
    if (target < 10) {
        obj->pieces->next->next->offsetX = 12;
    } else if (target < 100) {
        obj->pieces->next->next->offsetX = 20;
    } else {
        obj->pieces->next->next->offsetX = 28;
        if (obj->value < 100)
            obj->stopX -= 0x800;
    }
    return obj;
}

void counter_obj_set_target(struct Counter *obj, s32 target)
{
    obj->target = target;
    obj->update = counter_state_slide_in;
}

/* Shows the last value at once */
void counter_obj_finish(struct Counter *obj)
{
    obj->value = obj->target;
    str_format(obj->text, gFmtCounter, obj->value);
    obj->pieces->next->sprite = sprite_ptr(text_create(obj->text, 2));
    obj->timer = 0;
    obj->stay = 0;
    obj->update = counter_state_slide_out;
}

void counter_state_slide_in(struct Counter *obj)
{
    obj->x -= 0x100;
    if (obj->x <= obj->stopX) {
        obj->timer = 0;
        obj->x = obj->stopX;
        obj->update = counter_state_count;
    }
}

void counter_state_count(struct Counter *obj)
{
    s32 n = obj->timer;

    if (n == 0) {
        if (obj->value == obj->target) {
            obj->update = counter_state_hold;
            if (!obj->stay)
                obj->timer = 60;
        } else {
            if (obj->value < obj->target)
                obj->value++;
            else
                obj->value--;
            str_format(obj->text, gFmtCounter, n = obj->value);
            obj->pieces->next->sprite = sprite_ptr(text_create(obj->text, 2));
            obj->timer = 7;
        }
    } else {
        obj->timer = n - 1;
    }
}

void counter_state_hold(struct Counter *obj)
{
    if (obj->timer == 0) {
        if (!obj->stay)
            obj->update = counter_state_slide_out;
    } else {
        obj->timer--;
    }
}

void counter_state_slide_out(struct Counter *obj)
{
    obj->x += 0x100;
    if (obj->x > 0x10DFF)
        obj_kill(obj);
}

#endif
