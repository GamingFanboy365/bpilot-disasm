/* Front end: the state handlers that only choose the parameters of a shared screen */
#include "frontend.h"

extern const s32 gWinSequenceNextStates[4];
extern const s32 gBossWinPages[];
extern const s32 gJiggyPagesTotal[7];
extern const s32 gJiggySpeeches[];

extern void cup_unlock(s32 cup, s32 class);
extern void class_unlock(s32 class);
extern void pages_award(s32 pages);
struct RaceResults {
    u8 unk0[0x164];
    s32 error;
};

struct RaceParams {
    s32 unk0[2];
    s32 character;
};

extern struct CubeWipe *gCubeWipe;
extern struct RaceResults gRaceResults;
extern struct RaceParams gRaceParams;
extern const u16 gDefaultRaceTimes[][4];
extern const u16 gDefaultLapTimes[][4];
extern const u16 gRareRaceTimes[][4];
extern const u16 gRareLapTimes[][4];

extern void audio_resume(void);
extern void fe_open_page(s32 page);
extern void fe_bg_request(s32 background, s32 how);
extern void fe_bg_scroll_update(void);
extern void link_stop_wrapper(void);
extern void link_reset_wrapper(void);
extern void link_error_box_open(s32 error);
extern s32 link_error_box_update(void);
extern void link_error_box_close(void);
extern void wipe_finish(void);
extern s32 counter_anim_update(void);
extern s32 ghost_keep(void);
extern void ghost_restart(void);

s32 state_08_quickrace_results(void)
{
    return results_update();
}

s32 state_15_gp_results(void)
{
    return results_update();
}

s32 state_29_jinjo_results(void)
{
    return results_update();
}

s32 state_34_endurance_results(void)
{
    return results_update();
}

/* Player 1 presses A, START or B */
void multi_results_leave_on_button(void)
{
    switch (gFe->action[0]) {
    case 5:
    case 6:
    case 7:
        gFe->step = STEP_LEAVE;
        break;
    }
}

s32 state_66_erase_save(void)
{
    s32 ret = 0;

    if (gFe->step == 0) {
        if (gFe->yesChosen) {
            save_defaults();
            game_state_reset(0);
        }
        gFe->step = 5;
    }
    if (autosave_screen_update()) {
        selection_reset();
        gFe->step = STEP_LEAVE;
        ret = 1;
        fe_goto_state(0x40);
    }
    return ret;
}

void dogfight_results_leave_on_button(void)
{
    switch (gFe->action[0]) {
    case 5:
    case 6:
    case 7:
        gFe->step = STEP_LEAVE;
        break;
    }
}

s32 state_67_default_name(void)
{
    return name_entry_update(0x40);
}

s32 state_54_timetrial_name(void)
{
    return name_entry_update(0x37);
}

/* One of three greetings after the first visit */
s32 state_60_cheato(void)
{
    if (gFe->step == 0)
        gFe->pagesBefore = gSave.cheatoPages;
    if (!is_unlocked(0x5B))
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

s32 state_56_timetrial_result_speech(void)
{
    s32 speech;
    s32 rare = is_unlocked(0x58);

    switch (gGameMode.timeTrialClass) {
    case 0:
        unlock_flag_set(0x95);
        if (rare)
            speech = 0x59;
        else
            speech = 0x55;
        if (all_times_beaten(1)) {
            gSave.noticeFlags |= 0x10;
            if (rare)
                unlock_flag_set(0x7A);
            else
                unlock_flag_set(0x79);
        }
        break;
    case 1:
        unlock_flag_set(0x96);
        if (rare) {
            speech = 0x5A;
        } else {
            unlock_flag_set(0x96);
            speech = 0x57;
        }
        if (all_times_beaten(0)) {
            gSave.noticeFlags |= 0x10;
            if (rare)
                unlock_flag_set(0x7A);
            else
                unlock_flag_set(0x79);
        }
        break;
    default:
        speech = 0;
        break;
    }
    return speech_update(speech, 0x39, 2);
}

s32 state_49_timetrial_rare_speech(void)
{
    return speech_update(0x58, 0x32, 2);
}

s32 state_48_timetrial_speech(void)
{
    switch (gGameMode.timeTrialClass) {
    case 0:
        return speech_update(0x54, 0x32, 2);
    case 1:
        return speech_update(0x56, 0x32, 2);
    }
    return 0;
}

s32 state_39_jiggy_speech(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        return speech_update(0x3B, 0x28, 2);
    case 1:
        return speech_update(0x48, 0x28, 2);
    }
    return 0;
}

s32 state_35_endurance_result_speech(void)
{
    if (gFe->step == 0) {
        local_place_get();
        trophy_store(9);
    }
    if (gGameMode.localPlace <= 2) {
        unlock_flag_set(0x8E);
        unlock_flag_set(0x91);
        return speech_update(gp_result_speech_get(), 1, 2);
    }
    return speech_update(0x33, 1, 2);
}

s32 state_31_endurance_speech(void)
{
    return speech_update(0x2D, 0x20, 3);
}

s32 state_30_jinjo_result_speech(void)
{
    if (gFe->step == 0) {
        local_place_get();
        trophy_store(8);
    }
    if (gGameMode.localPlace <= 2) {
        unlock_flag_set(0x8D);
        unlock_flag_set(0x92);
        return speech_update(gp_result_speech_get(), 1, 2);
    }
    return speech_update(0x3A, 1, 2);
}

s32 state_26_jinjo_speech(void)
{
    return speech_update(0x34, 0x1B, 3);
}

s32 state_16_gp_result_speech(void)
{
    if (gGameMode.localPlace <= 2)
        return speech_update(gp_result_speech_get(), 0x11, 3);
    switch (gGameMode.gpClass) {
    case 0:
        return speech_update(9, 1, 2);
    case 1:
        return speech_update(0x20, 1, 2);
    }
    return 0;
}

s32 state_13_gp_cup_speech(void)
{
    s32 speech;

    switch (gGameMode.gpClass) {
    case 0:
        speech = gGameMode.cup + 1;
        break;
    case 1:
        speech = gGameMode.cup + 0x18;
        break;
    default:
        speech = -1;
        break;
    }
    return speech_update(speech, 14, 3);
}

s32 state_11_gp_intro_speech(void)
{
    switch (gGameMode.gpClass) {
    case 0:
        return speech_update(0, 12, 2);
    case 1:
        return speech_update(0x17, 12, 2);
    }
    return 0;
}

s32 state_58_timetrial_rosette(void)
{
    if (is_unlocked(0x7A))
        return rosette_page_update(1, 8);
    switch (gGameMode.timeTrialClass) {
    case 0:
        return rosette_page_update(1, 6);
    case 1:
        return rosette_page_update(1, 7);
    }
    return 0;
}

s32 state_45_jiggy_rosette(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        return rosette_page_update(1, 4);
    case 1:
        return rosette_page_update(1, 5);
    }
    return 0;
}

#ifdef VERSION_PROTO
#define WIN_PAGE_KIND 2
#else
#define WIN_PAGE_KIND 3
#endif

s32 state_44_jiggy_win_page(void)
{
    switch (fe_get_mode_class()) {
    case 0:
        return win_page_update(0x17, 0x2D, WIN_PAGE_KIND, 3);
    case 1:
        return win_page_update(0x18, 0x2D, WIN_PAGE_KIND, 3);
    }
    return 0;
}

s32 state_21_gp_win_page(void)
{
    switch (fe_get_mode_class()) {
    case 2:
        return win_page_update(0x1C, 0x16, 3, 3);
    case 3:
        return win_page_update(0x1D, 0x16, 3, 3);
    }
    return 0;
}

/* The transition that ends a screen; 0 = not finished */
s32 fe_leave_wipe_update(u32 kind)
{
    s32 done;

    switch (kind) {
    case 0:
        return 1;
    case 1:
        return fe_window_wipe();
    case 2:
        return fe_cube_wipe_update();
    case 3:
        done = wipe_update();
        if (done) {
            pal_bg_set_brightness(0, 0);
            pal_obj_mark_dirty();
            pal_obj_set_brightness(0);
        }
        return done;
    }
    return 0;
}

s32 state_68_dogfight_char(void)
{
    return charsel_update(0x45, 1);
}

s32 state_46_timetrial_char(void)
{
    return charsel_update(0x2F, 1);
}

s32 state_37_jiggy_char(void)
{
    return charsel_update(0x26, 1);
}

s32 state_09_gp_char(void)
{
    return charsel_update(10, 1);
}

s32 state_03_quickrace_char(void)
{
    return charsel_update(4, 1);
}

s32 state_65_erase_confirm(void)
{
    return confirm_update(0x22, 0x23, 0x42, 0x40);
}

s32 state_25_restart_confirm(void)
{
    return confirm_update(0x27, 0x28, 9, 0x18);
}

s32 state_19_gp_boss_retry(void)
{
    return confirm_update(0x83, 0x84, 0x11, 1);
}

s32 state_02_return_confirm(void)
{
    return confirm_update(302, 303, 1, gFe->returnState);
}

s32 state_51_timetrial_track(void)
{
    return tracksel_update(0x34, 3);
}

s32 state_41_jiggy_track(void)
{
    return tracksel_update(0x2A, 3);
}

s32 state_06_quickrace_track(void)
{
    return tracksel_update(7, 3);
}

s32 state_50_timetrial_cup(void)
{
    return cupsel_update(0x33, 0);
}

s32 state_40_jiggy_cup(void)
{
    return cupsel_update(0x29, 0);
}

/* The first visit to a cup goes through its speech */
s32 state_12_gp_cup(void)
{
    s32 speech;
    s32 i;

    for (i = 0; i < 8; i++)
        gGameMode.points[i] = 0;
    switch (gGameMode.gpClass) {
    case 0:
        speech = gGameMode.cup + 1;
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
    if (!gLinkMode && !is_unlocked(speech))
        return cupsel_update(13, 2);
    return cupsel_update(14, 3);
}

s32 state_05_quickrace_cup(void)
{
    return cupsel_update(6, 0);
}

s32 state_47_timetrial_class(void)
{
    s32 next, kind;

    if (!gLinkMode && is_unlocked(UNLOCK_ID(0xA1)) && !is_unlocked(0x58)) {
        next = 0x31;
        kind = 2;
    } else {
        switch (gGameMode.timeTrialClass) {
        case 0:
            if (!gLinkMode && !is_unlocked(0x54)) {
                next = 0x30;
                kind = 2;
            } else {
                next = 0x32;
                kind = 1;
            }
            break;
        case 1:
            if (!gLinkMode && !is_unlocked(0x56)) {
                next = 0x30;
                kind = 2;
            } else {
                next = 0x32;
                kind = 1;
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

s32 state_38_jiggy_class(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        if (is_unlocked(0x3B))
            return classsel_update(&gGameMode.jiggyClass, 0x28, 1);
        return classsel_update(&gGameMode.jiggyClass, 0x27, 2);
    case 1:
        if (is_unlocked(0x48))
            return classsel_update(&gGameMode.jiggyClass, 0x28, 1);
        return classsel_update(&gGameMode.jiggyClass, 0x27, 2);
    }
    return 0;
}

s32 state_10_gp_class(void)
{
    s32 next, kind;

    switch (gGameMode.gpClass) {
    case 0:
        if (!gLinkMode && !is_unlocked(0)) {
            next = 11;
            kind = 2;
        } else {
            next = 12;
            kind = 1;
        }
        break;
    case 1:
        if (!gLinkMode && !is_unlocked(0x17)) {
            next = 11;
            kind = 2;
        } else {
            next = 12;
            kind = 1;
        }
        break;
    case 2:
        if (!gLinkMode && !is_unlocked(0x2D)) {
            next = 0x1F;
            kind = 2;
        } else {
            next = 0x20;
            kind = 3;
        }
        break;
    case 3:
        if (!gLinkMode && !is_unlocked(0x34)) {
            next = 0x1A;
            kind = 2;
        } else {
            next = 0x1B;
            kind = 3;
        }
        break;
    default:
        kind = -1;
        next = -1;
        break;
    }
    return classsel_update(&gGameMode.gpClass, next, kind);
}

s32 state_04_quickrace_class(void)
{
    return classsel_update(&gGameMode.gpClass, 5, 1);
}

/* Pages for the jiggies collected; the sixth cup of them all unlocks the last page */
s32 state_43_jiggy_result_speech(void)
{
    if (gFe->step == 0) {
        if (gGameMode.feReturn == 1) {
            s32 old = gSave.jiggies[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.jiggyClass];

            gFe->newJiggies = gGameMode.jiggyPages > old;
            if (gFe->newJiggies) {
                pages_award(gJiggyPagesTotal[gGameMode.jiggyPages] - gJiggyPagesTotal[old]);
                gSave.jiggies[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.jiggyClass] = gGameMode.jiggyPages;
                if (gGameMode.jiggyPages == 6 && !is_unlocked(UNLOCK_ID(0xAB))) {
                    gSave.noticeFlags |= 0x10;
                    unlock_flag_set(UNLOCK_ID(0xAB));
                }
            }
        } else {
            gFe->newJiggies = 0;
        }
    }
    if (gGameMode.feReturn == 1) {
#ifdef VERSION_PROTO
        return speech_update(gJiggySpeeches[gGameMode.jiggyPages * 2 + gGameMode.jiggyClass], 41, 2);
#else
        if (speech_update(gJiggySpeeches[gGameMode.jiggyPages * 2 + gGameMode.jiggyClass], 41, 3))
            goto done;
#endif
    } else {
        switch (gGameMode.jiggyClass) {
#ifdef VERSION_PROTO
        case 0:
            return speech_update(0x46, 41, 2);
        case 1:
            return speech_update(0x52, 41, 2);
#else
        case 0:
            if (speech_update(0x46, 41, 3))
                goto done;
            break;
        case 1:
            if (speech_update(0x52, 41, 3))
                goto done;
            break;
#endif
        }
    }
    return 0;
#ifndef VERSION_PROTO
done:
    gFe->trackWipe = 1;
    return 1;
#endif
}

/* The boss after the race: a win opens the next cup, the last one the next class */
s32 state_18_gp_boss_result_speech(void)
{
#ifndef VERSION_PROTO                   /* no pages for beating a boss yet */
    if (gFe->step == 0 && gGameMode.feReturn == 1) {
        gGameMode.notes = 0;
        pages_award(gBossWinPages[gGameMode.gpClass]);
    }
#endif
    switch (gGameMode.gpClass) {
    case 0:
        switch ((u32)gGameMode.cup) {
        case 0:
            if (gGameMode.feReturn == 1) {
                cup_unlock(1, 0);
                return speech_update(0xE, 1, 2);
            }
            return speech_update(0xF, 19, 2);
        case 1:
            if (gGameMode.feReturn == 1) {
                cup_unlock(2, 0);
                return speech_update(0x10, 1, 2);
            }
            return speech_update(0x11, 19, 2);
        case 2:
            if (gGameMode.feReturn == 1) {
                cup_unlock(3, 0);
                return speech_update(0x12, 1, 2);
            }
            return speech_update(0x13, 19, 2);
        case 3:
            if (gGameMode.feReturn == 1) {
                unlock_flag_set(0x8F);
                return speech_update(0x14, 1, 2);
            }
            return speech_update(0x15, 19, 2);
        }
        break;
    case 1:
        switch ((u32)gGameMode.cup) {
        case 0:
            if (gGameMode.feReturn == 1) {
                cup_unlock(1, 1);
                return speech_update(0x25, 1, 2);
            }
            return speech_update(0x26, 19, 2);
        case 1:
            if (gGameMode.feReturn == 1) {
                cup_unlock(2, 1);
                return speech_update(0x27, 1, 2);
            }
            return speech_update(0x28, 19, 2);
        case 2:
            if (gGameMode.feReturn == 1) {
                cup_unlock(3, 1);
                return speech_update(0x29, 1, 2);
            }
            return speech_update(0x2A, 19, 2);
        case 3:
            if (gGameMode.feReturn == 1) {
                class_unlock(2);
                return speech_update(0x2B, 23, 3);
            }
            return speech_update(0x2C, 19, 2);
        }
        break;
    }
    return 0;
}

s32 state_63_link_error(void)
{
#ifdef VERSION_PROTO
    s32 done = 0;
#endif

    switch (gFe->step) {
    case 0:
#ifndef VERSION_PROTO
        audio_resume();
#endif
        fe_open_page(3);
#ifdef VERSION_PROTO
        REG16(0x04000000) &= ~0x100;
#endif
        REG16(0x04000000) &= ~0x2000;
        REG16(0x04000000) &= ~0x4000;
        fe_bg_request(3, 3);
        link_stop_wrapper();
#ifndef VERSION_PROTO
        link_reset_wrapper();
        if (gFe->wipeActive) {
            if (gFe->wipeOpen)
                gFe->wipePos = 0x15400;
            else
                gFe->wipePos = -0x7400;
            fe_window_wipe();
            gFe->wipeActive = 0;
        }
        gFe->wipeOpen = 0;
        wipe_finish();
#endif
        gLinkMode = 0;
        gLinkSafeDma = 0;
        link_error_box_open(gRaceResults.error);
        gFe->step = 5;
#ifndef VERSION_PROTO
        gGameMode.feReturn = 0;
#endif
        /* fall through */
    case 5:
        fe_bg_scroll_update();
        if (gCubeWipe)
            counter_anim_update();
#ifdef VERSION_PROTO
        done = link_error_box_update();
        if (done) {
#else
        if (link_error_box_update()) {
#endif
            link_error_box_close();
            gFe->nextState = 0;
            return 1;
        }
        break;
    }
    return 0;
}
