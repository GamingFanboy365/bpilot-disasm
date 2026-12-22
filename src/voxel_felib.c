/* Front end: items, panels, slides, backgrounds, windows, state changes */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_frontend.h"

#define CUE_WIPE_OPEN 6
#define CUE_WIPE_CLOSE 7

extern const s32 gDefaultName[3];
extern const s32 gBackgroundBlendMasks[];
extern const s32 gMenuBackgroundPalettes[];
extern const char gFmtOutOf16[];

extern void hdma_vblank(void);
extern void vblank_handler(void);
extern void audio_set_fx_vol(s32 volume);
extern s32 music_volume_calc(s32 volume);
extern void music_set_volume(s32 volume);
extern void pal_bg_load(s32 palette);
extern s32 text_copy(char *dst, s32 text);
extern void strcat_w(char *dst, s32 length, const char *src, s32 a3);

void fe_item_draw4(struct FeItem *items)
{
    fe_item_draw(&items[0]);
    fe_item_draw(&items[1]);
    fe_item_draw(&items[2]);
    fe_item_draw(&items[3]);
}

void fe_vblank_intr(void)
{
    hdma_vblank();
    vblank_handler();
}

void fe_slide_setup(s32 time, s32 x, s32 y)
{
    gMenuState->slideTimer = time;
    gMenuState->slideX = x;
    gMenuState->slideY = y;
    gMenuState->pulse = 0;
}

void sfx_volume_set(s32 volume)
{
    gSaveData.sfxVolume = volume;
    audio_set_fx_vol(gSaveData.sfxVolume >> 1);
}

void music_volume_set(s32 volume)
{
    gSaveData.musicVolume = volume;
    music_set_volume(music_volume_calc(volume));
}

s32 fe_slide_in(void)
{
    if (gMenuState->slideTimer == 0) {
        gMenuState->ready = 1;
        return 1;
    }
    gMenuState->slideTimer--;
    return 0;
}

s32 fe_slide_out(u32 time, s32 unused)
{
    if (gMenuState->slideTimer >= time) {
        gMenuState->ready = 1;
        return 1;
    }
    gMenuState->slideTimer++;
    return 0;
}

void race_points_clear(void)
{
    s32 i;

    for (i = 0; i < 8; i++)
        gGameMode.points[i] = 0;
}

void game_state_reset(s32 keepMode)
{
    s32 i;

    if (keepMode) {
        gGameMode.state = 0;
        gGameMode.optionRow = 1;
    }
    gGameMode.lastGameType = -1;
    for (i = 0; i < 3; i++)
        gSaveData.defaultName[i] = gDefaultName[i];
    gSaveData.noticeFlags = 0;
    for (i = 0; i < 16; i++)
        gSaveData.courseOrder[i] = 0;
    gGameMode.chosenChars[0] = 0;
    gGameMode.chosenChars[1] = 1;
    gGameMode.chosenChars[2] = 2;
    gGameMode.chosenChars[3] = 3;
    gGameMode.cup = 0;
    gGameMode.track = 0;
    gSaveData.cup = 0;
    gSaveData.track = 0;
    gSaveData.character = 0;
    gSaveData.plane = 0;
    gSaveData.gpClass = 0;
    race_points_clear();
    gSaveData.cheatoVisit = 0;
}

void fe_bg_scroll_reset(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        gMenuState->scroll[i].x = 0;
        gMenuState->scroll[i].y = 0;
    }
}

void fe_bg_scroll_wrap(void)
{
    gMenuState->scroll[0].y = wrap_range(gMenuState->scroll[0].y, gMenuState->background * 288 << 8, (gMenuState->background * 288 + 128) << 8);
}

void fe_bg_blend_init(s32 background, s32 next)
{
    s32 mask;

    blend_set_mode(1);
    mask = gBackgroundBlendMasks[0];
    blend_set_first(mask, 16);
    blend_set_second(0x1E - mask, 16);
    gMenuState->background = background;
    gMenuState->nextBackground = next;
    gMenuState->blend = 0;
    gMenuState->bgFade = 0;
    fe_bg_blend_apply();
}

void menu_set_background(s32 background, s32 next)
{
    if (background != gMenuState->background || next != gMenuState->nextBackground) {
        gMenuState->background = background;
        gMenuState->nextBackground = next;
        gMenuState->bgFade = 1;
    }
}

void fe_bg_blend_apply(void)
{
    blend_lerp(0, 16, 16, 0, gMenuState->blend);
}

void fe_open_page(s32 page)
{
    if (!level_is_playable(page) && gBgSystem->page != page) {
        bg_free();
        page_open(page);
        pal_bg_set_brightness(0x100, 0);
        pal_obj_set_brightness(0x100);
        pal_obj_mark_dirty();
        fe_bg_blend_init(3, 3);
        camera_set_xy(0, 0);
        camera_set_mode2(4);
        camera2d_start(1);
    }
    if (page == 3) {
        switch (gGameMode.state) {
        case 0:
        case 1:
        case 22:
        case 27:
        case 33:
        case 46:
            page_music_play(page);
            break;
        }
    } else {
        page_music_play(page);
    }
}

void fe_windows_close(void)
{
    if ((gMenuState->windowFlags & 2) && gMenuState->windows[1]) {
        win_erase(gMenuState->windows[1]);
        gMenuState->windows[1] = NULL;
    }
    if ((gMenuState->windowFlags & 1) && gMenuState->windows[0]) {
        win_erase(gMenuState->windows[0]);
        gMenuState->windows[0] = NULL;
    }
    gMenuState->windowFlags = 0;
    if (gMenuState->bgFade == 8)
        gMenuState->bgFade = 0;
}

/* The background changes: fades out, loads the palette, fades in; or a window opens or closes */
s32 fe_bg_crossfade_update(void)
{
    s32 done = 0;
    s32 mask;
    s32 background;

    switch (gMenuState->bgFade) {
    case 0:
        if (gMenuState->windowFlags)
            gMenuState->bgFade = 6;
        break;
    case 1:
        gMenuState->bgFade = 2;
        break;
    case 2:
        gMenuState->blend -= 0x14;
        if (gMenuState->blend < 0) {
            gMenuState->blend = 0;
            gMenuState->bgFade = 3;
        }
        break;
    case 3:
        gMenuState->scroll[0].x = gMenuState->nextBackground << 16;
        background = gMenuState->background;
        gMenuState->scroll[0].y = background * 288 << 8;
        pal_bg_load(gMenuBackgroundPalettes[background]);
        gMenuState->brightnessShown = gMenuState->brightness - 1;
        gMenuState->bgFade = 4;
        break;
    case 4:
        gMenuState->blend += 0x10;
        if (gMenuState->blend > 0x100) {
            gMenuState->blend = 0x100;
            gMenuState->bgFade = 5;
        }
        break;
    case 5:
        gMenuState->bgFade = 0;
        done = 1;
        break;
    case 6:
        win_open();
        gMenuState->blend = 0;
        fe_bg_blend_apply();
        if (gMenuState->windowFlags & 1)
            gMenuState->windows[0] = win_draw_frame(8, 136, 232, 160);
        if (gMenuState->windowFlags & 2)
            gMenuState->windows[1] = win_draw_frame(40, 40, 200, 112);
        gMenuState->bgFade = 7;
        break;
    case 7:
        gMenuState->blend += 0x10;
        if (gMenuState->blend > 0x80) {
            gMenuState->blend = 0x80;
            gMenuState->bgFade = 8;
        }
        break;
    case 9:
        gMenuState->blend -= 0x14;
        if (gMenuState->blend < 0) {
            gMenuState->blend = 0;
            gMenuState->bgFade = 10;
        }
        break;
    case 10:
        fe_windows_close();
        gMenuState->blend = 0x100;
        mask = gBackgroundBlendMasks[0];
        blend_set_first(mask, 16);
        blend_set_second(0x1E - mask, 16);
        fe_bg_blend_apply();
        gMenuState->bgFade = 0;
        break;
    }
    return done;
}

/* The heading of a screen, centred on its panel */
void menu_draw_title(s32 text, s32 textFrom, s32 panelFrom, s32 delay)
{
    struct FeButton *title = &gMenuState->title;

    title->text.sprite = text_create_by_id(text, 3);
    sprite_set_layer(title->text.sprite, 25, 1);
    title->text.x = 120 - (gTextWidth >> 1);
    title->text.y = 4;
    title->text.flags = 0;
    title->text.slideFrom = textFrom;
    title->text.slideDelay = delay;
    title->panel.sprite = sprite_create(title_panel_sprite_by_width(gTextWidth));
    sprite_set_layer(title->panel.sprite, 30, 1);
    title->panel.x = 120;
    title->panel.y = 12;
    title->panel.flags = 0;
    title->panel.slideFrom = panelFrom;
    title->panel.slideDelay = delay;
    sprite_draw_at(title->text.sprite, title->text.x, title->text.y, 0x40);
    sprite_draw_at(title->panel.sprite, title->panel.x, title->panel.y, 0x40);
    gMenuState->titleShown = 1;
}

/* The course name or "<course> 1/16" at the bottom of the screen */
void fe_footer_create(s32 kind, s32 slideFrom, s32 a2, s32 slideDelay)
{
    struct FeButton *item = &gMenuState->footer;

    switch (kind) {
    case 0:
        item->text.sprite = text_create_by_id(course_text_id_get(), 3);
        break;
    case 1: {
        char *text = heap_alloc(0x100, 8);
        char *number = heap_alloc(0x100, 8);
        s32 length = text_copy(text, 0x50);

        str_format(number, gFmtOutOf16, gGameMode.track + 1);
        strcat_w(text, length, number, 0);
        item->text.sprite = text_create(text, 3);
        heap_free(text);
        heap_free(number);
        break;
    }
    }
    sprite_set_layer(item->text.sprite, 25, 0);
    item->text.x = 120 - (gTextWidth >> 1);
    item->text.y = 139;
    item->text.flags = 0;
    item->text.slideFrom = slideFrom;
    item->text.slideDelay = slideDelay;
    item->panel.sprite = sprite_create(title_panel_sprite_by_width(gTextWidth));
    sprite_set_layer(item->panel.sprite, 30, 0);
    item->panel.x = 120;
    item->panel.y = 147;
    item->panel.flags = 0;
    item->panel.slideFrom = a2;
    item->panel.slideDelay = slideDelay;
    sprite_draw_at(item->text.sprite, item->text.x, item->text.y, 0x40);
    sprite_draw_at(item->panel.sprite, item->panel.x, item->panel.y, 0x40);
    gMenuState->footerShown = 1;
}

/* Moves the wipe over the screen; 1 = finished, the next one goes the other way */
s32 fe_window_wipe(void)
{
    s32 done = 0;

    if (!gMenuState->wipeActive) {
        if (gMenuState->wipeOpen) {
            gMenuState->soundCue = CUE_WIPE_OPEN;
            gMenuState->wipePos = -0x7400;
            gMenuState->scroll[2].y = 0x10000;
        } else {
            gMenuState->soundCue = CUE_WIPE_CLOSE;
            gMenuState->wipePos = 0x15400;
            gMenuState->scroll[2].y = 0;
        }
        REG16(0x04000044) = 0xFF;
        if (gMenuState->wipeOpen) {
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
    if (gMenuState->wipeOpen) {
        gMenuState->wipePos += 0xA00;
        gMenuState->scroll[2].x = -gMenuState->wipePos - 0x16000;
        if (gMenuState->wipePos > 0x15400)
            done = 1;
    } else {
        gMenuState->wipePos -= 0xA00;
        gMenuState->scroll[2].x = 0x15400 - gMenuState->wipePos;
        if (gMenuState->wipePos < -0x7400)
            done = 1;
    }
    if (done) {
        gMenuState->wipeOpen = !gMenuState->wipeOpen;
        gMenuState->wipeActive = 0;
    } else {
        gMenuState->wipeActive = 1;
    }
    return done;
}

void fe_goto_state(s32 state)
{
    switch (gMenuState->step) {
    case STEP_LEAVE:
        gMenuState->nextState = state;
        break;
    case STEP_BACK:
        if (gGameMode.state == 2)
            gMenuState->nextState = gMenuState->returnState;
        else
            gMenuState->nextState = gMenuStates[gGameMode.state].backState;
        break;
    case STEP_ASK_RETURN:
        gMenuState->returnState = gGameMode.state;
        gMenuState->nextState = 2;
        break;
    }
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
        return fe_cube_wipe_cover();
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

void fe_item_draw(struct FeItem *item)
{
    struct { s32 x, y; } pos;
    s32 time;

    if (gMenuState->slideTimer && item->slideFrom) {
        time = gMenuState->slideTimer - item->slideDelay;
        if (time < 0)
            time = 0;
        pos.x = time * gMenuState->slideX;
        pos.y = time * gMenuState->slideY;
        switch (item->slideFrom) {
        case 1:
            pos.x = item->x;
            pos.y = item->y + pos.y;
            break;
        case 2:
            pos.x = item->x;
            pos.y = item->y - pos.y;
            break;
        case 4:
            pos.x = item->x - pos.x;
            pos.y = item->y;
            break;
        case 3:
            pos.x = item->x + pos.x;
            pos.y = item->y;
            break;
        }
    } else {
        pos.x = item->x;
        pos.y = item->y;
    }
    sprite_draw_at(item->sprite, pos.x << 8, pos.y << 8, item->flags | 0x80);
}

#endif
