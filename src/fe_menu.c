/* Front end: parts of the option, mode, course and trophy screens */
#include "frontend.h"

extern const s32 gOptionsTexts[5];
extern const s32 gBattleMapNames[];
extern const s32 gModeTextsMulti[];
extern const s32 gModeTextsSingle[];
extern const struct FePos gWinRacerPositions[3];
extern const struct { s32 unk0; s32 speed; } gCharWinSprites[];

/* Saving: the first call shows the text, the second saves. 1 = done */
s32 autosave_screen_update(void)
{
    struct FeButton *item;

    if (!gLinkMode) {
        item = &gFe->autosaveText;
        if (gFe->autosaveStep == 0) {
            gFe->autosaveStep = 1;
            item->text.sprite = text_sprite_create(gGameMode.state == 0x42 ? 134 : 133, 1);
            spr_set_layer(item->text.sprite, 10, 0);
            item->text.x = 120 - (gTextWidth >> 1);
            item->text.y = 72;
            item->text.flags = 0;
            item->text.slideFrom = 0;
            item->text.slideDelay = 0;
            item->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
            spr_set_layer(item->panel.sprite, 12, 0);
            item->panel.x = 120;
            item->panel.y = 80;
            item->panel.flags = 0;
            item->panel.slideFrom = 0;
            item->panel.slideDelay = 0;
            fe_item_draw2(&gFe->autosaveText);
            return 0;
        }
        REG16(0x04000040) = 0;
        save_store_safe();
        gFe->autosaveStep = 0;
    }
    return 1;
}

void tracksel_highlight_update(s32 track)
{
    s32 previous = gGameMode.track;

    gGameMode.track = track;
    text_sprite_wave_off(gFe->battleMaps[previous].text.sprite);
    gFe->battleMaps[previous].text.sprite = text_sprite_create(track_name_text_get(previous), 1);
    gFe->battleMaps[track].text.sprite = text_sprite_create(track_name_text_get(track), 0x1001);
    if (!gLinkMode && gGameMode.gameType == 2) {
        fe_time_sprite(&gFe->courseRecords[2], 0);
        fe_time_sprite(&gFe->courseRecords[3], 1);
        stats_name_text(&gFe->courseRecords[4], 0);
        stats_name_text(&gFe->courseRecords[5], 1);
    }
}

void mode_menu_name_update(void)
{
    struct FeItem *item;
    s32 text;
    s32 i;

    gFe->unk348[0] = 0;
    for (i = 0; i < gFe->modeCount; i++) {
        spr_set_scale(gFe->modes[i].text.sprite, 0x100, 0x100, 0);
        spr_set_scale(gFe->modes[i].panel.sprite, 0x100, 0x100, 0);
    }
    if (gLinkMode)
        text = gModeTextsMulti[gGameMode.gameType];
    else
        text = gModeTextsSingle[gGameMode.gameType];
    item = &gFe->modeName.text;
    item->sprite = text_sprite_create(text, 1);
    spr_set_layer(item->sprite, 25, 1);
    item->x = 120 - (gTextWidth >> 1);
}

/* One of the three racers on the win pages; they move with the picture */
void win_sequence_prop_update(s32 i)
{
    struct FeItem *item = &gFe->winRacers[i];

    item->x = (gWinRacerPositions[i].x << 8) - gFe->scroll[0].x;
    spr_anim_pingpong(item->sprite, gCharWinSprites[i].speed);
    spr_set_pos(item->sprite, item->x, item->y, 0x80);
}

void trophy_page_scatter_item(struct FeItem *place, struct FeItem *item)
{
    item->x = rand_range(place->x - 8, place->x + 8);
    item->y = rand_range(place->y - 16, place->y + 16);
}

void volume_bar_update(struct FeItem *item, s32 volume)
{
    s32 sprite;

    if (volume <= 0x40)
        sprite = 0x20;
    else if (volume <= 0x80)
        sprite = 0x21;
    else if (volume <= 0xC0)
        sprite = 0x22;
    else
        sprite = 0x23;
    if (volume == 0)
        item->flags |= 0x40;
    else
        item->flags &= ~0x40;
    if (spr_res_is_compressed(sprite) && !spr_res_is_loaded(sprite))
        spr_res_load(sprite);
    spr_res_set_shared(sprite);
    item->sprite = spr_create(sprite);
    spr_set_layer(item->sprite, 25, 1);
    spr_set_palette(item->sprite, 0x23);
    item->x = (panel_sprite_width(sprite) >> 1) + 160;
}

void options_items_create(void)
{
    struct FeButton *item;
    s32 i, x;

    for (i = 0; i < 5; i++) {
        if (i == 0)
            i = 1;
        item = &gFe->options[i];
        item->text.sprite = text_sprite_create(gOptionsTexts[i], 1);
        spr_set_layer(item->text.sprite, 25, 1);
        item->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(item->panel.sprite, 30, 1);
        if (i == 4)
            x = 120;
        else
            x = 150 - (panel_sprite_width(*(s16 *)((u8 *)spr_ptr(item->panel.sprite) + 0xC)) >> 1);
        item->panel.x = x;
        item->text.x = x - (gTextWidth >> 1);
    }
}

void battlesel_highlight_update(s32 map)
{
    if (gGameMode.track != map) {
        text_sprite_wave_off(gFe->battleMaps[map].text.sprite);
        gFe->battleMaps[map].text.sprite = text_sprite_create(gBattleMapNames[gFe->battleMapList.ids[map]], 1);
        gFe->battleMaps[gGameMode.track].text.sprite = text_sprite_create(gBattleMapNames[gFe->battleMapList.ids[gGameMode.track]], 0x1001);
    }
}
