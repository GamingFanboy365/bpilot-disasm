/* Front end: an item of a page, sliding in and out */
#include "frontend.h"

void fe_item_draw(struct FeItem *item)
{
    s32 t;
    struct { s32 x, y; } pos;

    if (gFe->slideTimer && item->slideFrom) {
        t = gFe->slideTimer - item->slideDelay;
        if (t < 0)
            t = 0;
        pos.x = t * gFe->slideX;
        pos.y = t * gFe->slideY;
        switch (item->slideFrom) {
        case 1:
            pos.x = item->x;
            pos.y = item->y + pos.y;
            break;
        case 2:
            pos.x = item->x;
            pos.y = item->y - pos.y;
            break;
        case 4:
            pos.x = item->x - pos.x;
            pos.y = item->y;
            break;
        case 3:
            pos.x = item->x + pos.x;
            pos.y = item->y;
            break;
        }
    } else {
        pos.x = item->x;
        pos.y = item->y;
    }
    spr_set_pos(item->sprite, pos.x << 8, pos.y << 8, item->flags | 0x80);
}
