/* Front end: small functions of the selection pages */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_frontend.h"
#include "voxel_race.h"

struct Speech {
    s32 speaker;
    s32 text;
};

extern const struct Speech gSpeeches[];
extern const u8 gCupDuelOpponents[4][2];
extern const s32 gCupCourseTexts[4][5];
extern const s32 gCourseTexts[16];
extern const s32 gCharIconSprites[];

extern s32 snd_is_playing(s32 handle);

const struct Speech *speech_get(s32 id)
{
    return &gSpeeches[id - 1];     /* they count from 1 */
}

void wipe_start_full(s32 shape, s32 direction)
{
    gMenuState->wipeStarted = 1;
    gRaceState->brightness = 0x100;
    wipe_start(1, direction);
}

s32 default_opponent_get(void)
{
    return gCupDuelOpponents[gGameMode.cup][tt_class_index()];
}

/* "Saving": the text is on the screen for a frame before the save starts */
s32 autosave_screen_update(void)
{
    struct FeButton *item = &gMenuState->autosaveText;

    if (gMenuState->autosaveStep == 0) {
        gMenuState->autosaveStep = 1;
        if (gGameMode.state == 0x39)
            item->text.sprite = text_create_by_id(0x67, 2);
        else
            item->text.sprite = text_create_by_id(0x66, 2);
        sprite_set_layer(item->text.sprite, 25, 1);
        item->text.x = 120 - (gTextWidth >> 1);
        item->text.y = 72;
        item->text.flags = 0;
        item->text.slideFrom = 0;
        item->text.slideDelay = 0;
        item->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
        sprite_set_layer(item->panel.sprite, 30, 1);
        item->panel.x = 120;
        item->panel.y = 80;
        item->panel.flags = 0;
        item->panel.slideFrom = 0;
        item->panel.slideDelay = 0;
        fe_item_draw2(&gMenuState->autosaveText);
        return 0;
    }
    if (!snd_is_playing(gMenuState->cueHandle)) {
        REG16(0x04000040) = 0;
        save_store_safe();
        gMenuState->autosaveStep = 0;
        return 1;
    }
    fe_item_draw2(&gMenuState->autosaveText);
    return 0;
}

s32 course_text_id_get(void)
{
    s32 course;

    switch (gGameMode.gpClass) {
    case 0:
    case 1:
        return gCupCourseTexts[gGameMode.cup][gGameMode.track];
    case 2:
    case 3:
        course = gSaveData.courseOrder[gGameMode.track];
        if (course > 16)
            course -= 16;
        return gCourseTexts[course];
    }
    return -1;
}

s32 char_icon_sprite_get(s32 character)
{
    return gCharIconSprites[character];
}

void selection_reset(void)
{
    s32 i;

    gGameMode.gpClass = 0;
    gGameMode.timeTrialClass = 0;
    gGameMode.jiggyClass = 0;
    gGameMode.cup = 0;
    gGameMode.track = 0;
    for (i = 0; i < 4; i++)
        gGameMode.chosenChars[i] = i;
    gGameMode.plane = 0;
}

/* The state to go back to when a race is given up */
void pause_quit_state_set(void)
{
    switch (gGameMode.mode) {
    case 1:
    case 0x80:
        gGameMode.state = 1;
        break;
    case 4:
        gGameMode.state = 0x2B;
        break;
    case 8:
        gGameMode.state = 0x21;
        break;
    case 2:
        gGameMode.feReturn = 2;
        gGameMode.state = 13;
        break;
    case 0x10:
        break;
    }
}

void pause_retry_state_set(void)
{
    switch (gGameMode.mode) {
    case 4:
        gGameMode.state = 0x2C;
        break;
    case 8:
        gGameMode.state = 0x22;
        break;
    case 0x10:
        break;
    }
}

void confirm_draw(void)
{
    fe_item_draw2(&gMenuState->confirmText);
    fe_item_draw2(&gMenuState->confirmYes);
    fe_item_draw2(&gMenuState->confirmNo);
}

#endif
