/* Name of the course during the flight over it, "RACE n/m" and the set-up of the tide colours */
#include "object.h"
#include "main.h"
#include "game.h"
#include "gamesfx.h"
#include "act_hud.h"

#define FONT_BIG 3

struct FlybyData {
    /* 00 */ s32 state;
    /* 04 */ u16 timer;
    /* 08 */ s32 waveScale;
    /* 0C */ s32 waveSpeed;
};

/* Object.data of the tide colours */
struct TideAnimData {
    u8 timer;
    u8 frame;
};

extern const char gStrSpace[];
extern const char gStrSlash[];

void init_hud_flyby(struct Object *obj)
{
    struct FlybyData *data;

    obj->flags = HUD_SPRITE_FLAGS | 1 << 2;
    obj->x = 240 << 8;
    obj->y = 127 << 8;
    data = obj->data;
    data->state = 0;
    data->timer = 0;
    data->waveScale = 256;
    race_flag_set(RACE_FLYBY);
    obj->sprite = spr_get_info(text_length(gCourses[gGameSetup.course].name));
    hud_text_draw_wave_id(gCourses[gGameSetup.course].name, FONT_BIG, obj->sprite, 4, 4, 256);
    obj_add_draw(obj);
}

void init_hud_race_count(struct Object *obj)
{
    char line[64];
    char count[4];
    char number[4];

    obj->flags = HUD_SPRITE_FLAGS | 1 << 2;
    obj->x = 120 << 8;
    obj->y = 10 << 8;
    int_to_string(number, gGameSetup.raceNumber);
    int_to_string(count, gGameSetup.raceCount);
    text_copy(line, 0x13C);
    strcat_w(line, 0, gStrSpace, 0);
    strcat_w(line, 0, number, 0);
    strcat_w(line, 0, gStrSlash, 0);
    strcat_w(line, 0, count, 0);
    obj->sprite = spr_get_info(strlen_w(line, 0));
    hud_text_draw(line, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
}

void act_hud_race_count(struct Object *obj)
{
    if ((u32)gGameSetup.phase > 3)
        obj_free(obj);
}

void init_tideanim(struct Object *obj)
{
    obj->flags = 5;
    ((struct TideAnimData *)obj->data)->timer = 0;
    ((struct TideAnimData *)obj->data)->frame = 0;
}
