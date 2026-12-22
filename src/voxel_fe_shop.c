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
extern void counter_obj_set_target(s32 counter, s32 target);
extern void counter_obj_finish(s32 counter);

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

    gMenuState->shopAsking = 0;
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
    gMenuState->shopRow = 0;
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

s32 shop_update(void)
{
    struct FeButton *button;
    s32 i, j, k, ret;

    if (gMenuState->shopAsking) {
        ret = 2;
        switch (gMenuState->action[gGameMode.myLinkId]) {
        case 3:
            if (gMenuState->confirmChoice == 0) {
                gMenuState->soundCue = 1;
                gMenuState->confirmChoice = 1;
                gMenuState->confirmYes.panel.flags &= ~0x40;
                gMenuState->confirmNo.panel.flags |= 0x40;
            }
            break;
        case 4:
            if (gMenuState->confirmChoice != 0) {
                gMenuState->soundCue = 1;
                gMenuState->confirmChoice = 0;
                gMenuState->confirmYes.panel.flags |= 0x40;
                gMenuState->confirmNo.panel.flags &= ~0x40;
            }
            break;
        case 5:
        case 6:
            if (gMenuState->confirmChoice != 0) {
                struct ShopEntry *entry = &gMenuState->shopList[gMenuState->shopFirst + gMenuState->shopRow];
                entry->sold = 1;
                save_flag_set(gShopItems[entry->item].flag);
                counter_obj_set_target(gMenuState->counter, gSaveData.cheatoPages - entry->price);
                gSaveData.cheatoPages -= entry->price;
                ret = 3;
                break;
            }
            /* fall through */
        case 7:
            gMenuState->shopAsking = 0;
            sprite_destroy(gMenuState->shopRows[gMenuState->shopRow][0].sprite);
            sprite_destroy(gMenuState->shopRows[gMenuState->shopRow][1].sprite);
            sprite_destroy(gMenuState->shopRows[gMenuState->shopRow][2].sprite);
            sprite_destroy(gMenuState->shopPanel.sprite);
            sprite_destroy(gMenuState->confirmYes.text.sprite);
            sprite_destroy(gMenuState->confirmYes.panel.sprite);
            sprite_destroy(gMenuState->confirmNo.text.sprite);
            sprite_destroy(gMenuState->confirmNo.panel.sprite);
            shop_list_build();
            ret = 0;
            break;
        }
    } else {
        ret = 0;
        switch (gMenuState->action[gGameMode.myLinkId]) {
        case 1:
            if (gMenuState->shopFirst + gMenuState->shopRow == 0) {
                if (gMenuState->shopCount < 4) {
                    gMenuState->shopFirst = 0;
                    gMenuState->shopRow = gMenuState->shopCount - 1;
                } else {
                    gMenuState->shopFirst = gMenuState->shopCount - 4;
                    gMenuState->shopRow = 3;
                }
                for (i = 0; i < 4; i++)
                    shop_row_create(i);
            } else if (gMenuState->shopRow == 0) {
                gMenuState->shopFirst--;
                shop_scroll(1);
            } else {
                gMenuState->shopRow--;
            }
            break;
        case 2:
            if (gMenuState->shopFirst + gMenuState->shopRow == gMenuState->shopCount - 1) {
                gMenuState->shopRow = 0;
                gMenuState->shopFirst = 0;
                for (j = 0; j < 4; j++)
                    shop_row_create(j);
            } else if (gMenuState->shopRow == 3) {
                gMenuState->shopFirst++;
                shop_scroll(0);
            } else {
                gMenuState->shopRow++;
            }
            break;
        case 5:
        case 6: {
            struct ShopEntry *entry = &gMenuState->shopList[gMenuState->shopFirst + gMenuState->shopRow];
            if (!entry->sold) {
                if (gSaveData.cheatoPages >= entry->price) {
                    gMenuState->shopAsking = 1;
                    gMenuState->shopRows[gMenuState->shopRow][0].y = 82;
                    gMenuState->shopRows[gMenuState->shopRow][1].y = 82;
                    gMenuState->shopRows[gMenuState->shopRow][2].y = 82;
                    gMenuState->shopPanel.y = 90;
                    gMenuState->confirmChoice = 1;

                    button = &gMenuState->confirmYes;
                    if (sprite_gfx_is_compressed(0x56) && !sprite_gfx_is_loaded(0x56))
                        sprite_gfx_load(0x56);
                    button->text.sprite = text_create_line(257, 0, 2);
                    sprite_set_layer(button->text.sprite, 25, 0);
                    button->text.y = 112;
                    button->text.flags = 0;
                    button->text.slideFrom = 1;
                    button->text.slideDelay = 0;
                    button->panel.sprite = sprite_create(0x56);
                    sprite_set_layer(button->panel.sprite, 25, 0);
                    button->panel.x = 70;
                    button->panel.y = 120;
                    button->panel.flags = 0;
                    button->panel.slideFrom = 1;
                    button->panel.slideDelay = 0;
                    if (gMenuState->confirmChoice == 0)
                        button->panel.flags = 0x40;
                    else
                        button->panel.flags = 0;
                    button->text.x = button->panel.x - (gTextWidth >> 1);

                    button = &gMenuState->confirmNo;
                    button->text.sprite = text_create_line(257, 1, 2);
                    sprite_set_layer(button->text.sprite, 25, 0);
                    button->text.y = 112;
                    button->text.flags = 0;
                    button->text.slideFrom = 1;
                    button->text.slideDelay = 0;
                    button->panel.sprite = sprite_create(0x56);
                    sprite_set_layer(button->panel.sprite, 25, 0);
                    button->panel.x = 170;
                    button->panel.y = 120;
                    button->panel.flags = 0;
                    button->panel.slideFrom = 1;
                    button->panel.slideDelay = 0;
                    if (gMenuState->confirmChoice != 0)
                        button->panel.flags = 0x40;
                    else
                        button->panel.flags = 0;
                    button->text.x = button->panel.x - (gTextWidth >> 1);
                    ret = 2;
                } else {
                    ret = 1;
                }
            }
            break;
        }
        case 7:
            counter_obj_finish(gMenuState->counter);
            ret = 4;
            break;
        }
        if (ret != 2)
            gMenuState->shopPanel.y = gMenuState->shopRow * 12 + 98;
    }

    switch (ret) {
    case 0:
        for (k = 0; k < 4; k++) {
            fe_item_draw(&gMenuState->shopRows[k][0]);
            fe_item_draw(&gMenuState->shopRows[k][1]);
            fe_item_draw(&gMenuState->shopRows[k][2]);
        }
        fe_item_draw(&gMenuState->shopPanel);
        gMenuState->blink++;
        if (gMenuState->shopFirst > 0 && (gMenuState->blink & 0x10))
            gMenuState->shopArrowUp.flags = 0;
        else
            gMenuState->shopArrowUp.flags = 0x40;
        if (gMenuState->shopFirst + 4 < gMenuState->shopCount && (gMenuState->blink & 0x10))
            gMenuState->shopArrowDown.flags = 0;
        else
            gMenuState->shopArrowDown.flags = 0x40;
        fe_item_draw(&gMenuState->shopArrowUp);
        fe_item_draw(&gMenuState->shopArrowDown);
        break;
    case 2:
        fe_item_draw(&gMenuState->shopRows[gMenuState->shopRow][0]);
        fe_item_draw(&gMenuState->shopRows[gMenuState->shopRow][1]);
        fe_item_draw(&gMenuState->shopRows[gMenuState->shopRow][2]);
        fe_item_draw(&gMenuState->shopPanel);
        fe_item_draw2(&gMenuState->confirmYes);
        fe_item_draw2(&gMenuState->confirmNo);
        break;
    case 1:
    case 3:
    case 4:
        gMenuState->ready = 0;
        break;
    }
    return ret;
}

#endif
