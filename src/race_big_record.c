/* The record of a level in the time trial, one time above the other */
#include "object.h"
#include "act_hud.h"

#ifndef VERSION_PROTO
void hud_text_draw(const char *str, u32 font, u32 sprite, s32 x, s32 y);

#define FONT_SMALL 0

/* "m:ss", by subtraction: the ARM7 has no division */
#define TIME_TEXT(value) { \
    time = value; \
    seconds = 0; \
    while (time >= 60) { \
        seconds++; \
        time -= 60; \
    } \
    minutes = 0; \
    while (seconds >= 60) { \
        minutes++; \
        seconds -= 60; \
    } \
    clock[0] = minutes + '0'; \
    clock[1] = ':'; \
    tens = 0; \
    while (seconds >= 10) { \
        tens++; \
        seconds -= 10; \
    } \
    clock[2] = tens + '0'; \
    clock[3] = seconds + '0'; \
    clock[4] = 0; \
}

#ifdef VERSION_EUR
extern s8 gLanguage;
#endif

/* The label "record" in the language of the game */
#define SPRITE_LOOK(info) { \
    gSprites[sprite].gfx = gSpriteTable[info].gfx; \
    gSprites[sprite].palette = gSpriteTable[info].palette; \
}

void init_hud_time_record(struct Object *obj)
{
    char clock[8];
    s32 sprite, time, seconds, minutes, tens, i;
    s32 x;                      /* of the sprite, then of the text */
    struct Sprite *spr;

    obj->flags = HUD_SPRITE_FLAGS;
    obj->y = 140 << 8;
    obj->x = 48 << 8;
    sprite = obj->sprite = spr_get_info(11);
    x = -24;
#ifdef VERSION_EUR
    if (gLanguage == 3)
        x = -20;
    else if (gLanguage == 4)
        x = -18;
#endif
    spr = &gSprites[sprite];
    spr->y = 8;
    spr->x = x;
#ifndef VERSION_EUR
    x = 0;
#endif
    spr->unk4 = 0;
    spr->scale = 0x100;
    spr->flags = 0;
    spr->anim = 0;
#ifdef VERSION_EUR
    switch (gLanguage) {
    case 0:
        SPRITE_LOOK(179);
        break;
    case 1:
        SPRITE_LOOK(180);
        break;
    case 2:
        SPRITE_LOOK(181);
        break;
    case 3:
        SPRITE_LOOK(182);
        break;
    case 4:
        SPRITE_LOOK(183);
        break;
    }
#else
    SPRITE_LOOK(179);
#endif
    sprite = gSpriteNext[sprite];
    TIME_TEXT(gGameSetup.lapRecord);
    x = 0;
#ifdef VERSION_EUR
    if (gLanguage == 3)
        x = 10;
    else if (gLanguage == 4)
        x = 14;
#endif
    hud_text_draw(clock, FONT_SMALL, sprite, x, 0);
    i = 4;
    while (i--)
        sprite = gSpriteNext[sprite];
    TIME_TEXT(gGameSetup.raceRecord);
    hud_text_draw(clock, FONT_SMALL, sprite, x, 9);
    obj_add_draw(obj);
}
#endif
