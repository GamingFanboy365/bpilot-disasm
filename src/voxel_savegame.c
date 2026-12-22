/* Storing and loading of the game with the save memory; the best metal of a cup; font and language */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

struct Font;

struct Sprite {
    void *data;
    s32 x;
    s32 y;
    s16 res;
};

extern u32 gSaveStatus;
extern const struct Font *const gFonts[];
extern const s32 gFullCupPoints[4];
extern const s32 gOptionsTexts[7];
extern s8 gLanguage;

extern void hdma_lock(s32 slot);
extern void hdma_unlock(s32 slot);
extern void frame_wait(void);
extern s32 save_store(void);
extern void save_read(void);
extern void save_check(void);
extern void save_defaults(void);
extern void save_unpack(void);
extern void text_block_load(s32 id, s32 memflags);
extern s32 panel_sprite_width(s32 res);
extern struct Sprite *sprite_ptr(s32 id);
extern s32 confirm_update(s32 title, s32 question, s32 yesState, s32 noState);

/* With the H-blank effects stopped */
s32 save_store_safe(void)
{
    s32 status;

    hdma_lock(0);
    hdma_lock(1);
    frame_wait();
    status = save_store();
    hdma_unlock(0);
    hdma_unlock(1);
    frame_wait();
    if (status == 8)
        gSaveData.loaded = 1;
    return status;
}

s32 state_02_return_confirm(void)
{
    return confirm_update(255, 256, 1, gMenuState->returnState);
}

/* trophy: 0-3 Bottles cups, 4-7 Grunty cups, 8 Jinjo, 9 Endurance. A better one is kept */
void trophy_store(s32 trophy)
{
    s32 metal, full;

    switch (gGameMode.localPlace) {
    case 0:
        switch (trophy) {
        case 9:
            full = gFullCupPoints[2];
            break;
        case 8:
            full = gFullCupPoints[3];
            break;
        default:
            full = gFullCupPoints[0];
            break;
        }
        if (gGameMode.points[gGameMode.myLinkId] >= full)
            metal = 0x16;
        else
            metal = 0x17;
        break;
    case 1:
        metal = 0x18;
        break;
    default:
        metal = 0x19;
        break;
    }
    gGameMode.trophy = metal;
    if (metal < gSaveData.trophies[trophy])
        gSaveData.trophies[trophy] = metal;
}

/* The bar for the volume (0-0x100) of music or effects; hidden at 0 */
void volume_bar_update(struct FeItem *item, s32 volume)
{
    s32 res;

    if (volume == 0) {
        item->flags |= 0x40;
    } else {
        sprite_destroy(item->sprite);
        if (volume <= 0x40)
            res = 0x53;
        else if (volume <= 0x80)
            res = 0x54;
        else if (volume <= 0xC0)
            res = 0x55;
        else
            res = 0x56;
        if (sprite_gfx_is_compressed(res) && !sprite_gfx_is_loaded(res))
            sprite_gfx_load(res);
        sprite_res_set_shared(res);
        item->sprite = sprite_create(res);
        sprite_set_layer(item->sprite, 25, 1);
        sprite_set_palette(item->sprite, 0x24);
        item->x = (panel_sprite_width(res) >> 1) + 160;
        item->flags &= ~0x40;
    }
}

/* The texts of the options page; replace: the language has changed */
void options_items_create(s32 replace)
{
    struct FeButton *b;
    s32 i;

    for (i = 0; i < 7; i++) {
        b = &gMenuState->options[i];
        if (replace) {
            sprite_destroy(b->text.sprite);
            sprite_destroy(b->panel.sprite);
        }
        b->text.sprite = text_create_by_id(gOptionsTexts[i], 2);
        sprite_set_layer(b->text.sprite, 25, 1);
        b->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
        sprite_set_layer(b->panel.sprite, 30, 1);
        b->panel.x = 150 - (panel_sprite_width(sprite_ptr(b->panel.sprite)->res) >> 1);
        b->text.x = b->panel.x - (gTextWidth >> 1);
    }

    b = &gMenuState->optionLanguage;
    if (replace)
        sprite_destroy(b->text.sprite);
    b->text.sprite = text_create_line(23, gLanguage, 2);
    sprite_set_layer(b->text.sprite, 25, 1);
    b->text.x = b->panel.x - (gTextWidth >> 1);

    b = &gMenuState->optionWeapons[0];
    if (replace)
        sprite_destroy(b->text.sprite);
    b->text.sprite = text_create_line(30, 0, 2);
    sprite_set_layer(b->text.sprite, 25, 1);
    b->panel.x = (gTextWidth >> 1) + 160;
    b->text.x = b->panel.x - (gTextWidth >> 1);

    b = &gMenuState->optionWeapons[1];
    if (replace)
        sprite_destroy(b->text.sprite);
    b->text.sprite = text_create_line(30, 1, 2);
    sprite_set_layer(b->text.sprite, 25, 1);
    b->panel.x = (gTextWidth >> 1) + 190;
    b->text.x = b->panel.x - (gTextWidth >> 1);

    b = &gMenuState->optionReverse[0];
    if (replace)
        sprite_destroy(b->text.sprite);
    b->text.sprite = text_create_line(30, 0, 2);
    sprite_set_layer(b->text.sprite, 25, 1);
    b->panel.x = (gTextWidth >> 1) + 160;
    b->text.x = b->panel.x - (gTextWidth >> 1);

    b = &gMenuState->optionReverse[1];
    if (replace)
        sprite_destroy(b->text.sprite);
    b->text.sprite = text_create_line(30, 1, 2);
    sprite_set_layer(b->text.sprite, 25, 1);
    b->panel.x = (gTextWidth >> 1) + 190;
    b->text.x = b->panel.x - (gTextWidth >> 1);
}

const struct Font *font_get(s32 id)
{
    id &= 0xFF;
    return gFonts[id];
}

/* 1: only the texts of block 0 */
void text_language_load(s32 when)
{
    switch (when) {
    case 0:
    case 2:
    case 3:
    case 4:
        text_block_load(10000, 0);
        text_block_load(0, 0);
        break;
    case 1:
        text_block_load(0, 0);
        break;
    }
}
#endif
