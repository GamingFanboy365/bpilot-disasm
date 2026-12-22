/* States that start a race: only the state after it differs */
#include "frontend.h"

s32 state_28_jinjo_race(void);
s32 state_33_endurance_race(void);
extern void rand_seed_save(void);
extern void rand_seed_restore(void);

s32 state_70_dogfight_race(void)
{
    return race_start(71);
}

s32 state_52_timetrial_race(void)
{
    s32 next;

    if (gLinkMode)
        next = 59;
    else
        next = 53;
    return race_start(next);
}

s32 state_42_jiggy_race(void)
{
    return race_start(43);
}

s32 state_33_endurance_race(void)
{
    return race_start(34);
}

/* The 16 courses in order */
s32 state_32_endurance_setup(void)
{
    s32 i;

    for (i = 0; i < 16; i++)
        gSave.courseOrder[i] = i;
    gGameMode.cup = 0;
    gGameMode.track = 0;
    race_points_clear();
    gGameMode.state = 33;
    return state_33_endurance_race();
}

s32 state_28_jinjo_race(void)
{
    return race_start(29);
}

s32 state_23_credits_flight(void)
{
    return race_start(0);
}

s32 state_17_gp_boss_race(void)
{
    return race_start(20);
}

s32 state_14_gp_race(void)
{
    return race_start(15);
}

s32 state_07_quickrace_race(void)
{
    return race_start(8);
}

/* Six races on random courses, some of them backwards (+16) */
s32 state_27_jinjo_setup(void)
{
    s32 i, j;
    u8 course;

    if (gLinkMode)
        rand_seed_save();
    for (i = 0; i < 16; i++) {
        gSave.courseOrder[i] = i;
        if (rand(2) == 0)
            gSave.courseOrder[i] += 16;
    }
    for (i = 0; i < 6; i++) {
        j = rand(16);
        course = gSave.courseOrder[i];
        gSave.courseOrder[i] = gSave.courseOrder[j];
        gSave.courseOrder[j] = course;
    }
    if (gLinkMode)
        rand_seed_restore();
    gGameMode.cup = 0;
    gGameMode.track = 0;
    race_points_clear();
    gGameMode.state = 28;
    return state_28_jinjo_race();
}
