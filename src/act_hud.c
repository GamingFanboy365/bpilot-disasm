/* Pieces of the race display: map, laps, position, messages, clocks, credits */
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"
#include "gamesfx.h"
#include "act_race_monitor.h"
#include "act_hud.h"

/* Where the lap counter waits outside of the screen */
#ifdef VERSION_PROTO
#define HUD_LAP_HIDDEN (-(64 << 8))
#else
#define HUD_LAP_HIDDEN (-(96 << 8))
#endif

struct WrongWayData {
    /* 00 */ u16 timer;
    /* 02 */ u16 state;
};

struct CreditsData {
    /* 00 */ s32 level;
    /* 04 */ s32 timer;
    /* 08 */ s32 step;
    /* 0C */ s32 right;        /* the picture is on the right half, not the left */
    /* 10 */ s32 unk10;        /* only set to 0 */
    /* 14 */ u32 state;
    /* 18 */ s32 sprite;        /* -1 none */
};

struct PositionData {
    /* 00 */ s8 state;
    /* 01 */ s8 unk1;          /* only set, to -1 */
};

struct HudClock {
    /* 00 */ u32 state;
    /* 04 */ u32 prevState;
    /* 08 */ s32 lap;
    /* 0C */ s32 timer;
};

extern s32 gHudPlaceWidth;
extern struct HudClock gHudClock;
extern s16 gHudClockSprites;
extern void *memcpy(void *dst, const void *src, unsigned long size);
extern const char gStrHudLapDigit[3] __attribute__((aligned(4)));
extern const char gStrSpace[];

void act_hud_credits(struct Object *obj);
void hud_credits_clear_text(struct Object *obj);

void init_hud_wrongway(struct Object *obj)
{
    obj->flags = HUD_SPRITE_FLAGS;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    ((struct WrongWayData *)obj->data)->timer = 0;
    ((struct WrongWayData *)obj->data)->state = 0;
    obj->sprite = spr_get_info(text_length(17));
    hud_text_draw_id(17, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
}

void act_hud_wrongway(struct Object *obj)
{
    struct Object *racer = gRacerObjects[gLocalPlayerIndex];
    struct WrongWayData *data = obj->data;

    if (data->state == 0) {
        if (((struct RacerData *)racer->data)->wrongWay)
            data->state = 1;
    } else if (data->state == 1) {
        if (!((struct RacerData *)racer->data)->wrongWay) {
            data->state = 0;
            data->timer = 0;
        } else {
            data->timer += 2;
            if (data->timer >= 90) {
                hud_text_draw_id(17, FONT_BIG, obj->sprite, 0, 0);
                ((struct WrongWayData *)obj->data)->state = 2;
#ifndef VERSION_PROTO
                ((struct WrongWayData *)obj->data)->timer = 0;
#endif
                obj_add_draw(obj);
#ifdef VERSION_PROTO
                gamesfx_play(204, 0x7F, 0x10000, 1, -1, 0);
#endif
            }
        }
    } else if (data->state == 2) {
#ifndef VERSION_PROTO
        if ((data->timer & 0x3F) == 0)
            gamesfx_play(204, 0xFF, 0x10000, 1, -1, 0);
        ((struct WrongWayData *)obj->data)->timer += 2;
#endif
        if (!((struct RacerData *)racer->data)->wrongWay) {
            ((struct WrongWayData *)obj->data)->state = 0;
            ((struct WrongWayData *)obj->data)->timer = 0;
            obj_remove_draw(obj);
        }
    }
}

void init_hud_crosshair(struct Object *obj)
{
    obj->flags = HUD_FLAGS;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
#ifdef VERSION_PROTO
    obj_setup_sprite(obj, 115, SETUP_PALETTE | SETUP_ANIM);
#else
    obj_setup_sprite(obj, 116, SETUP_PALETTE | SETUP_ANIM);
#endif
}

void act_hud_crosshair(struct Object *obj)
{
}

void hud_lap_text_draw(s32 sprite, s32 lap)
{
    char buf[256];
    char digit[3];

    memcpy(digit, gStrHudLapDigit, sizeof(digit));
    text_copy(buf, 20);
    digit[1] = lap + '0';
    strcat_w(buf, 0, digit, 0);
    hud_text_draw(buf, FONT_BIG, sprite, 0, 0);
}

void init_hud_lapcounter(struct Object *obj)
{
    obj->y = 4 << 8;
    obj->x = HUD_LAP_HIDDEN;
    obj->flags = HUD_FLAGS;
    *(s32 *)obj->data = 0;
    obj->sprite = spr_get_info(text_length(23));
    hud_lap_text_draw(obj->sprite, 1);
    obj_add_draw(obj);
}

void init_hud_position(struct Object *obj)
{
    obj->flags = HUD_FLAGS;
    ((struct PositionData *)obj->data)->state = 0;
    ((struct PositionData *)obj->data)->unk1 = -1;
    obj->sprite = spr_get_info(text_line_length(21, 7));
    hud_text_draw_line(21, 7, FONT_BIG, obj->sprite, 0, 0);
    obj_add_draw(obj);
    obj->x = 288 << 8;
#ifdef VERSION_PROTO
    obj->y = 4 << 8;
#else
    obj->y = 8 << 8;
#endif
}

void act_hud_position(struct Object *obj)
{
    s32 x;
    s32 place = gGameSetup.currentPlace[gLocalPlayerIndex];

    switch (*(u8 *)obj->data) {
    case 0:
        if (gGameSetup.phase == 6)
            *(u8 *)obj->data = 1;
        break;
    case 1:
        hud_text_draw_line(21, place, FONT_BIG, obj->sprite, 0, 0);
        x = (232 - gTextWidth) << 8;
        if (obj->x > x) {
            if (obj->x - 0x700 < x)
                obj->x = x;
            else
                obj->x -= 0x700;
        } else {
            *(u8 *)obj->data = 2;
        }
        break;
    case 2:
        if (gGameSetup.phase == 8) {
#ifdef VERSION_PROTO
            *(u8 *)obj->data = 3;
        } else {
            hud_text_draw_line(21, place, FONT_BIG, obj->sprite, 0, 0);
            obj->x = (232 - gTextWidth) << 8;
            gHudPlaceWidth = gTextWidth;
        }
#else
            hud_text_draw_line(21, gGameSetup.place[gLocalPlayerIndex], FONT_BIG, obj->sprite, 0, 0);
            *(u8 *)obj->data = 3;
        } else {
            hud_text_draw_line(21, place, FONT_BIG, obj->sprite, 0, 0);
        }
        obj->x = (232 - gTextWidth) << 8;
        gHudPlaceWidth = gTextWidth;
#endif
        break;
    case 3:
        x = (120 - gHudPlaceWidth / 2) << 8;
        if (obj->x > x) {
            obj->x -= 0x700;
            obj->y += 0x90;
        } else {
            *(u8 *)obj->data = -1;
        }
        break;
    }
}

void init_hud_getready(struct Object *obj)
{
    obj->flags = HUD_SPRITE_FLAGS;
    ((struct HudTimerData *)obj->data)->timer = 40;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj->sprite = spr_get_info(text_length(18));
    hud_text_draw_id(18, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_getready(struct Object *obj)
{
    struct HudTimerData *data = obj->data;

    if (data->timer > 0)
        data->timer -= 2;
    else
        obj_free(obj);
}

void init_hud_go(struct Object *obj)
{
    obj->flags = HUD_SPRITE_FLAGS;
    ((struct HudTimerData *)obj->data)->timer = 40;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj->sprite = spr_get_info(text_length(19));
    hud_text_draw_id(19, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_go(struct Object *obj)
{
    struct HudTimerData *data = obj->data;

    if (data->timer > 0)
        data->timer -= 2;
    else
        obj_free(obj);
}

void init_hud_lap2(struct Object *obj)
{
    s32 line = ((struct RacerData *)gRacerObjects[gLocalPlayerIndex]->data)->lap;

    obj->flags = HUD_SPRITE_FLAGS;
    ((struct HudTimerData *)obj->data)->timer = 90;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj->sprite = spr_get_info(text_line_length(22, line - 2));
    hud_text_draw_line(22, line - 2, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_lap2(struct Object *obj)
{
    struct HudTimerData *data = obj->data;

    if (data->timer > 0)
        data->timer -= 2;
    else
        obj_free(obj);
}

void init_hud_lapfinal(struct Object *obj)
{
    obj->flags = HUD_SPRITE_FLAGS;
    ((struct HudTimerData *)obj->data)->timer = 90;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj->sprite = spr_get_info(text_length(23));
    hud_text_draw_id(23, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_lapfinal(struct Object *obj)
{
    struct HudTimerData *data = obj->data;

    if (data->timer > 0)
        data->timer -= 2;
    else
        obj_free(obj);
}

void init_hud_finish(struct Object *obj)
{
    obj->flags = HUD_SPRITE_FLAGS;
    ((struct HudTimerData *)obj->data)->timer = 90;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj->sprite = spr_get_info(text_length(24));
    hud_text_draw_id(24, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_finish(struct Object *obj)
{
    struct HudTimerData *data = obj->data;

    if (data->timer > 0)
        data->timer -= 2;
    else
        obj_free(obj);
}

void init_hud_battle_position(struct Object *obj)
{
    obj->flags = HUD_FLAGS;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj_setup_sprite(obj, 58, SETUP_PALETTE | SETUP_ANIM);
    gSprites[obj->sprite].anim = gGameSetup.place[gLocalPlayerIndex];
}

void act_hud_battle_position(struct Object *obj)
{
}

/* Ticks of the lap, from 1; 0 before the first */
inline s32 race_lap_time_get(s32 racer, s32 lap)
{
    s32 time;

    if (lap == 0)
        return 0;
    if (lap > 3)
        lap = 3;
    time = gGameSetup.racer[racer].lapMarks[lap - 1];
    if (lap > 1)
        time -= gGameSetup.racer[racer].lapMarks[lap - 2];
    return time;
}

void hud_clock_hide(s32 sprite)
{
    s32 i;

    for (i = 0; i < gHudClockSprites; i++) {
        gSprites[sprite].gfx = 0;
        sprite = gSpriteNext[sprite];
    }
}

void init_hud_timetrial_clock(struct Object *obj)
{
    s32 length;

    obj->flags = 1 << OBJ_SCREEN | 5;
    obj->y = 4 << 8;
    obj->x = 140 << 8;
    length = text_length(317);
    gHudClockSprites = text_length(318);
    if (gHudClockSprites < length)
        gHudClockSprites = length;
    gHudClockSprites += 7;
    obj->sprite = spr_get_info(gHudClockSprites);
    hud_clock_draw(obj->sprite, -1, 0);
    obj_add_draw(obj);
    gHudClock.state = 0;
    gHudClock.lap = 0;
}

void act_hud_time_record(struct Object *obj)
{
    if (((struct RacerData *)gRacerObjects[gLocalPlayerIndex]->data)->finished)
        obj_free(obj);
}

void hud_credits_set_text(struct Object *obj, const char *str)
{
    struct CreditsData *data = obj->data;

    if (data->sprite != -1) {
        data->sprite = -1;
        spr_free_chain(obj->sprite);
    }
    data->sprite = obj->sprite = spr_get_info(40);
    hud_text_draw(str, FONT_BIG - 2, data->sprite, 0, 0);
}

void hud_credits_clear_text(struct Object *obj)
{
    struct CreditsData *data = obj->data;

    if (data->sprite != -1)
        hud_credits_set_text(obj, gStrSpace);
}

void init_hud_credits(struct Object *obj)
{
    struct CreditsData *data;

    obj->flags = 1 << OBJ_SCREEN | 5;
    data = obj->data;
    data->level = 0;
    data->timer = 0;
    data->step = 0;
    data->right = 0;
    data->unk10 = 0;
    data->state = 0;
    data->sprite = -1;
    act_hud_credits(obj);
    obj_add_draw(obj);
}

void act_hud_lapcounter(struct Object *obj)
{
    u32 lap = gGameSetup.lap[gLocalPlayerIndex];
#ifndef VERSION_PROTO
    s32 song;
#endif
    struct RacerData *racer;

    if (lap > 3)
        hud_lap_text_draw(obj->sprite, 3);
    else
        hud_lap_text_draw(obj->sprite, lap);
    switch (*(u32 *)obj->data) {
    case 1:
        if (obj->x < 4 << 8) {
            if (obj->x + 0x700 > 4 << 8)
                obj->x = 4 << 8;
            else
                obj->x += 0x700;
        } else {
            *(s32 *)obj->data = 2;
        }
        break;
    case 5:
        if (obj->x > HUD_LAP_HIDDEN)
            obj->x -= 0x700;
        else
            obj_free(obj);
        break;
    case 0:
        if (gGameSetup.phase == 6)
            *(s32 *)obj->data = 1;
        break;
    case 2:
        racer = gRacerObjects[gLocalPlayerIndex]->data;
        if (racer->newLap && racer->lap == 2) {
            gamesfx_play(261, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(28), 0);
            *(s32 *)obj->data = 3;
        }
        break;
    case 3:
        racer = gRacerObjects[gLocalPlayerIndex]->data;
        if (racer->newLap && racer->lap == 3) {
            gamesfx_play(264, 127, 0x10000, 1, -1, 0);
#ifdef VERSION_PROTO
            music_request(gLevelHeaders[gGameSetup.level].music, 0);
#else
            song = gLevelHeaders[gGameSetup.level].music;
            music_request(song, 0);
            if (song == 32) {
                music_play_jingle(31, 110);
                music_set_resume_song(32);
            }
#endif
            obj_initialise(obj_new(29), 0);
            *(s32 *)obj->data = 4;
        }
        break;
    case 4:
        if (gGameSetup.phase == 8) {
            gamesfx_play(265, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(32), 0);
            *(s32 *)obj->data = 5;
            audio_halt_tune();
        }
        break;
    }
}
