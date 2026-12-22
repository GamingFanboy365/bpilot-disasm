/* Records: which classes are open, how many times are beaten, the texts of the record tables */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

struct Time {
    u8 unk0[8];
};

extern const struct Time gRareRaceTimes[16][2];
extern const struct Time gTargetRaceTimes[16][2];
extern const struct Time gRareLapTimes[16][2];
extern const struct Time gTargetLapTimes[16][2];
extern const char *const gNameLetters[];
extern const char gFmtOutOf4[];
extern const char gFmtOutOf24[];

/* All records of the class better than the times of the game or, once those are open, Rare's */
s32 tt_all_times_beaten(s32 class)
{
    s32 rare = unlock_flag_test(0x58);
    s32 beaten = 1;
    s32 i, race, lap;

    for (i = 0; i < 16; i++) {
        if (rare) {
            race = time_to_frames(&gRareRaceTimes[i][class]);
            lap = time_to_frames(&gRareLapTimes[i][class]);
        } else {
            race = time_to_frames(&gTargetRaceTimes[i][class]);
            lap = time_to_frames(&gTargetLapTimes[i][class]);
        }
        if (gSaveData.raceRecords[i][class] >= race || gSaveData.lapRecords[i][class] >= lap) {
            beaten = 0;
            break;
        }
    }
    return beaten;
}

s32 tt_race_record_is_default(s32 course, s32 class)
{
    const struct Time *t;
    s32 same;
    s32 time;

    if (unlock_flag_test(0x58))
        t = &gRareRaceTimes[course][class];
    else
        t = &gTargetRaceTimes[course][class];
    time = time_to_frames(t);
    same = 0;
    if (gSaveData.raceRecords[course][class] == time)
        same = 1;
    return same;
}

s32 tt_lap_record_is_default(s32 course, s32 class)
{
    const struct Time *t;
    s32 same;
    s32 time;

    if (unlock_flag_test(0x58))
        t = &gRareLapTimes[course][class];
    else
        t = &gTargetLapTimes[course][class];
    time = time_to_frames(t);
    same = 0;
    if (gSaveData.lapRecords[course][class] == time)
        same = 1;
    return same;
}

/* Class of the mode that is being chosen */
u32 tt_class_index(void)
{
    switch (gGameMode.gameType) {
    case 0:
    case 3:
        return gGameMode.gpClass;
    case 1:
        return gGameMode.timeTrialClass;
    case 2:
        return gGameMode.jiggyClass;
    }
    return 0;
}

s32 class_is_unlocked(u32 class)
{
    u32 type = gGameMode.gameType;

    switch (type) {
    case 1:
    case 2:
        switch (class) {
        case 0:
            return 1;
        case 1:
            if (type == 1)
                return unlock_flag_test(0x98);
            return unlock_flag_test(0x99);
        case 2:
            return 0;
        }
        break;
    case 0:
        return unlock_flag_test(class + 0x6D);
    }
    return 0;
}

/* kind 0 record, 1 lap record, 2 this race, 3-7 its laps */
void fe_time_sprite(struct FeItem *item, u32 kind)
{
    s32 time;
    char *buf = heap_alloc(0x100, 8);

    switch (kind) {
    case 0:
        time = gSaveData.raceRecords[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass];
        if (item->sprite != -1)
            sprite_destroy(item->sprite);
        break;
    case 1:
        time = gSaveData.lapRecords[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass];
        if (item->sprite != -1)
            sprite_destroy(item->sprite);
        item->sprite = text_create(buf, 2);     /* (before the text is there) */
        break;
    case 2:
        time = gGameMode.raceTime;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        time = gGameMode.lapTimes[kind - 3];
        break;
    default:
        time = -1;
        break;
    }
    format_time(buf, time, 14);
    item->sprite = text_create(buf, 2);
    heap_free(buf);
}

/* kind 0 race times, 1 lap times, 8 challenges, 9 jiggies */
void stats_cup_text(struct FeItem *item, u32 kind)
{
    char *buf = heap_alloc(0x100, 8);
    s32 class = tt_class_index();
    s32 count = 0;
    s32 i, course, time;

    if (item->sprite != -1)
        sprite_destroy(item->sprite);
    switch (kind) {
    case 0:
        for (i = 0; i < 4; i++) {
            const struct Time *t;

            course = gGameMode.cup * 4 + i;
            if (unlock_flag_test(0x9D))
                t = &gRareRaceTimes[course][class];
            else
                t = &gTargetRaceTimes[course][class];
            if (gSaveData.raceRecords[course][class] < time_to_frames(t))
                count++;
        }
        str_format(buf, gFmtOutOf4, count);
        break;
    case 1:
        for (i = 0; i < 4; i++) {
            const struct Time *t;

            course = gGameMode.cup * 4 + i;
            if (unlock_flag_test(0x9D))
                t = &gRareLapTimes[course][class];
            else
                t = &gTargetLapTimes[course][class];
            if (gSaveData.lapRecords[course][class] < time_to_frames(t))
                count++;
        }
        str_format(buf, gFmtOutOf4, count);
        break;
    case 8:
        for (i = 0; i < 4; i++) {
            course = gGameMode.cup * 4 + i;
            if (gSaveData.jiggies[course][tt_class_index()])
                count++;
        }
        str_format(buf, gFmtOutOf4, count);
        break;
    case 9:
        for (i = 0; i < 4; i++) {
            course = gGameMode.cup * 4 + i;
            count += gSaveData.jiggies[course][tt_class_index()];
        }
        str_format(buf, gFmtOutOf24, count);
        break;
    }
    item->sprite = text_create(buf, 2);
    heap_free(buf);
}

/* The three letters of the holder of a course record */
void stats_name_text(struct FeItem *item, s32 lap)
{
    char *buf = heap_alloc(4, 8);
    s32 i;

    buf[4] = 0;                 /* (one byte too far) */
    for (i = 0; i < 3; i++) {
        switch (lap) {
        case 0:
            buf[i] = *gNameLetters[gSaveData.raceRecordNames[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass][i]];
            break;
        case 1:
            buf[i] = *gNameLetters[gSaveData.lapRecordNames[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass][i]];
            break;
        }
    }
    if (item->sprite != -1)
        sprite_destroy(item->sprite);
    item->sprite = text_create(buf, 2);
    heap_free(buf);
}

void course_records_create(s32 noPanel)
{
    struct FeItem *item;

    item = &gMenuState->courseRecords[0];
    item->sprite = text_create_by_id(0x68, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 70 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->courseRecords[2].sprite = -1;
    fe_time_sprite(&gMenuState->courseRecords[2], 0);
    item = &gMenuState->courseRecords[2];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 150 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->courseRecords[4].sprite = -1;
    stats_name_text(&gMenuState->courseRecords[4], 0);
    item = &gMenuState->courseRecords[4];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 200 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    item = &gMenuState->courseRecords[1];
    item->sprite = text_create_by_id(0x69, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 70 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->courseRecords[3].sprite = -1;
    fe_time_sprite(&gMenuState->courseRecords[3], 1);
    item = &gMenuState->courseRecords[3];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 150 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->courseRecords[5].sprite = -1;
    stats_name_text(&gMenuState->courseRecords[5], 1);
    item = &gMenuState->courseRecords[5];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 200 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    if (noPanel) {
        gMenuState->courseRecords[6].sprite = -1;
    } else {
        gMenuState->courseRecords[0].y += 2;
        gMenuState->courseRecords[2].y += 2;
        gMenuState->courseRecords[4].y += 2;
        item = &gMenuState->courseRecords[6];
        item->sprite = sprite_create(title_panel_sprite_by_width(220));
        sprite_set_layer(item->sprite, 30, 0);
        item->x = 120;
        item->y = 150;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;
    }
}

void course_records_draw(s32 hideLast)
{
    fe_item_draw(&gMenuState->courseRecords[0]);
    fe_item_draw(&gMenuState->courseRecords[2]);
    fe_item_draw(&gMenuState->courseRecords[4]);
    fe_item_draw(&gMenuState->courseRecords[1]);
    fe_item_draw(&gMenuState->courseRecords[3]);
    fe_item_draw(&gMenuState->courseRecords[5]);
    if (!hideLast)
        fe_item_draw(&gMenuState->courseRecords[6]);
}

void cup_records_create(void)
{
    struct FeItem *item;

    item = &gMenuState->cupRecords[0];
    item->sprite = text_create_by_id(0x6E, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->cupRecords[1].sprite = -1;
    stats_cup_text(&gMenuState->cupRecords[1], 0);
    item = &gMenuState->cupRecords[1];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    item = &gMenuState->cupRecords[2];
    item->sprite = text_create_by_id(0x6F, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->cupRecords[3].sprite = -1;
    stats_cup_text(&gMenuState->cupRecords[3], 1);
    item = &gMenuState->cupRecords[3];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;
}

void cup_jiggy_stats_create(void)
{
    struct FeItem *item;

    item = &gMenuState->cupRecords[0];
    item->sprite = text_create_by_id(0xFD, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->cupRecords[1].sprite = -1;
    stats_cup_text(&gMenuState->cupRecords[1], 8);
    item = &gMenuState->cupRecords[1];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    item = &gMenuState->cupRecords[2];
    item->sprite = text_create_by_id(0xFE, 2);
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gMenuState->cupRecords[3].sprite = -1;
    stats_cup_text(&gMenuState->cupRecords[3], 9);
    item = &gMenuState->cupRecords[3];
    sprite_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;
}

void cup_records_draw(void)
{
    fe_item_draw(&gMenuState->cupRecords[0]);
    fe_item_draw(&gMenuState->cupRecords[1]);
    fe_item_draw(&gMenuState->cupRecords[2]);
    fe_item_draw(&gMenuState->cupRecords[3]);
}

#endif
