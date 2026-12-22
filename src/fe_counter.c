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
        obj->pieces->next->next->x = 12;
    } else if (amount < 100) {
        obj->pieces->next->next->x = 20;
    } else if (amount < 1000) {
        obj->pieces->next->next->x = 28;
        if (obj->value < 100)
            obj->stopX -= 0x800;
    } else {
        obj->pieces->next->next->x = 36;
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
    obj->pieces->visible = 1;
    obj->pieces->unk18 = 4;
    if (obj->type == 3)
        obj->text = shop_item_text_get();
    feobj_add_piece(&obj->pieces, 0, 0);
    obj->pieces->next->sprite = spr_ptr(text_sprite_create(obj->text, 1));
    piece = obj->pieces->next;
    piece->unk10 = -40;
    piece->unk14 = -40;
    piece->unk16 = 40;
    piece->unk12 = 40;
    piece->unk2 = 0;
    obj->pieces->next->unk4 = 0;
    obj->pieces->next->visible = obj->pieces->visible;
    piece = obj->pieces->next;
    piece->unk18 = 2;
    piece->unk20 = 0;
    piece->x = -(gTextWidth >> 1);
    piece->y = -8;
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
    obj->pieces->visible = 1;
    obj->pieces->unk18 = 4;
    obj->pieces->x = 24;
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
    obj->pieces->next->unk10 = -40;
    obj->pieces->next->unk14 = -40;
    obj->pieces->next->unk16 = 40;
    obj->pieces->next->unk12 = 40;
    obj->pieces->next->unk2 = 0;
    obj->pieces->next->unk4 = 0;
    obj->pieces->next->visible = obj->pieces->visible;
    obj->pieces->next->unk18 = 2;
    obj->pieces->next->unk20 = 0;
    obj->pieces->next->x = 0;
    obj->pieces->next->y = -8;
    if (spr_res_is_compressed(icon) && !spr_res_is_loaded(icon))
        spr_res_load(icon);
    feobj_add_piece(&obj->pieces, icon, 0);
    obj->pieces->next->next->unk10 = -40;
    obj->pieces->next->next->unk14 = -40;
    obj->pieces->next->next->unk16 = 40;
    obj->pieces->next->next->unk12 = 40;
    obj->pieces->next->next->unk2 = 0;
    obj->pieces->next->next->unk4 = 0;
    obj->pieces->next->next->visible = obj->pieces->visible;
    obj->pieces->next->next->unk18 = 2;
    obj->pieces->next->next->unk20 = 0;
    obj->pieces->next->next->y = 0;
    obj->stopX = (226 - gTextWidth) << 8;
    obj->update = counter_slide_in;
}
