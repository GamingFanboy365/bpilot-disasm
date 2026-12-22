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

/* Every second frame one step, ten at once while far away */
void counter_count(struct Counter *obj)
{
    struct Piece *piece;

    if (obj->timer == 0) {
        if (obj->value == obj->target) {
            obj->update = counter_wait;
            if (obj->stay == 0)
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
