/* Cheato's shop: the list and its four rows */
#include "frontend.h"

struct ShopItem {
    s32 flag;                   /* set once it is bought */
    s32 needs;                  /* flag that puts it on sale */
    u16 price;
};

extern const struct ShopItem gShopItems[21];
extern const char gFmtDecimal[];

void shop_scroll(s32 direction)
{
    s32 row, i;

    switch (direction) {
    case 1:
        for (row = 3; row > 0; row--)
            for (i = 0; i < 3; i++) {
                gFe->shopRows[row][i].sprite = gFe->shopRows[row - 1][i].sprite;
                gFe->shopRows[row][i].x = gFe->shopRows[row - 1][i].x;
                gFe->shopRows[row][i].flags = gFe->shopRows[row - 1][i].flags;
            }
        shop_row_create(row);
        break;
    case 0:
        for (row = 0; row < 3; row++)
            for (i = 0; i < 3; i++) {
                gFe->shopRows[row][i].sprite = gFe->shopRows[row + 1][i].sprite;
                gFe->shopRows[row][i].x = gFe->shopRows[row + 1][i].x;
                gFe->shopRows[row][i].flags = gFe->shopRows[row + 1][i].flags;
            }
        shop_row_create(row);
        break;
    }
}

void shop_list_add(s32 item)
{
    gFe->shopList[gFe->shopCount].item = item;
    gFe->shopList[gFe->shopCount].price = gShopItems[item].price;
    gFe->shopList[gFe->shopCount].sold = is_unlocked(gShopItems[item].flag);
    gFe->shopCount++;
}

/* Everything on sale: first what is not bought yet, then the rest */
void shop_list_build(void)
{
    struct FeItem *item;
    s32 i, j;

    gFe->shopAsking = 0;
#ifndef VERSION_PROTO
    gFe->shopWait = 2;
#endif
    gFe->shopCount = 0;
    for (i = 0; i < SHOP_ITEMS; i++)
        if (is_unlocked(gShopItems[i].needs) && !is_unlocked(gShopItems[i].flag))
            shop_list_add(i);
    for (i = 0; i < SHOP_ITEMS; i++)
        if (is_unlocked(gShopItems[i].needs) && is_unlocked(gShopItems[i].flag))
            shop_list_add(i);
    if (gFe->shopCount < 4)
        for (j = gFe->shopCount; j < 4; j++) {
            gFe->shopList[j].item = -1;
            gFe->shopList[j].price = 0;
            gFe->shopList[j].sold = 1;
        }
    gFe->shopFirst = 0;
    gFe->shopRow = 0;
    for (i = 0; i < 4; i++)
        shop_row_create(i);

    if (spr_res_is_compressed(SPRITE_ID(0x2B)) && !spr_res_is_loaded(SPRITE_ID(0x2B)))
        spr_res_load(SPRITE_ID(0x2B));
    spr_res_set_shared(SPRITE_ID(0x2B));
    item = &gFe->shopPanel;
    item->sprite = spr_create(SPRITE_ID(0x2B));
    spr_set_layer(item->sprite, 30, 0);
    item->x = 120;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    spr_set_pos(item->sprite, 0, 0, 0x40);

    item = &gFe->shopArrowUp;
    item->sprite = spr_create(9);
    spr_set_layer(item->sprite, 25, 0);
    spr_set_anim(item->sprite, 4, 0);
    item->x = 120;
    item->y = 93;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    spr_set_pos(item->sprite, 0, 0, 0x40);

    item = &gFe->shopArrowDown;
    item->sprite = spr_create(9);
    spr_set_layer(item->sprite, 25, 0);
    spr_set_anim(item->sprite, 3, 0);
    item->x = 120;
    item->y = 150;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    spr_set_pos(item->sprite, 0, 0, 0x40);
}
