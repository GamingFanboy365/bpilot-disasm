/* Cheato's shop: one row of the list */
#include "fe_big.h"

extern const char gFmtDecimal[];

/* One row: name, price or SOLD, price for the comparison with the pages */
void shop_row_create(s32 row)
{
    char *buf = mem_alloc(0x100, 8);
    struct ShopEntry *entry = &gFe->shopList[gFe->shopFirst + row];
    struct FeItem *item;
    s32 x, y;

    item = &gFe->shopRows[row][0];
    if (entry->item == -1)
        item->sprite = text_sprite_create(260, 1);
    else
        item->sprite = text_sprite_create_line(261, entry->item, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 24;
    item->y = row * 12 + 90;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    spr_set_pos(item->sprite, 0, 0, 0x40);

    item = &gFe->shopRows[row][1];
    if (entry->item == -1)
        item->sprite = text_sprite_create(260, 1);
    else {
        s32 line;

        if (entry->sold)
            line = 2;
        else if (entry->price == 1)
            line = 0;
        else
            line = 1;
        item->sprite = text_sprite_create_line(262, line, 1);
    }
    spr_set_layer(item->sprite, 25, 0);
    x = 220 - gTextWidth;
    y = row * 12 + 90;
    item->x = x;
    item->y = y;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    spr_set_pos(item->sprite, 0, 0, 0x40);

    item = &gFe->shopRows[row][2];
    sprintf(buf, gFmtDecimal, entry->price);
    item->sprite = text_sprite_create_str(buf, 1);
    spr_set_layer(item->sprite, 25, 0);
    x -= gTextWidth;
    item->x = x;
    item->y = y;
    if (entry->sold || entry->item == -1)
        item->flags = 0x40;
    else
        item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    spr_set_pos(item->sprite, 0, 0, 0x40);
    mem_free(buf);
}
