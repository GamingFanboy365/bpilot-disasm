/* Front end: the state handlers that only choose the parameters of a shared screen */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_frontend.h"

extern s32 gNextMainMode;
extern s16 gSelectedLevel;
extern const s32 gRosetteNextStates[4];
extern const s32 gJiggyPages[7];
extern const s32 gJiggySpeeches[7][2];
extern const s32 gFullCupPoints[4];

extern s32 credits_reset(void);
extern void cup_unlock(s32 cup, s32 class);
extern void class_unlock(s32 class);
extern void pages_award(s32 pages);
extern s32 tt_all_times_beaten(s32 class);
extern s32 tt_race_record_is_default(s32 course, s32 class);
extern s32 tt_lap_record_is_default(s32 course, s32 class);

s32 state_13_gp_boss_result_speech(void);
s32 state_21_jinjo_race(void);
s32 state_26_endurance_race(void);
void local_place_calc(void);
void trophy_store(s32 trophy);

s32 state_03_gp_char(void)
{
    if (unlock_flag_test(0x9E))
        return menu_character_select(4, 1);
    return menu_character_select(5, 1);
}

s32 state_04_gp_plane(void)
{
    return planesel_update(5, 1);
}

s32 state_05_gp_class(void)
{
    s32 next, kind;

    switch (gGameMode.gpClass) {
    case 0:
        if (gLinkActive || unlock_flag_test(1)) {
            next = 7;
            kind = 1;
        } else {
            next = 6;
            kind = 2;
        }
        break;
    case 1:
        if (gLinkActive || unlock_flag_test(0x17)) {
            next = 7;
            kind = 1;
        } else {
            next = 6;
            kind = 2;
        }
        break;
    case 3:
        if (gLinkActive || unlock_flag_test(0x34)) {
            next = 0x14;
            kind = 3;
        } else {
            next = 0x13;
            kind = 2;
        }
        break;
    case 2:
        if (gLinkActive || unlock_flag_test(0x2D)) {
            next = 0x19;
            kind = 3;
        } else {
            next = 0x18;
            kind = 2;
        }
        break;
    default:
        kind = -1;
        next = -1;
        break;
    }
    return classsel_update(&gGameMode.gpClass, next, kind);
}

s32 state_06_gp_intro_speech(void)
{
    switch (gGameMode.gpClass) {
    case 0:
        return speech_update(1, 7, 2);
    case 1:
        return speech_update(0x17, 7, 2);
    }
    return 0;
}

/* The first visit to a cup goes through its speech */
s32 state_07_gp_cup(void)
{
    s32 speech;
    s32 i;

    for (i = 0; i < 8; i++)
        gGameMode.points[i] = 0;
    switch (gGameMode.gpClass) {
    case 0:
        speech = gGameMode.cup + 2;
        break;
    case 1:
        speech = gGameMode.cup + 0x18;
        break;
    case 2:
        speech = 0x2D;
        break;
    case 3:
        speech = 0x34;
        break;
    default:
        speech = -1;
        break;
    }
    if (gLinkActive || unlock_flag_test(speech))
        return cupsel_update(9, 3);
    return cupsel_update(8, 2);
}

s32 state_08_gp_cup_speech(void)
{
    s32 speech;

    switch (gGameMode.gpClass) {
    case 0:
        speech = gGameMode.cup + 2;
        break;
    case 1:
        speech = gGameMode.cup + 0x18;
        break;
    default:
        speech = -1;
        break;
    }
    return speech_update(speech, 9, 3);
}

s32 state_09_gp_race(void)
{
    return race_start(10);
}

s32 state_10_gp_results(void)
{
    return results_update();
}

s32 state_11_gp_result_speech(void)
{
    if (gGameMode.localPlace <= 2)
        return speech_update(gp_result_speech_id(), 12, 3);
    switch (gGameMode.gpClass) {
    case 0:
        return speech_update(10, 1, 2);
    case 1:
        return speech_update(0x20, 1, 2);
    }
    return 0;
}

s32 state_12_gp_boss_race(void)
{
    return race_start(15);
}

s32 state_15_gp_rosette(void)
{
    switch (gGameMode.gpClass) {
    case 0:
    case 1:
        if (gGameMode.feReturn == 2) {
            gGameMode.state = gRosetteNextStates[tt_class_index()];
            return state_13_gp_boss_result_speech();
        }
    case 2:
    case 3:
        return rosette_page_update(gRosetteNextStates[tt_class_index()], -1);
    }
    return 0;
}

/* The boss after the race: a win opens the next cup, the last one the next class */
s32 state_13_gp_boss_result_speech(void)
{
    if (gMenuState->step == 0)
        gGameMode.lastGameType = -1;
    switch (gGameMode.gpClass) {
    case 0:
        switch ((u32)gGameMode.cup) {
        case 0:
            if (gGameMode.feReturn == 1) {
                cup_unlock(1, 0);
                return speech_update(0xF, 1, 2);
            }
            return speech_update(0x10, 14, 2);
        case 1:
            if (gGameMode.feReturn == 1) {
                cup_unlock(2, 0);
                return speech_update(0x11, 1, 2);
            }
            return speech_update(0x12, 14, 2);
        case 2:
            if (gGameMode.feReturn == 1) {
                cup_unlock(3, 0);
                return speech_update(0x13, 1, 2);
            }
            return speech_update(0x14, 14, 2);
        case 3:
            if (gGameMode.feReturn == 1) {
                save_flag_set(0x8E);
                class_unlock(1);
                return speech_update(0x15, 16, 3);
            }
            return speech_update(0x16, 14, 2);
        }
        return 0;
    case 1:
        switch ((u32)gGameMode.cup) {
        case 0:
            if (gGameMode.feReturn == 1) {
                cup_unlock(1, 1);
                return speech_update(0x25, 1, 2);
            }
            return speech_update(0x26, 14, 2);
        case 1:
            if (gGameMode.feReturn == 1) {
                cup_unlock(2, 1);
                return speech_update(0x27, 1, 2);
            }
            return speech_update(0x28, 14, 2);
        case 2:
            if (gGameMode.feReturn == 1) {
                cup_unlock(3, 1);
                return speech_update(0x29, 1, 2);
            }
            return speech_update(0x2A, 14, 2);
        case 3:
            if (gGameMode.feReturn == 1) {
                class_unlock(2);
                return speech_update(0x2B, 16, 3);
            }
            return speech_update(0x2C, 14, 2);
        }
        return 0;
    }
    return 0;
}

/* The credits fly over a course */
s32 state_16_credits_flight(void)
{
    gNextMainMode = 1;
    gGameMode.mode = 0x80;
    gSelectedLevel = credits_reset();
    return 0;
}

s32 state_14_gp_boss_retry(void)
{
    return confirm_update(0x64, 0x65, 12, 1);
}

s32 state_18_restart_confirm(void)
{
    return confirm_update(0x21, 0x22, 3, 0x11);
}

s32 state_19_jinjo_speech(void)
{
    return speech_update(0x34, 0x14, 2);
}

/* Six different courses of the 32 */
s32 state_20_jinjo_setup(void)
{
    s32 i, j, course, used;

    for (i = 0; i < 6; i++) {
        do {
            course = rand(32);
            used = 0;
            for (j = 0; j < i; j++) {
                if (gSaveData.courseOrder[i] == course)
                    used = 1;
            }
        } while (used);
        gSaveData.courseOrder[i] = course;
    }
    gGameMode.cup = 0;
    gGameMode.track = 0;
    race_points_clear();
    gGameMode.state = 0x15;
    return state_21_jinjo_race();
}

s32 state_21_jinjo_race(void)
{
    return race_start(0x16);
}

s32 state_22_jinjo_results(void)
{
    return results_update();
}

s32 state_23_jinjo_result_speech(void)
{
    if (gMenuState->step == 0) {
        local_place_calc();
        trophy_store(8);
    }
    if (gGameMode.localPlace <= 2) {
        save_flag_set(0x8C);
        save_flag_set(0x91);
        return speech_update(gp_result_speech_id(), 1, 2);
    }
    return speech_update(0x3A, 1, 2);
}

s32 state_24_endurance_speech(void)
{
    return speech_update(0x2D, 0x19, 3);
}

s32 state_25_endurance_setup(void)
{
    s32 i;

    for (i = 0; i < 16; i++)
        gSaveData.courseOrder[i] = i;
    gGameMode.cup = 0;
    gGameMode.track = 0;
    race_points_clear();
    gGameMode.state = 0x1A;
    return state_26_endurance_race();
}

s32 state_26_endurance_race(void)
{
    return race_start(0x1B);
}

s32 state_27_endurance_results(void)
{
    return results_update();
}

s32 state_28_endurance_result_speech(void)
{
    if (gMenuState->step == 0) {
        local_place_calc();
        trophy_store(9);
    }
    if (gGameMode.localPlace <= 2) {
        save_flag_set(0x8D);
        save_flag_set(0x90);
        return speech_update(gp_result_speech_id(), 1, 2);
    }
    return speech_update(0x33, 1, 2);
}

/* No choice of the plane here, but the flag is still asked for */
s32 state_29_jiggy_char(void)
{
    unlock_flag_test(0x9E);
    return menu_character_select(0x1E, 1);
}

/* Bottles gives the standard, Grunty the expert plane */
s32 state_30_jiggy_class(void)
{
    s32 done;

    switch (gGameMode.jiggyClass) {
    case 0:
        if (unlock_flag_test(0x3B))
            done = classsel_update(&gGameMode.jiggyClass, 0x20, 1);
        else
            done = classsel_update(&gGameMode.jiggyClass, 0x1F, 2);
        break;
    case 1:
        if (unlock_flag_test(0x48))
            done = classsel_update(&gGameMode.jiggyClass, 0x20, 1);
        else
            done = classsel_update(&gGameMode.jiggyClass, 0x1F, 2);
        break;
    default:
        done = 0;
        break;
    }
    if (done) {
        switch (gGameMode.jiggyClass) {
        case 0:
            gGameMode.plane = 0;
            break;
        case 1:
            gGameMode.plane = 1;
            break;
        }
    }
    return done;
}

s32 state_31_jiggy_speech(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        return speech_update(0x3B, 0x20, 2);
    case 1:
        return speech_update(0x48, 0x20, 2);
    }
    return 0;
}

s32 state_32_jiggy_cup(void)
{
    return cupsel_update(0x21, 0);
}

s32 state_33_jiggy_track(void)
{
    return tracksel_update(0x22, 3);
}

s32 state_34_jiggy_race(void)
{
    return race_start(0x23);
}

/* Pages for the jiggies collected */
s32 state_35_jiggy_result_speech(void)
{
    if (gMenuState->step == 0) {
        if (gGameMode.feReturn == 1) {
            s32 old = gSaveData.jiggies[gGameMode.cup * 4 + gGameMode.track][gGameMode.jiggyClass];

            gMenuState->newJiggies = gGameMode.jiggyPages > old;
            if (gMenuState->newJiggies) {
                pages_award(gJiggyPages[gGameMode.jiggyPages] - gJiggyPages[old]);
                gSaveData.jiggies[gGameMode.cup * 4 + gGameMode.track][gGameMode.jiggyClass] = gGameMode.jiggyPages;
            }
        } else {
            gMenuState->newJiggies = 0;
        }
    }
    if (gGameMode.feReturn == 1)
        return speech_update(gJiggySpeeches[gGameMode.jiggyPages][gGameMode.jiggyClass], 0x21, 2);
    switch (gGameMode.jiggyClass) {
    case 0:
        return speech_update(0x46, 0x21, 2);
    case 1:
        return speech_update(0x52, 0x21, 2);
    }
    return 0;
}

s32 state_36_jiggy_rosette(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        return rosette_page_update(1, 4);
    case 1:
        return rosette_page_update(1, 5);
    }
    return 0;
}

s32 state_37_timetrial_char(void)
{
    if (unlock_flag_test(0x9E))
        return menu_character_select(0x26, 1);
    return menu_character_select(0x27, 1);
}

s32 state_38_timetrial_plane(void)
{
    return planesel_update(0x27, 1);
}

s32 state_39_timetrial_class(void)
{
    s32 next, kind;

    if (!gLinkActive && unlock_flag_test(0x9D) && !unlock_flag_test(0x58)) {
        next = 0x29;
        kind = 2;
    } else {
        switch (gGameMode.timeTrialClass) {
        case 0:
            if (gLinkActive || unlock_flag_test(0x54)) {
                next = 0x2A;
                kind = 1;
            } else {
                next = 0x28;
                kind = 2;
            }
            break;
        case 1:
            if (gLinkActive || unlock_flag_test(0x56)) {
                next = 0x2A;
                kind = 1;
            } else {
                next = 0x28;
                kind = 2;
            }
            break;
        default:
            kind = -1;
            next = -1;
            break;
        }
    }
    return classsel_update(&gGameMode.timeTrialClass, next, kind);
}

s32 state_40_timetrial_speech(void)
{
    switch (gGameMode.timeTrialClass) {
    case 0:
        return speech_update(0x54, 0x2A, 2);
    case 1:
        return speech_update(0x56, 0x2A, 2);
    }
    return 0;
}

s32 state_41_timetrial_rare_speech(void)
{
    return speech_update(0x58, 0x2A, 2);
}

s32 state_42_timetrial_cup(void)
{
    return cupsel_update(0x2B, 0);
}

s32 state_43_timetrial_track(void)
{
    return tracksel_update(0x2C, 3);
}

s32 state_44_timetrial_race(void)
{
    if (gLinkActive)
        return race_start(0x32);
    return race_start(0x2D);
}

/* New records and the pages for them; name entry only for a new record */
s32 state_45_timetrial_check_records(void)
{
    s32 i;

    fe_open_page(3);
    menu_set_background(3, 0);
    gMenuState->bestLap = 0;
    gGameMode.raceTime = 0;
    for (i = 0; i < gGameMode.lapCount; i++) {
        gGameMode.raceTime += gGameMode.lapTimes[i];
        if (gGameMode.lapTimes[i] < gGameMode.lapTimes[gMenuState->bestLap])
            gMenuState->bestLap = i;
    }
    gMenuState->pagesWon = 0;
    if (gGameMode.raceTime < gSaveData.raceRecords[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass]) {
        if (tt_race_record_is_default(gGameMode.cup * 4 + gGameMode.track, tt_class_index())) {
            if (unlock_flag_test(0x58))
                gMenuState->pagesWon += 15;
            else
                gMenuState->pagesWon += 10;
        }
        gMenuState->newRaceRecord = 1;
        gSaveData.raceRecords[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass] = gGameMode.raceTime;
    } else {
        gMenuState->newRaceRecord = 0;
    }
    if (gGameMode.lapTimes[gMenuState->bestLap] < gSaveData.lapRecords[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass]) {
        if (tt_lap_record_is_default(gGameMode.cup * 4 + gGameMode.track, tt_class_index())) {
            if (unlock_flag_test(0x58))
                gMenuState->pagesWon += 15;
            else
                gMenuState->pagesWon += 10;
        }
        gMenuState->newLapRecord = 1;
        gSaveData.lapRecords[gGameMode.cup * 4 + gGameMode.track][gGameMode.timeTrialClass] = gGameMode.lapTimes[gMenuState->bestLap];
    } else {
        gMenuState->newLapRecord = 0;
    }
    gMenuState->step = STEP_LEAVE;
    if (gMenuState->newRaceRecord || gMenuState->newLapRecord)
        fe_goto_state(0x2E);
    else
        fe_goto_state(0x2F);
    return 1;
}

/* Multiplayer: the winner's face */
s32 state_50_multi_result(void)
{
    s32 done = 0;
    s32 character;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(11);
        wipe_start_full(1, 1);
        menu_set_background(3, 3);
        character = gGameMode.racers[gGameMode.myLinkId].rank;
        gMenuState->multiFace = sprite_create(0x41);
        sprite_set_layer(gMenuState->multiFace, 25, 0);
        sprite_set_frame(gMenuState->multiFace, character << 8);
        gMenuState->step = 1;
        break;
    case 1:
        if (wipe_update())
            gMenuState->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gMenuState->step = 5;
        break;
    case 5:
        switch ((u32)gMenuState->action[0]) {
        case 5:
        case 6:
        case 7:
            wipe_start_full(1, 0);
            gMenuState->step = STEP_LEAVE;
            break;
        }
        break;
    case STEP_LEAVE:
        if (wipe_update()) {
            REG16(0x04000000) &= 0x9FFF;
            fe_goto_state(0x25);
            done = 1;
        }
        break;
    }
    sprite_draw_at(gMenuState->multiFace, 168, 34, 0);
    if (done)
        return 1;
    return 0;
}

s32 state_46_timetrial_name(void)
{
    return name_entry_update(0x2F);
}

s32 state_48_timetrial_result_speech(void)
{
    s32 speech, beaten;
    s32 rare = unlock_flag_test(0x58);

    switch (gGameMode.timeTrialClass) {
    case 0:
        save_flag_set(0x94);
        if (rare)
            speech = 0x59;
        else
            speech = 0x55;
        beaten = tt_all_times_beaten(1);
        break;
    case 1:
        save_flag_set(0x95);
        if (rare) {
            speech = 0x5A;
        } else {
            save_flag_set(0x95);
            speech = 0x57;
        }
        beaten = tt_all_times_beaten(0);
        break;
    default:
        speech = 0;
        beaten = 0;
        break;
    }
    if (beaten) {
        gSaveData.noticeFlags |= 8;
        if (rare)
            save_flag_set(0x7A);
        else
            save_flag_set(0x79);
    }
    return speech_update(speech, 0x31, 2);
}

s32 state_49_timetrial_rosette(void)
{
    if (unlock_flag_test(0x7A))
        return rosette_page_update(1, 8);
    switch (gGameMode.timeTrialClass) {
    case 0:
        return rosette_page_update(1, 6);
    case 1:
        return rosette_page_update(1, 7);
    }
    return 0;
}

/* One of three greetings after the first visit */
s32 state_51_cheato(void)
{
    if (gMenuState->step == 0)
        gMenuState->pagesBefore = gSaveData.cheatoPages;
    if (!unlock_flag_test(0x5B))
        return speech_update(0x5B, 1, 2);
    switch (rand(3)) {
    case 0:
        return speech_update(0x5C, 1, 2);
    case 1:
        return speech_update(0x5D, 1, 2);
    case 2:
        return speech_update(0x5E, 1, 2);
    }
    return -1;
}

/* Place of the local player: the number of racers with more points */
void local_place_calc(void)
{
    s8 i;
    s32 points = gGameMode.points[gGameMode.myLinkId];

    gGameMode.localPlace = 0;
    for (i = 0; i < 8; i++) {
        if (i != gGameMode.myLinkId && gGameMode.points[i] > points)
            gGameMode.localPlace++;
    }
}

/* trophy 8 and 9: Jinjo and Endurance; a lower number is a better metal */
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

void trophy_sparkle_place(const struct FeItem *picture, struct FeItem *sparkle)
{
    sparkle->x = rand_range(picture->x - 8, picture->x + 8);
    sparkle->y = rand_range(picture->y - 16, picture->y + 16);
}

s32 state_56_erase_confirm(void)
{
    return confirm_update(0x1C, 0x1D, 0x39, 0x37);
}

s32 state_57_erase_save(void)
{
    s32 done = 0;

    if (gMenuState->step == 0) {
        if (gMenuState->confirmChoice) {
            save_defaults();
            game_state_reset(0);
        }
        gMenuState->step = 5;
    }
    if (autosave_screen_update()) {
        done = 1;
        selection_reset();
        gMenuState->step = STEP_LEAVE;
        fe_goto_state(0x37);
    }
    return done;
}

s32 state_58_default_name(void)
{
    return name_entry_update(0x37);
}

#endif
