/* Results of a race: places, points, pages, trophies */
#include "frontend.h"

extern const s32 gResultsRowY[8];
extern u8 gPlayerCount;

extern s32 spr_anim_loop(s32 sprite, s32 speed);

extern const s32 gGpCupPairs[4][2];
extern const s32 gNotesMultiplier[];
extern const s32 gBossPoints[4];
extern const s32 gResultsRowY[8];
extern const s32 gCharNames[];
extern const u16 gRacerJinjoPalettes[];
extern const char gFmtDecimal[];

extern s16 char_icon_sprite_get(s32 character);
extern void spr_set_frame(s32 sprite, s32 frame);

/* Opens the last items of the shop when every Bottles and Grunty cup has a gold or a platinum trophy */
void grand_prix_gold_check(void)
{
    s32 platinum = 1;
    s32 gold = 1;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gSave.trophies[gGpCupPairs[i][0]] != TROPHY_PLATINUM || gSave.trophies[gGpCupPairs[i][1]] != TROPHY_PLATINUM)
            platinum = 0;
        if ((gSave.trophies[gGpCupPairs[i][0]] != TROPHY_PLATINUM && gSave.trophies[gGpCupPairs[i][0]] != TROPHY_GOLD)
            || (gSave.trophies[gGpCupPairs[i][1]] != TROPHY_PLATINUM && gSave.trophies[gGpCupPairs[i][1]] != TROPHY_GOLD))
            gold = 0;
    }
    if (platinum && !is_unlocked(UNLOCK_ID(0xA3))) {
#ifndef VERSION_PROTO
        gSave.noticeFlags |= 0x10;
#endif
        unlock_flag_set(UNLOCK_ID(0xA3));
    }
    if (gold && !is_unlocked(UNLOCK_ID(0xA2))) {
        gSave.noticeFlags |= 0x10;
        unlock_flag_set(UNLOCK_ID(0xA2));
    }
}

void racer_slot_set(s32 slot, s32 character)
{
    gGameMode.racers[slot].character = character;
    gGameMode.racers[slot].slot = slot;
    gGameMode.racers[slot].place = slot;
    gGameMode.racers[slot].plane = -1;
}

void pages_award(s32 pages)
{
    s32 total;

    if (!gLinkMode) {
        pages *= gNotesMultiplier[gGameMode.notes];
        total = gSave.cheatoPages + pages;
        if (total > 9999)
            total = 9999;
        gFe->counter = counter_pay(2, total, 0);
        gSave.cheatoPages = total;
    }
}

/* Place of this player: how many have more points */
void local_place_get(void)
{
    s8 i;
    s32 points = gGameMode.points[gGameMode.myLinkId];

    gGameMode.localPlace = 0;
    for (i = 0; i < 8; i++)
        if (i != gGameMode.myLinkId && gGameMode.points[i] > points)
            gGameMode.localPlace++;
}

s32 gp_result_speech_get(void)
{
    s32 points = gGameMode.points[gGameMode.myLinkId];

    switch (gGameMode.gpClass) {
    case 0:
        if (gBossPoints[gGameMode.gpClass] == points)
            return 5;
        return gGameMode.localPlace + 6;
    case 1:
        if (gBossPoints[1] == points)
            return 0x1C;
        return gGameMode.localPlace + 0x1D;
    case 2:
        if (gBossPoints[2] == points)
            return 0x2E;
        return gGameMode.localPlace + 0x2F;
    case 3:
        if (gBossPoints[3] == points)
            return 0x35;
        return gGameMode.localPlace + 0x36;
    }
    return -1;
}

/* No name yet: B, A, N. (The second test was probably meant for three times -1) */
void name_entry_default(void)
{
    if ((gFe->nameLetters[0] == 0 && gFe->nameLetters[1] == 0 && gFe->nameLetters[2] == 0)
        || (gFe->nameLetters[0] == 0 && gFe->nameLetters[1] == -1 && gFe->nameLetters[2] == -1)) {
        gFe->nameLetters[0] = 1;
        gFe->nameLetters[1] = 0;
        gFe->nameLetters[2] = 13;
        gFe->namePosition = 2;
        gFe->nameLetter = 13;
    }
}

/* trophy: 0-3 Bottles cups, 4-7 Grunty cups, 8 Jinjo, 9 Endurance. A better one is kept */
void trophy_store(s32 trophy)
{
    s32 metal, full;

    switch (gGameMode.localPlace) {
    case 0:
        switch (trophy) {
        case 8:
            full = 60;
            break;
        case 9:
            full = 160;
            break;
        default:
            full = 40;
            break;
        }
        if (gGameMode.points[gGameMode.myLinkId] >= full)
            metal = TROPHY_PLATINUM;
        else
            metal = TROPHY_GOLD;
        break;
    case 1:
        metal = TROPHY_SILVER;
        break;
    default:
        metal = TROPHY_BRONZE;
        break;
    }
    gGameMode.trophy = metal;
    if (gSave.trophies[trophy] > metal)
        gSave.trophies[trophy] = metal;
}

s32 any_battle_map_unlocked(void)
{
    s32 ret = 0;

    if (is_unlocked(UNLOCK_ID(0xA5)) || is_unlocked(UNLOCK_ID(0xA6)) || is_unlocked(UNLOCK_ID(0xA7)) || is_unlocked(UNLOCK_ID(0xA8)))
        ret = 1;
    return ret;
}

#ifdef VERSION_PROTO
#define PLACES places
#else
#define PLACES gFe->resultPlaces
#endif

/* The rows are in the order of the points; players with equal points keep theirs */
void results_order_sort(void)
{
#ifdef VERSION_PROTO
    s32 places[8];
#endif
    s32 done[8];
    s32 best = 0;
    s32 i, place, points;

    for (i = 0; i < 8; i++)
        done[i] = 0;
    for (place = 0; place < 8; place++) {
        points = -1;
        for (i = 0; i < 8; i++) {
            if (!done[i] && gGameMode.points[i] > points) {
                best = i;
                points = gGameMode.points[i];
            }
        }
        done[best] = 1;
        PLACES[best] = place;
    }
    for (i = 0; i < 8; i++) {
        s32 y = gResultsRowY[PLACES[i]];
        struct FeResultRow *row = &gFe->resultRows[i];
        struct FeButton *points = &gFe->resultPoints[i];

        row->name.y = y - 8;
        row->panel.y = y;
        row->icon.y = y;
        points->text.y = y - 8;
        points->panel.y = y;
        if (gLinkMode && i < gPlayerCount)
            gFe->resultPlayers[i].y = row->icon.y;
    }
}

/* The points are shown when they have been counted, or always */
void results_draw(s32 showPoints)
{
    s32 i;

    if (gFe->backdropShown) {
        spr_anim_loop(gFe->backdrop.sprite, 0x40);
        fe_item_draw(&gFe->backdrop);
    }
    for (i = 0; i < gGameMode.racerCount; i++) {
        struct FeResultRow *row = &gFe->resultRows[i];
        s32 mine = 0;

        if (gGameMode.myLinkId == i) {
            mine = 1;
            text_sprite_wave_on(row->name.sprite);
        }
        fe_item_draw3(row);
        if (showPoints || (u32)(gFe->step - 4) <= STEP_LEAVE - 4) {
            struct FeButton *points = &gFe->resultPoints[i];

            if (mine)
                text_sprite_wave_on(points->text.sprite);
            fe_item_draw2(points);
        }
    }
    if (gLinkMode) {
        s32 i;

        for (i = 0; i < gGameMode.playerCount; i++) {
            struct FeItem *item = &gFe->resultPlayers[i];

            if (gGameMode.myLinkId == i && (gFrameCounter & 0x10))
                item->flags |= 0x40;
            else
                item->flags &= ~0x40;
            fe_item_draw(item);
        }
    }
}
