/* The time sheet after a time trial: laps, total and the records of the course */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define SHEET_LEAVE 10
#else
#define SHEET_LEAVE STEP_LEAVE
#endif

#ifndef FIN
#define FIN 5
#endif
struct LapTimeRow {
    s32 y;
    s32 text;
    s32 slideFrom;
};

extern const struct LapTimeRow gLapTimeRows[3];
extern const struct FePos gResultsBackdropPos;

extern void course_records_create(s32 noPanel);
extern void course_records_draw(s32 hideLast);
extern void pages_award(s32 pages);
extern s32 autosave_screen_update(void);

s32 state_55_timetrial_timesheet(void)
{
    struct FeItem *item;
    s32 i, j, k;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        fe_bg_request(3, 0);
        fe_title_bar_create(track_name_text_get(gGameMode.track), 2, 2, 10);
        gFe->windowFlags = 3;
        if (gFe->newRaceRecord) {
            for (j = 0; j < 3; j++)
                gSave.raceRecordNames[gGameMode.timeTrialClass * 3 + (gGameMode.cup * 4 + gGameMode.track) * 6 + j] = gSave.defaultName[j];
        }
        if (gFe->newLapRecord) {
            for (j = 0; j < 3; j++)
                gSave.lapRecordNames[gGameMode.timeTrialClass * 3 + (gGameMode.cup * 4 + gGameMode.track) * 6 + j] = gSave.defaultName[j];
        }
        if (gFe->pagesWon) {
            pages_award(gFe->pagesWon);
            gFe->pagesWon = 0;
        }
        for (i = 0; i < gGameMode.lapCount; i++) {
            item = &gFe->lapNames[i];
            item->sprite = text_sprite_create(gLapTimeRows[i].text, 1);
            spr_set_layer(item->sprite, 25, 0);
            item->x = 70 - (gTextWidth >> 1);
            item->y = gLapTimeRows[i].y - 11;
            item->flags = 0;
            item->slideFrom = gLapTimeRows[i].slideFrom;
            item->slideDelay = 0;

            item = &gFe->lapTimes[i];
            fe_time_sprite(item, i + 3);
            spr_set_layer(item->sprite, 25, 0);
            item->x = 160 - (gTextWidth >> 1);
            item->y = gLapTimeRows[i].y - 11;
            item->flags = 0;
            item->slideFrom = gLapTimeRows[i].slideFrom;
            item->slideDelay = 0;
        }
        item = &gFe->totalName;
        item->sprite = text_sprite_create(140, 1);
        spr_set_layer(item->sprite, 25, 0);
        item->x = 70 - (gTextWidth >> 1);
        item->y = 84;
        item->flags = 0;
        item->slideFrom = 3;
        item->slideDelay = 0;

        item = &gFe->totalTime;
        fe_time_sprite(item, 2);
        spr_set_layer(item->sprite, 25, 0);
        item->x = 160 - (gTextWidth >> 1);
        item->y = 84;
        item->flags = 0;
        item->slideFrom = 3;
        item->slideDelay = 0;

        course_records_create(1);
        spr_res_load(SPRITE_ID(99));
        gFe->backdrop.sprite = spr_create(SPRITE_ID(99));
        spr_set_layer(gFe->backdrop.sprite, 40, 1);
        spr_set_scale(gFe->backdrop.sprite, 0x180, 0x180, 0);
        gFe->backdrop.x = gResultsBackdropPos.x;
        gFe->backdrop.y = gResultsBackdropPos.y;
        gFe->backdrop.flags = 0x80;
        gFe->backdrop.slideFrom = 1;
        gFe->backdrop.slideDelay = 20;
        fe_slide_setup(40, 5, 4);
        gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
        case 7:
            gFe->step = SHEET_LEAVE;
            break;
        }
        break;
    case SHEET_LEAVE:
        if ((gFe->newRaceRecord || gFe->newLapRecord) && all_times_beaten(gGameMode.timeTrialClass)
#ifndef VERSION_PROTO
            && !is_unlocked(122)
#endif
        ) {
#ifdef VERSION_PROTO
            if (gFe->bgFade == 8)
                gFe->bgFade = 9;
#else
            if (gFe->bgFade == 8)
                fe_windows_fade_out();
#endif
            if (fe_leave_wipe_update(2)) {
                fe_goto_state(56);
                return 1;
            }
            return 0;
        }
        if (gFe->autosaveStep) {
            done = 1;
        } else if (fe_leave_wipe_update(1)) {
            gFe->title.text.y = -40;
            gFe->title.panel.y = -40;
            fe_windows_close();
            done = 1;
        }
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gFe->newRaceRecord || gFe->newLapRecord) {
            done = 0;
            if (autosave_screen_update())
                done = 1;
        }
        if (done) {
            fe_goto_state(51);
            return 1;
        }
        return 0;
    }
    spr_anim_loop(gFe->backdrop.sprite, 0x40);
    fe_item_draw(&gFe->backdrop);
    for (k = 0; k < gGameMode.lapCount; k++) {
        fe_item_draw(&gFe->lapNames[k]);
        fe_item_draw(&gFe->lapTimes[k]);
    }
    fe_item_draw(&gFe->totalName);
    fe_item_draw(&gFe->totalTime);
    gFe->blinkTimer += 6;
    if (gFe->blinkTimer >= 0) {
        if (gFe->newRaceRecord) {
            gFe->courseRecords[0].flags &= ~0x40;
            gFe->courseRecords[2].flags &= ~0x40;
            gFe->courseRecords[4].flags &= ~0x40;
            gFe->totalName.flags &= ~0x40;
            gFe->totalTime.flags &= ~0x40;
        }
        if (gFe->newLapRecord) {
            gFe->courseRecords[1].flags &= ~0x40;
            gFe->courseRecords[3].flags &= ~0x40;
            gFe->courseRecords[5].flags &= ~0x40;
            gFe->lapNames[gFe->bestLap].flags &= ~0x40;
            gFe->lapTimes[gFe->bestLap].flags &= ~0x40;
        }
    } else {
        if (gFe->newRaceRecord) {
            gFe->courseRecords[0].flags |= 0x40;
            gFe->courseRecords[2].flags |= 0x40;
            gFe->courseRecords[4].flags |= 0x40;
            gFe->totalName.flags |= 0x40;
            gFe->totalTime.flags |= 0x40;
        }
        if (gFe->newLapRecord) {
            gFe->courseRecords[1].flags |= 0x40;
            gFe->courseRecords[3].flags |= 0x40;
            gFe->courseRecords[5].flags |= 0x40;
            gFe->lapNames[gFe->bestLap].flags |= 0x40;
            gFe->lapTimes[gFe->bestLap].flags |= 0x40;
        }
    }
    course_records_draw(1);
    return 0;
}
