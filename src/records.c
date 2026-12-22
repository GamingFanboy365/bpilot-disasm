/* Records: which classes are open, how many times are beaten, the texts of the record tables */
#include "frontend.h"

struct Time {
    u8 unk0[8];
};

extern const struct Time gRareRaceTimes[32];
extern const struct Time gDefaultRaceTimes[32];
extern const struct Time gRareLapTimes[32];
extern const struct Time gDefaultLapTimes[32];
extern const char *const gNameLetters[];
extern const char gFmtOutOf4[];
extern const char gFmtOutOf24[];

s32 class_is_unlocked(u32 class)
{
    u32 type = gGameMode.gameType;

    switch (type) {
    case 0:
        if (class <= 1)
            return is_unlocked(0x6D + class);
        break;
    case 1:
        return is_unlocked(0x6D + class);
    case 2:
    case 3:
        switch (class) {
        case 0:
            return 1;
        case 1:
            if (type == 2)
                return is_unlocked(UNLOCK_ID(0x99));
            return is_unlocked(UNLOCK_ID(0x9A));
        case 2:
        case 3:
            return 0;
        }
        break;
    }
    return 0;
}

/* Races of the cup won against the times of the game, or against Rare's times */
s32 tt_wins_count(s32 cup)
{
    u32 class = fe_get_mode_class();
    s32 wins = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 course = cup * 4 + i;
        const struct Time *t;

        if (is_unlocked(UNLOCK_ID(0xA1)))
            t = &gRareRaceTimes[course * 2 + class];
        else
            t = &gDefaultRaceTimes[course * 2 + class];
        if (gSave.raceRecords[course * 2 + class] < time_to_frames(t))
            wins++;
    }
    return wins;
}

s32 tt_lap_wins_count(s32 cup)
{
    u32 class = fe_get_mode_class();
    s32 wins = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 course = cup * 4 + i;
        const struct Time *t;

        if (is_unlocked(UNLOCK_ID(0xA1)))
            t = &gRareLapTimes[course * 2 + class];
        else
            t = &gDefaultLapTimes[course * 2 + class];
        if (gSave.lapRecords[course * 2 + class] < time_to_frames(t))
            wins++;
    }
    return wins;
}

/* Jiggy challenges of the cup with a jiggy */
s32 jc_wins_count(s32 cup)
{
    s32 wins = 0;
    u32 class = fe_get_mode_class();
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 n = (cup * 4 + i) * 2 + class;

        if (gSave.jiggies[n])
            wins++;
    }
    return wins;
}

/* kind 0 race times, 1 lap times, 8 challenges, 9 jiggies */
void stats_cup_text(struct FeItem *item, u32 kind)
{
    char *buf = mem_alloc(0x100, 8);
    u32 class;
    s32 i, cup, count;

    if (item->sprite != -1)
        spr_free(item->sprite);
    switch (kind) {
    case 0:
        sprintf(buf, gFmtOutOf4, tt_wins_count(gGameMode.cup));
        break;
    case 1:
        sprintf(buf, gFmtOutOf4, tt_lap_wins_count(gGameMode.cup));
        break;
    case 8:
        sprintf(buf, gFmtOutOf4, jc_wins_count(gGameMode.cup));
        break;
    case 9:
        cup = gGameMode.cup;
        count = 0;
        class = fe_get_mode_class();
        for (i = 0; i < 4; i++)
{
            s32 n = (cup * 4 + i) * 2 + class;

            count += gSave.jiggies[n];
        }
        sprintf(buf, gFmtOutOf24, count);
        break;
    }
    item->sprite = text_sprite_create_str(buf, 1);
    mem_free(buf);
}

/* The three letters of the holder of a course record */
void stats_name_text(struct FeItem *item, s32 lap)
{
    char *buf = mem_alloc(4, 8);
    s32 i;

    buf[4] = 0;                 /* (one byte too far) */
    for (i = 0; i < 3; i++) {
        switch (lap) {
        case 0:
            buf[i] = *gNameLetters[gSave.raceRecordNames[gGameMode.timeTrialClass * 3 + (gGameMode.cup * 4 + gGameMode.track) * 6 + i]];
            break;
        case 1:
            buf[i] = *gNameLetters[gSave.lapRecordNames[gGameMode.timeTrialClass * 3 + (gGameMode.cup * 4 + gGameMode.track) * 6 + i]];
            break;
        }
    }
    if (item->sprite != -1)
        spr_free(item->sprite);
    item->sprite = text_sprite_create_str(buf, 1);
    mem_free(buf);
}

#ifdef VERSION_PROTO
#define COURSE_TIME_X 150
#define COURSE_NAME_X 200
#else
#define COURSE_TIME_X 160
#define COURSE_NAME_X 210
#endif

void course_records_create(s32 noPanel)
{
    struct FeItem *item;

    item = &gFe->courseRecords[0];
    item->sprite = text_sprite_create(135, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 70 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->courseRecords[2].sprite = -1;
    fe_time_sprite(&gFe->courseRecords[2], 0);
    item = &gFe->courseRecords[2];
    spr_set_layer(item->sprite, 25, 0);
    item->x = COURSE_TIME_X - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->courseRecords[4].sprite = -1;
    stats_name_text(&gFe->courseRecords[4], 0);
    item = &gFe->courseRecords[4];
    spr_set_layer(item->sprite, 25, 0);
    item->x = COURSE_NAME_X - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    item = &gFe->courseRecords[1];
    item->sprite = text_sprite_create(136, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 70 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->courseRecords[3].sprite = -1;
    fe_time_sprite(&gFe->courseRecords[3], 1);
    item = &gFe->courseRecords[3];
    spr_set_layer(item->sprite, 25, 0);
    item->x = COURSE_TIME_X - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->courseRecords[5].sprite = -1;
    stats_name_text(&gFe->courseRecords[5], 1);
    item = &gFe->courseRecords[5];
    spr_set_layer(item->sprite, 25, 0);
    item->x = COURSE_NAME_X - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    if (noPanel) {
        gFe->courseRecords[6].sprite = -1;
    } else {
        gFe->courseRecords[0].y += 2;
        gFe->courseRecords[2].y += 2;
        gFe->courseRecords[4].y += 2;
        item = &gFe->courseRecords[6];
        item->sprite = spr_create(panel_sprite_by_width(220));
        spr_set_layer(item->sprite, 30, 0);
        item->x = 120;
        item->y = 150;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;
    }
}

void course_records_draw(s32 hideLast)
{
    fe_item_draw(&gFe->courseRecords[0]);
    fe_item_draw(&gFe->courseRecords[2]);
    fe_item_draw(&gFe->courseRecords[4]);
    fe_item_draw(&gFe->courseRecords[1]);
    fe_item_draw(&gFe->courseRecords[3]);
    fe_item_draw(&gFe->courseRecords[5]);
    if (!hideLast)
        fe_item_draw(&gFe->courseRecords[6]);
}

void cup_records_create(void)
{
    struct FeItem *item;

    item = &gFe->cupRecords[0];
    item->sprite = text_sprite_create(141, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->cupRecords[1].sprite = -1;
    stats_cup_text(&gFe->cupRecords[1], 0);
    item = &gFe->cupRecords[1];
    spr_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    item = &gFe->cupRecords[2];
    item->sprite = text_sprite_create(142, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->cupRecords[3].sprite = -1;
    stats_cup_text(&gFe->cupRecords[3], 1);
    item = &gFe->cupRecords[3];
    spr_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;
}

void cup_jiggy_stats_create(void)
{
    struct FeItem *item;

    item = &gFe->cupRecords[0];
    item->sprite = text_sprite_create(300, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->cupRecords[1].sprite = -1;
    stats_cup_text(&gFe->cupRecords[1], 8);
    item = &gFe->cupRecords[1];
    spr_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 137;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    item = &gFe->cupRecords[2];
    item->sprite = text_sprite_create(301, 1);
    spr_set_layer(item->sprite, 25, 0);
    item->x = 100 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;

    gFe->cupRecords[3].sprite = -1;
    stats_cup_text(&gFe->cupRecords[3], 9);
    item = &gFe->cupRecords[3];
    spr_set_layer(item->sprite, 25, 0);
    item->x = 190 - (gTextWidth >> 1);
    item->y = 147;
    item->flags = 0;
    item->slideFrom = 1;
    item->slideDelay = 0;
}

void cup_records_draw(void)
{
    fe_item_draw(&gFe->cupRecords[0]);
    fe_item_draw(&gFe->cupRecords[1]);
    fe_item_draw(&gFe->cupRecords[2]);
    fe_item_draw(&gFe->cupRecords[3]);
}
