/* The rows of the results page as they were left: name, icon and points of every racer */
#include "fe_big.h"

#define SPRITE_PLAYER 0x4E

#ifdef VERSION_PROTO
#define ICON_X 100
#define POINTS_X 222
#else
#define ICON_X 96
#define POINTS_X 226
#endif

extern const s32 gResultsRowY[8];
extern const s32 gCharNames[];
extern const u16 gRacerJinjoPalettes[];
extern const char gFmtDecimal[];

extern void spr_set_frame(s32 sprite, s32 frame);

void results_rows_create(void)
{
    s32 i;

    for (i = 0; i < gGameMode.racerCount; i++) {
        s32 place = gGameMode.racers[i].place;
        struct FeResultRow *row = &gFe->resultRows[i];
        s32 character = gGameMode.racers[i].character;
        struct FeButton *points;
        char *text;
        s32 wave;

        if (gGameMode.myLinkId == i)
            wave = 0x1000;
        else
            wave = 0;
        row->name.sprite = text_sprite_create(gCharNames[character], wave | 1);
        spr_set_layer(row->name.sprite, 22, 1);
        row->name.x = 118;
        row->name.y = gResultsRowY[place] - 8;
        row->name.flags = 0;
        row->name.slideFrom = 3;
        row->name.slideDelay = place;
        row->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(row->panel.sprite, 30, 1);
        row->panel.x = (gTextWidth >> 1) + 118;
        row->panel.y = row->name.y + 8;
        row->panel.flags = 0;
        row->panel.slideFrom = row->name.slideFrom;
        row->panel.slideDelay = row->name.slideDelay;
        if (spr_res_is_compressed(char_icon_sprite_get(character)) && !spr_res_is_loaded(char_icon_sprite_get(character)))
            spr_res_load(char_icon_sprite_get(character));
        row->icon.sprite = spr_create(char_icon_sprite_get(character));
        spr_set_layer(row->icon.sprite, 25, 1);
        row->icon.x = ICON_X;
        row->icon.y = row->panel.y;
        row->icon.flags = 0;
        row->icon.slideFrom = row->name.slideFrom;
        row->icon.slideDelay = row->name.slideDelay;
        if (character == 3 && fe_get_mode_class() == 3 && i >= gGameMode.playerCount)
            spr_set_palette(row->icon.sprite, gRacerJinjoPalettes[i]);
        if (gLinkMode && i < gGameMode.playerCount) {
            struct FeItem *item = &gFe->resultPlayers[i];

            spr_res_set_shared(SPRITE_ID(SPRITE_PLAYER));
            item->sprite = spr_create(SPRITE_ID(SPRITE_PLAYER));
            spr_set_layer(item->sprite, 22, 1);
            spr_set_frame(item->sprite, i << 8);
            item->x = 88;
            item->y = row->icon.y;
            item->flags = 0;
            item->slideFrom = row->name.slideFrom;
            item->slideDelay = row->name.slideDelay;
        }
        points = &gFe->resultPoints[i];
        text = mem_alloc(0x100, 8);
        sprintf(text, gFmtDecimal, gGameMode.points[i]);
        points->text.sprite = text_sprite_create_str(text, wave | 1);
        mem_free(text);
        spr_set_layer(points->text.sprite, 22, 1);
        points->text.x = POINTS_X - (gTextWidth >> 1);
        points->text.y = points->panel.y - 8;
        points->text.flags = 0;
        points->text.slideFrom = points->panel.slideFrom;
        points->text.slideDelay = points->panel.slideDelay;
        points->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
        spr_set_layer(points->panel.sprite, 30, 1);
        points->panel.x = POINTS_X;
        points->panel.y = gResultsRowY[place];
        points->panel.flags = 0;
        points->panel.slideFrom = 3;
        points->panel.slideDelay = place;
    }
    results_order_sort();
}
