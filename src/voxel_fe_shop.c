/* Front end: Cheato's shop, the list and its four rows */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

#define SHOP_ITEMS 22

struct ShopItem {
    s32 flag;                   /* set once it is bought */
    s32 needs;                  /* flag that puts it on sale */
    u16 price;
};

extern const struct ShopItem gShopItems[SHOP_ITEMS];
extern const char gFmtShopPrice[];      /* "%d" */
extern void str_format(char *dst, const char *format, ...);


/* One row: name, price or SOLD, price for the comparison with the pages */
void shop_row_create(s32 row)
{
    char *buf = heap_alloc(0x100, 8);
    struct ShopEntry *entry = &gMenuState->shopList[gMenuState->shopFirst + row];
    struct FeItem *item;
    s32 x, y;

    item = &gMenuState->shopRows[row][0];
    if (entry->item == -1)
        item->sprite = text_create_by_id(210, 2);
    else
        item->sprite = text_create_line(211, entry->item, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 24;
    item->y = row * 12 + 90;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    sprite_draw_at(item->sprite, 0, 0, 0x40);

    item = &gMenuState->shopRows[row][1];
    if (entry->item == -1)
        item->sprite = text_create_by_id(210, 2);
    else {
        s32 line;

        if (entry->sold)
            line = 2;
        else if (entry->price == 1)
            line = 0;
        else
            line = 1;
        item->sprite = text_create_line(212, line, 2);
    }
    sprite_set_layer(item->sprite, 25, 0);
    item->x = x = 220 - gTextWidth;
    y = row * 12 + 90;
    item->y = y;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    sprite_draw_at(item->sprite, 0, 0, 0x40);

    item = &gMenuState->shopRows[row][2];
    str_format(buf, gFmtShopPrice, entry->price);
    item->sprite = text_create(buf, 2);
    sprite_set_layer(item->sprite, 25, 0);
    x -= gTextWidth;
    item->x = x;
    item->y = y;
    if (entry->sold || entry->item == -1)
        item->flags = 0x40;
    else
        item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    sprite_draw_at(item->sprite, 0, 0, 0x40);
    heap_free(buf);
}

void shop_scroll(s32 direction)
{
    s32 row, i;

    switch (direction) {
    case 0:
        for (row = 0; row < 3; row++)
            for (i = 0; i < 3; i++) {
                gMenuState->shopRows[row][i].sprite = gMenuState->shopRows[row + 1][i].sprite;
                gMenuState->shopRows[row][i].x = gMenuState->shopRows[row + 1][i].x;
                gMenuState->shopRows[row][i].flags = gMenuState->shopRows[row + 1][i].flags;
            }
        shop_row_create(row);
        break;
    case 1:
        for (row = 3; row > 0; row--)
            for (i = 0; i < 3; i++) {
                gMenuState->shopRows[row][i].sprite = gMenuState->shopRows[row - 1][i].sprite;
                gMenuState->shopRows[row][i].x = gMenuState->shopRows[row - 1][i].x;
                gMenuState->shopRows[row][i].flags = gMenuState->shopRows[row - 1][i].flags;
            }
        shop_row_create(row);
        break;
    }
}

void shop_list_add(s32 item)
{
    gMenuState->shopList[gMenuState->shopCount].item = item;
    gMenuState->shopList[gMenuState->shopCount].price = gShopItems[item].price;
    gMenuState->shopList[gMenuState->shopCount].sold = unlock_flag_test(gShopItems[item].flag);
    gMenuState->shopCount++;
}

/* Everything on sale: first what is not bought yet, then the rest */
void shop_list_build(void)
{
    struct FeItem *item;
    s32 i, j;

    gMenuState->unk1E6C[0] = 0;
    gMenuState->shopCount = 0;
    for (i = 0; i < SHOP_ITEMS; i++)
        if (unlock_flag_test(gShopItems[i].needs) && !unlock_flag_test(gShopItems[i].flag))
            shop_list_add(i);
    for (i = 0; i < SHOP_ITEMS; i++)
        if (unlock_flag_test(gShopItems[i].needs) && unlock_flag_test(gShopItems[i].flag))
            shop_list_add(i);
    if (gMenuState->shopCount < 4)
        for (j = gMenuState->shopCount; j < 4; j++) {
            gMenuState->shopList[j].item = -1;
            gMenuState->shopList[j].price = 0;
            gMenuState->shopList[j].sold = 1;
        }
    gMenuState->shopFirst = 0;
    gMenuState->unk1FA8[0] = 0;
    for (i = 0; i < 4; i++)
        shop_row_create(i);

    if (sprite_gfx_is_compressed(0x5E) && !sprite_gfx_is_loaded(0x5E))
        sprite_gfx_load(0x5E);
    sprite_res_set_shared(0x5E);
    item = &gMenuState->shopPanel;
    item->sprite = sprite_create(0x5E);
    sprite_set_layer(item->sprite, 30, 0);
    item->x = 120;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    sprite_draw_at(item->sprite, 0, 0, 0x40);

    item = &gMenuState->shopArrowUp;
    item->sprite = sprite_create(0x23);
    sprite_set_layer(item->sprite, 25, 0);
    sprite_set_anim(item->sprite, 4, 0);
    item->x = 120;
    item->y = 93;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    sprite_draw_at(item->sprite, 0, 0, 0x40);

    item = &gMenuState->shopArrowDown;
    item->sprite = sprite_create(0x23);
    sprite_set_layer(item->sprite, 25, 0);
    sprite_set_anim(item->sprite, 3, 0);
    item->x = 120;
    item->y = 150;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    sprite_draw_at(item->sprite, 0, 0, 0x40);
}

#endif
