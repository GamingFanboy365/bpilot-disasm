/* The clock of a time trial */
#include "racer.h"
#include "act_hud.h"
#include "act_race_monitor.h"

enum HudClockState {
    CLOCK_RECORDS,
    CLOCK_RUNNING,
    CLOCK_LAP,
    CLOCK_FINISHED
};

struct HudClock {
    /* 00 */ enum HudClockState state;
    /* 04 */ enum HudClockState prevState;
    /* 08 */ s32 lap;
    /* 0C */ s32 timer;
};

extern struct HudClock gHudClock;
extern s16 gHudClockSprites;
extern u32 gRaceTicks;

void hud_clock_draw(s32 sprite, s32 text, s32 time);
void hud_clock_hide(s32 sprite);

/* From the time of the race at the end of each lap */
static inline s32 lap_time(s32 index, s32 lap)
{
    s32 time;

    if (lap == 0)
        return 0;
    if (lap > 3)
        lap = 3;
    time = gGameSetup.racer[index].lapMarks[lap - 1];
    if (lap > 1)
        time -= gGameSetup.racer[index].lapMarks[lap - 2];
    return time;
}

/* The two times of the record, then the lap, and the time of the last lap for a while */
void act_hud_timetrial_clock(struct Object *obj)
{
    struct Object *racer = gRacerObjects[gLocalPlayerIndex];
    struct Object *monitor = obj_find_class(6);
    s32 changed, text, record, time, sprite, i, lap;

    obj->x = 140 << 8;
    changed = 0;
    if (gHudClock.prevState != gHudClock.state) {
        gHudClock.prevState = gHudClock.state;
        changed = 1;
    }
    switch (gHudClock.state) {
    case CLOCK_RECORDS:
        if ((gRaceTicks & 0x3F) > 0x1F) {
            record = gGameSetup.raceRecord;
            text = 317;
        } else {
            text = 318;
            record = gGameSetup.lapRecord;
        }
        obj->x = 120 << 8;
        hud_clock_draw(obj->sprite, text, record);
        sprite = obj->sprite;
        for (i = 0; i < gHudClockSprites; i++) {
            gSprites[sprite].x -= gTextWidth / 2;
            sprite = gSpriteNext[sprite];
        }
        if (gGameSetup.phase == 4) {
            gHudClock.state = CLOCK_RUNNING;
#ifndef VERSION_PROTO
            obj_initialise(obj_new(64), 0);
#endif
        }
        break;
    case CLOCK_RUNNING:
        if (changed)
            gHudClock.lap = RACER_INFO(racer)->lap;
        if (gHudClock.lap != RACER_INFO(racer)->lap && RACER_INFO(racer)->lap > 1) {
            if (RACER_INFO(racer)->lapFlags & ~0xF)
                gHudClock.state = CLOCK_FINISHED;
            else
                gHudClock.state = CLOCK_LAP;
        } else {
            time = ((struct MonitorData *)monitor->data)->clock;
            lap = RACER_INFO(racer)->lap;
            if (lap > 1)
                time -= gGameSetup.racer[RACER_INFO(racer)->index].lapMarks[lap - 2];
            hud_clock_draw(obj->sprite, -1, time);
        }
        break;
    case CLOCK_LAP:
        if (changed)
            gHudClock.timer = 100;
        if (gHudClock.timer == 0)
            gHudClock.state = CLOCK_RUNNING;
        else
            gHudClock.timer--;
#ifndef VERSION_PROTO
        if ((((struct MonitorData *)monitor->data)->clock & 0xF) > 10)
            hud_clock_hide(obj->sprite);
        else
            hud_clock_draw(obj->sprite, -1, lap_time(RACER_INFO(racer)->index, RACER_INFO(racer)->lap - 1));
        break;
#else
        /* fall through */
#endif
    case CLOCK_FINISHED:
        if ((((struct MonitorData *)monitor->data)->clock & 0xF) > 10)
            hud_clock_hide(obj->sprite);
        else
#ifdef VERSION_PROTO
            hud_clock_draw(obj->sprite, -1, lap_time(RACER_INFO(racer)->index, RACER_INFO(racer)->lap - 1));
#else
            hud_clock_draw(obj->sprite, -1, lap_time(RACER_INFO(racer)->index, 1)
                + lap_time(RACER_INFO(racer)->index, 2) + lap_time(RACER_INFO(racer)->index, 3));
#endif
        break;
    }
}
