/* Pieces of the race display: clocks, map */
#include "object.h"
#include "main.h"
#include "game.h"
#include "gamesfx.h"
#include "act_hud.h"

/* 1/60 s in 1/100 s, 24.8 */
#ifdef VERSION_PROTO
#define HUNDREDTHS 426
#define HUNDREDTHS_SIGN '.'
#else
#define HUNDREDTHS 430
#define HUNDREDTHS_SIGN ':'
#endif

struct CreditsData {
    /* 00 */ s32 level;
    /* 04 */ s32 timer;
    /* 08 */ s32 step;
    /* 0C */ s32 right;        /* the picture is on the right half, not the left */
    /* 10 */ s32 unk10;        /* only set to 0 */
    /* 14 */ u32 state;
    /* 18 */ s32 sprite;        /* -1 none */
};
struct CreditsStep {
    u16 command;                /* 0 none, 1 wait, 2 next side, 3 text, 4 end, 5 repeat */
    s32 text;
    s32 x;
    s32 y;
    s32 time;
};

extern const char gStrNewline[];
extern const struct CreditsStep gHudCreditsScript[];
extern s32 gObjPalFade;
extern s32 gFadeBrightness;
void fade_to_normal(void);
void fade_to_black(void);
void hud_credits_clear_text(struct Object *obj);
void hud_credits_set_text(struct Object *obj, const char *str);
void hud_clock_hide(s32 sprite);

static inline void clock_put(char *dst, s32 i, u8 c)
{
    dst[i] = c;
    hud_char_width(FONT_BIG, c);
}

/* "m:ss:hh" below the text; no text if it is -1 */
void hud_clock_draw(s32 sprite, s32 text, s32 time)
{
    char clock[8];
    char buf[64];
    s32 minutes, seconds, n;

    hud_clock_hide(sprite);
#ifndef VERSION_PROTO
    if (time > 35940)
        time = 35940;
#endif
    seconds = 0;
    while (time >= 60) {
        seconds++;
        time -= 60;
    }
    minutes = 0;
    while (seconds >= 60) {
        minutes++;
        seconds -= 60;
    }
    time *= HUNDREDTHS;
    time >>= 8;
    clock_put(clock, 0, minutes + '0');
    clock_put(clock, 1, ':');
    n = 0;
    while (seconds >= 10) {
        n++;
        seconds -= 10;
    }
    clock_put(clock, 2, n + '0');
    clock_put(clock, 3, seconds + '0');
    clock_put(clock, 4, HUNDREDTHS_SIGN);
    n = 0;
    while (time >= 10) {
        n++;
        time -= 10;
    }
    clock_put(clock, 5, n + '0');
    clock_put(clock, 6, time + '0');
    clock[7] = 0;
    if (text != -1) {
        text_copy(buf, text);
#ifndef VERSION_PROTO
        strcat_w(buf, 0, gStrNewline, 0);
#endif
        strcat_w(buf, 0, clock, 0);
        hud_text_draw(buf, FONT_BIG, sprite, 0, 0);
    } else {
        hud_text_draw(clock, FONT_BIG, sprite, 0, 0);
    }
}

struct FlybyData {
    /* 00 */ s32 state;
    /* 04 */ u16 timer;
    /* 08 */ s32 waveScale;
    /* 0C */ s32 waveSpeed;
};

extern s32 gFlybyTextWidth;
extern s32 gFlybySfx;

/* The name of the course flies in from the right and swings into its size */
void act_hud_flyby(struct Object *obj)
{
    struct FlybyData *data = obj->data;
    s32 speed, x;
    s16 cos;

    speed = (s16)cos_fx((s16)(data->timer << 10)) * 240 >> 4;
    x = obj->x;
    obj->x = speed;
    x -= speed;
    x >>= 5;
    x += 256;
    data->waveSpeed = (data->waveSpeed * 7 + (x - data->waveScale)) >> 3;
    data->waveScale += data->waveSpeed;
    hud_text_draw_wave_id(gCourses[gGameSetup.course].name, FONT_BIG, obj->sprite, 124 - gFlybyTextWidth / 2, 4, data->waveScale);
    gFlybyTextWidth = gTextWidth;
    data = obj->data;
    switch (data->state) {
    case 0:
        if (race_flag_get(RACE_FADE_DONE))
            data->state = 1;
        break;
    case 1:
        if (data->timer == 4)
            snd_play(232, 80, 0x10000);
        data = obj->data;
        if (data->timer < 16) {
            data->timer++;
        } else {
            gFlybySfx = snd_play(230, 127, 0x10000);
            ((struct FlybyData *)obj->data)->state = 2;
        }
        break;
    case 2:
        if ((u32)gGameSetup.phase > 1)
            data->state = 3;
        break;
    case 3:
        if (data->timer < 32) {
            data->timer++;
        } else {
            race_flag_clear(RACE_FLYBY);
            obj_free(obj);
        }
        break;
    }
}

/* Text of the credits, by a list of steps */
void act_hud_credits(struct Object *obj)
{
    struct CreditsData *data = obj->data;
    const struct CreditsStep *step;
    char text[256];

    if (data->right)
        race_flag_clear(RACE_CREDITS_LEFT);
    else
        race_flag_set(RACE_CREDITS_LEFT);
    switch (data->state) {
    case 0:
        if (data->timer == 0) {
            step = &gHudCreditsScript[data->step];
            switch (step->command) {
            case 0:
                break;
            case 1:
                data->state = 0;
                data->timer = step->text;
                break;
            case 2:
                fade_to_black();
                hud_credits_clear_text(obj);
                data->state = 5;
                data->timer = 0;
                break;
            case 3:
                data->level = 0;
                data->state = 1;
                text_copy(text, step->text);
                hud_credits_set_text(obj, text);
                obj->x = step->x - (gTextWidth / 2 << 8);
                obj->y = step->y - (gTextHeight / 2 << 8);
                data->timer = step->time;
                break;
            case 4:
                fade_to_black();
                hud_credits_clear_text(obj);
                gGameSetup.phase = 10;
                break;
            case 5:
                data->step--;
                break;
            }
            data->step++;
        } else {
            data->timer--;
        }
        break;
    case 1:
        data->level += 0x80;
        if (data->level > 0xFFF) {
            data->level = 0x1000;
            data->state = 2;
        }
        break;
    case 2:
        if (data->timer)
            data->timer--;
        else
            data->state = 3;
        break;
    case 3:
        data->level -= 0x80;
        if (data->level <= 0) {
            data->level = 0;
            data->state = 0;
        }
        break;
    case 4:
        if (race_flag_get(RACE_FADE_DONE)) {
            data->state = 0;
            data->timer = 0;
        }
        break;
    case 5:
        if (race_flag_get(RACE_FADE_DONE)) {
            data->right ^= 1;
            data->state = 4;
            data->timer = 0;
            fade_to_normal();
        }
        break;
    }
    if (gGameSetup.phase == 10)
        gObjPalFade = gFadeBrightness;
    else
        gObjPalFade = data->level >> 8;
}
