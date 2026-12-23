/* Front-end objects: the counter of Cheato pages and the notices of the shop */
#include "frontend.h"
#include "fe_object.h"

extern const char gFmtDecimal[];

void counter_slide_in(struct Counter *obj);
void counter_count(struct Counter *obj);
void counter_wait(struct Counter *obj);
void counter_slide_out(struct Counter *obj);
void shop_notice_delay(struct ShopNotice *obj);
void shop_notice_slide_in(struct ShopNotice *obj);
void shop_notice_hold(struct ShopNotice *obj);
void shop_notice_slide_out(struct ShopNotice *obj);

void counter_obj_update(struct Counter *obj)
{
    obj->update(obj);
}

void counter_obj_destroy(struct Counter *obj)
{
    piece_delete(&obj->pieces, obj->pieces->next->next);
    piece_delete(&obj->pieces, obj->pieces->next);
    mem_free(obj->text);
}

struct Counter *counter_pay(s32 type, s32 amount, s32 stay)
{
    struct Counter *obj = feobj_create(type, 0, 270, gGameMode.gameType == 2 ? 26 : 22);

    obj->target = amount;
    obj->stay = stay;
    if (amount < 10) {
        obj->pieces->next->next->offsetX = 12;
    } else if (amount < 100) {
        obj->pieces->next->next->offsetX = 20;
    } else if (amount < 1000) {
        obj->pieces->next->next->offsetX = 28;
        if (obj->value < 100)
            obj->stopX -= 0x800;
    } else {
        obj->pieces->next->next->offsetX = 36;
        if (obj->value < 1000)
            obj->stopX -= 0x800;
    }
    return obj;
}

void counter_start(struct Counter *obj, s32 target)
{
    obj->target = target;
    obj->update = counter_slide_in;
}

/* Shows the last value at once */
void counter_finish(struct Counter *obj)
{
    struct Piece *piece;

    obj->value = obj->target;
    sprintf(obj->text, gFmtDecimal, obj->value);
    piece = obj->pieces->next;
    piece->sprite = spr_ptr(text_sprite_create_str(obj->text, 1));
    obj->timer = 0;
    obj->stay = 0;
    obj->update = counter_slide_out;
}

void counter_slide_in(struct Counter *obj)
{
    s32 x = obj->x - 0x100;
    s32 stop = obj->stopX;

    if (x <= stop) {
        obj->timer = 0;
        obj->x = stop;
        obj->update = counter_count;
    } else {
        obj->x = x;
    }
}

/* Every second frame one step, ten at once while far away */
void counter_count(struct Counter *obj)
{
    struct Piece *piece;

    if (obj->timer == 0) {
        if (obj->value == obj->target) {
            obj->update = counter_wait;
            if (obj->stay != 0)
                obj->timer = 0;
            else
                obj->timer = 60;
        } else {
            if (obj->value < obj->target) {
                if (obj->target - obj->value > 50)
                    obj->value += 10;
                else
                    obj->value++;
            } else {
                if (obj->value - obj->target > 50)
                    obj->value -= 10;
                else
                    obj->value--;
            }
            sprintf(obj->text, gFmtDecimal, obj->value);
            piece = obj->pieces->next;
            piece->sprite = spr_ptr(text_sprite_create_str(obj->text, 1));
            obj->timer = 1;
        }
    } else {
        obj->timer--;
    }
}

void counter_wait(struct Counter *obj)
{
    if (obj->timer == 0) {
        if (obj->stay == 0)
            obj->update = counter_slide_out;
    } else {
        obj->timer--;
    }
}

void counter_slide_out(struct Counter *obj)
{
    obj->x += 0x100;
    if (obj->x >= 270 << 8)
        feobj_kill(obj);
}

void shop_notice_obj_init(struct ShopNotice *obj)
{
    struct Piece *piece;

    if (spr_res_is_compressed(SPRITE_ID(0x2D)) && !spr_res_is_loaded(SPRITE_ID(0x2D)))
        spr_res_load(SPRITE_ID(0x2D));
    spr_res_set_shared(SPRITE_ID(0x2D));
    obj->pieces->priority = 1;
    obj->pieces->layer = 4;
    if (obj->type == 3)
        obj->text = shop_item_text_get();
    feobj_add_piece(&obj->pieces, 0, 0);
    obj->pieces->next->sprite = spr_ptr(text_sprite_create(obj->text, 1));
    piece = obj->pieces->next;
    piece->clipTop = -40;
    piece->clipLeft = -40;
    piece->clipRight = 40;
    piece->clipBottom = 40;
    piece->anim = 0;
    obj->pieces->next->frame = 0;
    obj->pieces->next->priority = obj->pieces->priority;
    piece = obj->pieces->next;
    piece->layer = 2;
    piece->seqPos = 0;
    piece->offsetX = -(gTextWidth >> 1);
    piece->offsetY = -8;
    obj->update = shop_notice_delay;
}

void shop_notice_obj_update(struct ShopNotice *obj)
{
    obj->update(obj);
}

void shop_notice_obj_destroy(struct ShopNotice *obj)
{
    piece_delete(&obj->pieces, obj->pieces->next);
}

struct ShopNotice *shop_notice_create(s32 type, s32 y, s32 delay)
{
    struct ShopNotice *obj = feobj_create(type, 0, 120, y);

    obj->timer = delay;
    obj->startY = y << 8;
    obj->targetY = y << 8;
    return obj;
}

void shop_notice_set_target(struct ShopNotice *obj, s32 y, s32 stay)
{
    obj->targetY = y << 8;
    obj->stay = stay;
}

void shop_notice_delay(struct ShopNotice *obj)
{
    if (obj->timer == 0)
        obj->update = shop_notice_slide_in;
    else
        obj->timer--;
}

void shop_notice_slide_in(struct ShopNotice *obj)
{
    s32 start = obj->startY;
    s32 target = obj->targetY;
    s32 y;

    if (start < target) {
        y = obj->y + 0x100;
        if (y >= target)
            goto stop;
    } else {
        y = obj->y - 0x100;
        if (y <= target)
            goto stop;
    }
    obj->y = y;
    return;

stop:
    obj->y = target;
    obj->timer = 120;
    obj->update = shop_notice_hold;
}

void shop_notice_hold(struct ShopNotice *obj)
{
    if (obj->timer == 0) {
        if (obj->stay == 0)
            obj->update = shop_notice_slide_out;
#ifndef VERSION_PROTO
    } else if (gFe->step > 9) {
        obj->timer = 0;
#endif
    } else {
        obj->timer--;
    }
}

void shop_notice_slide_out(struct ShopNotice *obj)
{
    if (obj->startY < obj->targetY) {
        obj->y -= 0x100;
        if (obj->y <= obj->startY)
            feobj_kill(obj);
    } else {
        obj->y += 0x100;
        if (obj->y >= obj->startY)
            feobj_kill(obj);
    }
}

void feobj_null_init(void)
{
}

void feobj_null_update(void)
{
}

void feobj_null_destroy(void)
{
}

void counter_obj_init(struct Counter *obj)
{
    s32 icon, class;

    obj->text = mem_alloc(0x100, 8);
    if (spr_res_is_compressed(SPRITE_ID(34)) && !spr_res_is_loaded(SPRITE_ID(34)))
        spr_res_load(SPRITE_ID(34));
    spr_res_set_shared(SPRITE_ID(34));
    obj->pieces->priority = 1;
    obj->pieces->layer = 4;
    obj->pieces->offsetX = 24;
    switch (obj->type) {
    case 1:
        class = fe_get_mode_class();
        obj->value = gSave.jiggies[gGameMode.cup * 2 + class];
        icon = SPRITE_ID(105);
        break;
    case 2:
        obj->value = gSave.cheatoPages;
        icon = SPRITE_ID(104);
        break;
    default:
        icon = -1;
        break;
    }
    feobj_add_piece(&obj->pieces, 0, 0);
    sprintf(obj->text, gFmtDecimal, obj->value);
    obj->pieces->next->sprite = spr_ptr(text_sprite_create_str(obj->text, 1));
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
    if (spr_res_is_compressed(icon) && !spr_res_is_loaded(icon))
        spr_res_load(icon);
    feobj_add_piece(&obj->pieces, icon, 0);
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
    obj->update = counter_slide_in;
}
