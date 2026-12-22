/* Front end: resets, backgrounds, state changes */
#include "frontend.h"

extern const char gFmtOutOf16[];

extern s32 text_copy(char *dst, s32 text);
extern void strcat_w(char *dst, s32 length, const char *src, s32 a3);

extern const s32 gDefaultNameLetters[3];
extern const s32 gCourseNameTexts[16];
extern const s32 gCupTrackNameTexts[2][4][5];

void race_points_clear(void)
{
    s32 i;

    for (i = 0; i < 8; i++)
        gGameMode.points[i] = 0;
}

void game_state_reset(s32 keepMode)
{
    s32 i;

    if (keepMode)
        gGameMode.state = 0;
    for (i = 0; i < 3; i++)
        gSave.defaultName[i] = gDefaultNameLetters[i];
    gSave.noticeFlags = 0;
    for (i = 0; i < 16; i++)
        gSave.courseOrder[i] = 0;
    gGameMode.chosenChars[0] = 0;
    gGameMode.chosenChars[1] = 1;
    gGameMode.chosenChars[2] = 2;
    gGameMode.chosenChars[3] = 3;
    gGameMode.ghostCourse = -1;
    gSave.gpCup = 0;
    gSave.gpTrack = 0;
    gSave.gpCharacter = 0;
    gGameMode.cup = 0;
    gGameMode.track = 0;
    gSave.gpClass = 0;
    race_points_clear();
    gSave.cheatoVisit = 0;
}

/* Brings value back between lo and hi, both included */
s32 wrap_range(s32 value, s32 lo, s32 hi)
{
    s32 size = hi - lo + 1;

    while (value > hi)
        value -= size;
    while (value < lo)
        value += size;
    return value;
}

void fe_bg_scroll_wrap_y(s32 layer)
{
    gFe->scroll[layer].y = wrap_range(gFe->scroll[layer].y, gFe->background * 288 << 8, (gFe->background * 288 + 128) << 8);
}

void fe_bg_request(s32 background, s32 how)
{
#ifndef VERSION_PROTO
    if (gLinkMode) {
        gFe->background = 3;
        gFe->nextBackground = 3;
        gFe->scroll[0].x = 0x30000;
        gFe->scroll[0].y = 0x36000;
    } else
#endif
    if (background != gFe->background || gFe->nextBackground != how) {
        gFe->background = background;
        gFe->nextBackground = how;
        gFe->bgFade = 1;
    }
}

void fe_bg_blend_apply(void)
{
    blend_lerp(0, 16, 16, 0, gFe->blend);
}

#ifdef VERSION_PROTO
void fe_bg_blend_init(s32 background, s32 next)
#else
void fe_bg_blend_init(void)
#endif
{
    blend_set_mode(1);
    blend_set_first(2, 16);
    blend_set_second(0x1C, 16);
#ifdef VERSION_PROTO
    gFe->background = background;
    gFe->nextBackground = next;
#else
    gFe->background = 3;
    gFe->nextBackground = 3;
    gFe->scroll[0].x = gFe->background << 16;
    gFe->scroll[0].y = 0x36000;
#endif
    gFe->blend = 0;
    gFe->bgFade = 0;
    fe_bg_blend_apply();
}

void fe_open_page(s32 page)
{
    if (gBgSystem->page != page) {
        bg_free();
        fe_page_load(page);
        pal_bg_set_brightness(0x100, 0);
        pal_obj_set_brightness(0x100);
        pal_obj_mark_dirty();
        if (page == 3)
#ifdef VERSION_PROTO
            fe_bg_blend_init(3, 3);
#else
            fe_bg_blend_init();
#endif
        else
            blend_set_mode(0);
        scroll_set_target(0, 0);
        scroll_set_mode(4);
        scroll_start(1);
#ifndef VERSION_PROTO
        fe_bg_scroll_reset();
#endif
    }
}

void fe_windows_close(void)
{
    if ((gFe->windowFlags & 2) && gFe->windows[1]) {
        win_erase(gFe->windows[1]);
        gFe->windows[1] = NULL;
        if (!gFe->windows[0])
            win_close();
    }
    if ((gFe->windowFlags & 1) && gFe->windows[0]) {
        win_erase(gFe->windows[0]);
        gFe->windows[0] = NULL;
        if (!gFe->windows[1])
            win_close();
    }
    gFe->windowFlags = 0;
    if (gFe->bgFade == 8)
        gFe->bgFade = 0;
}

void fe_windows_fade_out(void)
{
    if (!gLinkMode)
        gFe->bgFade = 9;
}

/* The heading of a screen, centred on its panel */
void fe_title_bar_create(s32 text, s32 textFrom, s32 panelFrom, s32 delay)
{
    struct FeButton *title = &gFe->title;

    title->text.sprite = text_sprite_create(text, 2);
    spr_set_layer(title->text.sprite, 25, 1);
    title->text.x = 120 - (gTextWidth >> 1);
    title->text.y = 1;
    title->text.flags = 0;
    title->text.slideFrom = textFrom;
    title->text.slideDelay = delay;
    title->panel.sprite = spr_create(panel_sprite_by_width(gTextWidth));
    spr_set_layer(title->panel.sprite, 30, 1);
    title->panel.x = 120;
    title->panel.y = 12;
    title->panel.flags = 0;
    title->panel.slideFrom = panelFrom;
    title->panel.slideDelay = delay;
    spr_set_pos(title->text.sprite, title->text.x, title->text.y, 0x40);
    spr_set_pos(title->panel.sprite, title->panel.x, title->panel.y, 0x40);
    gFe->titleShown = 1;
}

s32 track_name_text_get(s32 track)
{
    s32 course;

    switch (fe_get_mode_class()) {
    case 0:
        return gCupTrackNameTexts[0][gGameMode.cup][track];
    case 1:
        return gCupTrackNameTexts[1][gGameMode.cup][track];
    case 2:
    case 3:
        course = gSave.courseOrder[gGameMode.track];
        if (course > 16)
            course -= 16;
        return gCourseNameTexts[course];
    }
    return -1;
}

void fe_goto_state(s32 state)
{
    switch (gFe->step) {
    case STEP_LEAVE:
        gFe->nextState = state;
        break;
    case STEP_BACK:
        if (gGameMode.state == 2)
            gFe->nextState = gFe->returnState;
        else
            gFe->nextState = gFeStates[gGameMode.state].backState;
        break;
    case STEP_ASK_RETURN:
        gFe->returnState = gGameMode.state;
        gFe->nextState = 2;
        break;
    }
}

/* The course name or "<course> 1/16" at the bottom of the screen */
void fe_footer_create(s32 kind, s32 slideFrom, s32 a2, s32 slideDelay)
{
    struct FeButton *item = &gFe->footer;

    switch (kind) {
    case 0:
        item->text.sprite = text_sprite_create(track_name_text_get(gGameMode.track), 2);
        break;
    case 1: {
        char *text = mem_alloc(0x100, 8);
        char *number = mem_alloc(0x100, 8);
        s32 length = text_copy(text, 88);

        sprintf(number, gFmtOutOf16, gGameMode.track + 1);
        strcat_w(text, length, number, 0);
        item->text.sprite = text_sprite_create_str(text, 2);
        mem_free(text);
        mem_free(number);
        break;
    }
    }
    spr_set_layer(item->text.sprite, 25, 0);
    item->text.x = 120 - (gTextWidth >> 1);
    item->text.y = 136;
    item->text.flags = 0;
    item->text.slideFrom = slideFrom;
    item->text.slideDelay = slideDelay;
    item->panel.sprite = spr_create(panel_sprite_by_width(gTextWidth));
    spr_set_layer(item->panel.sprite, 30, 0);
    item->panel.x = 120;
    item->panel.y = 147;
    item->panel.flags = 0;
    item->panel.slideFrom = a2;
    item->panel.slideDelay = slideDelay;
    spr_set_pos(item->text.sprite, item->text.x, item->text.y, 0x40);
    spr_set_pos(item->panel.sprite, item->panel.x, item->panel.y, 0x40);
    gFe->footerShown = 1;
}

/* Moves the wipe over the screen; 1 = finished, the next one goes the other way */
s32 fe_window_wipe(void)
{
    s32 done = 0;

    if (!gFe->wipeActive) {
        if (gFe->wipeOpen) {
            gFe->soundCue = CUE_WIPE_OPEN;
            gFe->wipePos = -0x7400;
            gFe->scroll[2].y = 0x10000;
        } else {
            gFe->soundCue = CUE_WIPE_CLOSE;
            gFe->wipePos = 0x15400;
            gFe->scroll[2].y = 0;
        }
        REG16(0x04000044) = 0xFF;
        if (gFe->wipeOpen) {
            REG16(0x04000040) = 0xFF;
            REG16(0x04000048) = 0x3F3F;
            REG16(0x0400004A) = 0x3F27;
        } else {
            REG16(0x04000040) = 0xFFFF;
            REG16(0x04000048) = 0x3F27;
            REG16(0x0400004A) = 0x3F3F;
        }
        REG16(0x04000000) |= 0x2000;
    }
    if (gFe->wipeOpen) {
        gFe->wipePos += 0xA00;
        gFe->scroll[2].x = -gFe->wipePos - 0x16000;
        if (gFe->wipePos > 0x15400)
            done = 1;
    } else {
        gFe->wipePos -= 0xA00;
        gFe->scroll[2].x = 0x15400 - gFe->wipePos;
        if (gFe->wipePos < -0x7400)
            done = 1;
    }
    if (done) {
        gFe->wipeOpen = !gFe->wipeOpen;
        gFe->wipeActive = 0;
    } else {
        gFe->wipeActive = 1;
    }
    return done;
}
