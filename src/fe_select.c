/* Front end: character, class, cup and course selection */
#include "frontend.h"
#include "scene.h"

struct Speech {
    s32 speaker;
    s32 text;
};

extern const struct Speech gSpeeches[100];
extern const s32 gCharSelectSprites[];
extern const s32 gCupTrophyFlags[8];
extern const s32 gGpCupPairs[8];
extern const struct FeItem gTrophyItems[10];
extern const s32 gCupOpponentLoops[8];
extern const s32 gCupOpponentLoopsWon[8];
extern const s32 gCupEmblemSprites[8];
extern const s8 gBossBySlot[8];
extern const s32 gCharIcons[];
extern const s32 gCharNames[];
extern const s32 gClassNames[];
extern const struct FePos gCharSelectPositions[];
extern const struct FePos gCharSelectLayers[];
extern const s32 gCharSelectNamePos[];
extern const s32 gClassSelectNamePos[];

const struct Speech *speech_get(s32 id)
{
    return &gSpeeches[id];
}

void wipe_start_full(s32 shape, s32 direction)
{
#ifdef VERSION_PROTO
    gFe->wipeStarted = 1;
#endif
    gScene->brightness = 0x100;
    wipe_start(shape, direction);
}

s32 default_opponent_get(void)
{
    u32 class = fe_get_mode_class();

    return gBossBySlot[gGameMode.cup * 2 + class];
}

/* Course number of a track of the chosen cup */
s32 course_id_get(s32 track)
{
    s32 course = gGameMode.cup * 4 + track;

    switch (fe_get_mode_class()) {
    case 0:
        break;
    case 1:
        course += 16;
        break;
    case 2:
    case 3:
        course = gSave.courseOrder[track];
        break;
    }
    return course;
}

s32 char_icon_sprite_get(s32 character)
{
    return gCharIcons[character];
}

void selection_reset(void)
{
    s32 i;

    gGameMode.gpClass = 0;
    gGameMode.timeTrialClass = 0;
    gGameMode.jiggyClass = 0;
    gGameMode.cup = 0;
    gGameMode.track = 0;
    gGameMode.unk24 = -1;
    gGameMode.unk28 = 8;
    for (i = 0; i < 4; i++)
        gGameMode.chosenChars[i] = i;
}

/* The state to go back to when a race is given up */
void pause_quit_state_set(void)
{
    switch (gGameMode.mode) {
    case 1:
        gGameMode.state = 1;
        break;
    case 2:
        if (gLinkMode)
            gGameMode.state = 0x45;
        else
            gGameMode.state = 1;
        break;
    case 4:
        gGameMode.state = 0x33;
        break;
    case 8:
        gGameMode.state = 0x29;
        break;
    case 0x100:
        gGameMode.state = 6;
        break;
    }
}

s32 is_jinjo_class(void)
{
    s32 ret = 0;

    if (fe_get_mode_class() == 3)
        ret = 1;
    return ret;
}

s32 music_volume_get(void)
{
    return gSave.musicVolume;
}

s32 sfx_volume_get(void)
{
    return gSave.sfxVolume;
}

s32 class_race_count(u32 class)
{
    switch (class) {
    case 0:
    case 1:
        return 4;
    case 2:
        return 16;
    case 3:
        return 6;
    }
    return 0;
}

void charsel_cursors_place(void)
{
    s32 i;

    for (i = 0; i < gGameMode.playerCount; i++) {
        s32 character = gGameMode.chosenChars[i];
        struct FeItem *item = &gFe->charCursors[i];

        spr_set_layer(item->sprite, gCharSelectLayers[character].x, 1);
        item->x = gCharSelectPositions[character].x;
        item->y = gCharSelectPositions[character].y;
    }
}

void charsel_name_update(s32 replace)
{
    struct FeItem *item = &gFe->charName;

    if (replace)
        spr_free(item->sprite);
    item->sprite = text_sprite_create(gCharNames[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
    spr_set_layer(item->sprite, 25, 1);
    item->x = gCharSelectNamePos[0] - (gTextWidth >> 1);
}

s32 charsel_char_allowed(s32 character, s32 player)
{
    return 1;
}

void classsel_name_update(s32 class, s32 replace)
{
    struct FeItem *item = &gFe->className.text;

    if (replace)
        spr_free(item->sprite);
    item->sprite = text_sprite_create(gClassNames[class], 1);
    spr_set_layer(item->sprite, 25, 1);
    item->x = gClassSelectNamePos[0] - (gTextWidth >> 1);
    spr_set_layer(gFe->classCursor.sprite, 30, 1);
    gFe->classCursor.x = gFe->classIcons[class].text.x;
    gFe->classCursor.y = gFe->classIcons[class].text.y;
}

void cup_records_refresh(void)
{
    stats_cup_text(&gFe->cupRecords[1], 0);
    stats_cup_text(&gFe->cupRecords[3], 1);
}

void cup_jiggy_stats_refresh(void)
{
    stats_cup_text(&gFe->cupRecords[1], 8);
    stats_cup_text(&gFe->cupRecords[3], 9);
}
