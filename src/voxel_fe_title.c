/* Front end: title menu, choice of the mode, the stored Grand Prix */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

struct FeSlide {
    s32 textFrom;
    s32 textDelay;
    s32 panelFrom;
    s32 panelDelay;
};

extern u8 gLinkSafeCopy;
extern void *gCubeWipe;
extern const struct FePos gTitleMenuPos[3];
extern const struct FeSlide gTitleMenuSlides[3];
extern const s32 gTitleMenuTexts[3];
extern const s32 gModeSprites[5], gLinkModeSprites[3];
extern const s32 gModeTexts[5], gLinkModeTexts[3];
extern const struct FePos gModePos[5], gLinkModePos[3];
extern const struct FeSlide gModeSlides[5], gLinkModeSlides[3];
extern const s32 gModeStates[5], gLinkModeStates[3];
extern const s32 gModeAnimSpeeds[5], gLinkModeAnimSpeeds[3];
extern const u32 gModeNewBits[5];
extern const s32 gModeMoves[4][4];
extern const s32 gModeCentreMoves[2][4];
extern const s32 gCourseTexts[16];
extern const s32 gCupCourseTexts[4][5];
extern const s32 gBottlesCupTitleTexts[4];
extern const s32 gGruntyCupTitleTexts[4];
extern const char gFmtRaceOf[];
extern const s16 gSinTable256[256];

extern void link_stop(void);
extern void sprite_gfx_unload(s32 resource);
extern s32 char_icon_sprite_get(s32 character);
extern u32 text_copy(char *dst, s32 text);
extern void strcat_w(char *dst, u32 dstFlags, const char *src, u32 srcFlags);
extern void fe_item_draw4(struct FeMode *item);

void title_menu_draw(void)
{
    s32 i;

    fe_item_draw(&gMenuState->titleLogo);
    for (i = 0; i < 3; i++) {
        struct FeButton *row = &gMenuState->titleRows[i];

        row->panel.flags = 0;
        if (gMenuState->titleRow == i) {
            s32 y;
            u32 flags;

            if (gMenuState->phase == 1 && gMenuState->step > 0 && gMenuState->step <= 5) {
                text_sprite_wave_on(row->text.sprite);
                flags = 0;
            } else {
                flags = 0x40;
            }
            sprite_anim_pingpong(gMenuState->titleArrows[0], 0x48);
            sprite_anim_pingpong(gMenuState->titleArrows[1], 0x48);
            y = gTitleMenuPos[i].y;
            sprite_draw_at(gMenuState->titleArrows[0], 20, y, flags);
            sprite_draw_at(gMenuState->titleArrows[1], 226, y, flags);
            sprite_set_palette(row->panel.sprite, 0x25);
        } else {
            sprite_set_palette(row->panel.sprite, 0x22);
        }
        fe_item_draw2(row);
    }
}

s32 state_00_title_menu(void)
{
    s32 done = 0;
    s32 ret = 0;
    s32 i;

    switch (gMenuState->step) {
    case 0: {
        struct FeItem *logo;

        if (gLinkActive) {
            link_stop();
            gLinkActive = 0;
            gLinkSafeCopy = 0;
            gGameMode.myLinkId = 0;
            gGameMode.playerCount = 1;
        }
        fe_open_page(3);
        menu_set_background(3, 3);
        logo = &gMenuState->titleLogo;
        if (sprite_gfx_is_compressed(0x44) && !sprite_gfx_is_loaded(0x44))
            sprite_gfx_load(0x44);
        logo->sprite = sprite_create(0x44);
        sprite_set_layer(logo->sprite, 30, 1);
        logo->x = 123;
        logo->y = 48;
        logo->flags = 0;
        logo->slideFrom = 2;
        logo->slideDelay = 15;
        for (i = 0; i < 3; i++) {
            struct FeButton *row = &gMenuState->titleRows[i];
            s32 x, y;

            row->text.sprite = text_create_by_id(gTitleMenuTexts[i], 0x1003);
            sprite_set_layer(row->text.sprite, 25, 1);
            x = gTitleMenuPos[i].x;
            row->text.x = x - (gTextWidth >> 1);
            y = gTitleMenuPos[i].y;
            row->text.y = y - 8;
            row->text.flags = 0;
            row->text.slideFrom = gTitleMenuSlides[i].textFrom;
            row->text.slideDelay = gTitleMenuSlides[i].textDelay;
            row->panel.sprite = sprite_create(title_panel_sprite_by_width(gTextWidth));
            sprite_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = x;
            row->panel.y = y;
            row->panel.flags = 0;
            row->panel.slideFrom = gTitleMenuSlides[i].panelFrom;
            row->panel.slideDelay = gTitleMenuSlides[i].panelDelay;
        }
        if (sprite_gfx_is_compressed(0x63) && !sprite_gfx_is_loaded(0x63))
            sprite_gfx_load(0x63);
        gMenuState->titleArrows[0] = sprite_create(0x63);
        sprite_set_layer(gMenuState->titleArrows[0], 20, 1);
        gMenuState->titleArrows[1] = sprite_create(0x63);
        sprite_set_layer(gMenuState->titleArrows[1], 20, 1);
        if (gGameMode.mode == 0x20) {
            gGameMode.mode = 0;
            wipe_start_full(1, 1);
            gMenuState->slideTimer = 0;
            gMenuState->step = 1;
        } else {
            gMenuState->step = 3;
        }
        break;
    }
    case 1:
        fe_slide_in();
        if (wipe_update())
            gMenuState->step = 3;
        break;
    case 3:
        if (gCubeWipe) {
            if (fe_cube_wipe_uncover())
                gMenuState->step = 5;
        } else {
            gMenuState->step = 5;
        }
        break;
    case 5:
        switch ((u32)gMenuState->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
            gMenuState->soundCue = 4;
            gMenuState->step = STEP_LEAVE;
            break;
        case 1:
            gMenuState->soundCue = 1;
            text_sprite_wave_off(gMenuState->titleRows[gMenuState->titleRow].text.sprite);
            if (gMenuState->titleRow > 0)
                gMenuState->titleRow--;
            else
                gMenuState->titleRow = 2;
            break;
        case 2:
            gMenuState->soundCue = 1;
            text_sprite_wave_off(gMenuState->titleRows[gMenuState->titleRow].text.sprite);
            if (gMenuState->titleRow < 2)
                gMenuState->titleRow++;
            else
                gMenuState->titleRow = 0;
            break;
        }
        break;
    case STEP_LEAVE:
        done = fe_slide_out(30, 2);
        break;
    }
    if (done) {
        switch (gMenuState->titleRow) {
        case 0:
            sprite_gfx_unload(0x44);
            fe_goto_state(1);
            break;
        case 1:
            fe_goto_state(0x35);
            break;
        case 2:
            sprite_gfx_unload(0x44);
            fe_goto_state(0x37);
            break;
        }
        ret = 1;
    } else {
        fe_bg_scroll_update();
        title_menu_draw();
    }
    return ret;
}

void mode_select_reset_icons(void)
{
    s32 i;

    gMenuState->pulse = 0;
    for (i = 0; i < gMenuState->modeCount; i++) {
        sprite_set_scale(gMenuState->modes[i].picture.sprite, 0x100, 0x100, 0);
        sprite_set_scale(gMenuState->modes[i].shadow.sprite, 0x100, 0x100, 0);
        text_sprite_wave_off(gMenuState->modes[i].text.sprite);
    }
}

void mode_select_draw(void)
{
    s32 i;
    u16 scale;

    gMenuState->pulse += 18;
    scale = (gSinTable256[gMenuState->pulse >> 1] >> 3) + 0x100;
    for (i = 0; i < gMenuState->modeCount; i++) {
        struct FeMode *mode = &gMenuState->modes[i];

        if (gGameMode.gameType == i) {
            sprite_set_scale(mode->shadow.sprite, scale, scale, 0);
            text_sprite_wave_on(mode->text.sprite);
        }
        if (gLinkActive) {
            sprite_anim_pingpong(mode->picture.sprite, gLinkModeAnimSpeeds[i]);
        } else {
            sprite_anim_pingpong(mode->picture.sprite, gModeAnimSpeeds[i]);
            if (gSaveData.noticeFlags & gModeNewBits[i]) {
                sprite_step_anim(gMenuState->modeNew[i].sprite, 0x30);
                fe_item_draw(&gMenuState->modeNew[i]);
            }
        }
        fe_item_draw4(mode);
    }
}

s32 state_01_mode_select(void)
{
    s32 done = 0;
    s32 ret = 0;
    s32 i;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        menu_set_background(3, 3);
        menu_draw_title(2, 2, 2, 10);
        if (gGameMode.unk10 != -1)
            gGameMode.unk10 = gGameMode.gameType;
        if (gLinkActive) {
            gGameMode.gameType = 0;
            gMenuState->modeCount = 3;
        } else {
            gMenuState->modeCount = 5;
        }
        for (i = 0; i < gMenuState->modeCount; i++) {
            const struct FeSlide *slide;
            const struct FePos *pos;
            struct FeMode *mode;
            s32 res, text;

            if (gLinkActive) {
                res = gLinkModeSprites[i];
                text = gLinkModeTexts[i];
                pos = &gLinkModePos[i];
                slide = &gLinkModeSlides[i];
            } else {
                res = gModeSprites[i];
                text = gModeTexts[i];
                pos = &gModePos[i];
                slide = &gModeSlides[i];
            }
            mode = &gMenuState->modes[i];
            if (sprite_gfx_is_compressed(res) && !sprite_gfx_is_loaded(res))
                sprite_gfx_load(res);
            mode->picture.sprite = sprite_create(res);
            sprite_set_layer(mode->picture.sprite, 25, 1);
            mode->picture.x = pos->x;
            mode->picture.y = pos->y;
            mode->picture.flags = 0;
            mode->picture.slideFrom = slide->textFrom;
            mode->picture.slideDelay = slide->textDelay;
            if (sprite_gfx_is_compressed(0x66) && !sprite_gfx_is_loaded(0x66))
                sprite_gfx_load(0x66);
            mode->shadow.sprite = sprite_create(0x66);
            sprite_set_layer(mode->shadow.sprite, 30, 1);
            mode->shadow.x = pos->x;
            mode->shadow.y = pos->y;
            mode->shadow.flags = 0;
            mode->shadow.slideFrom = slide->textFrom;
            mode->shadow.slideDelay = slide->textDelay;
            mode->text.sprite = text_create_by_id(text, 0x1002);
            sprite_set_layer(mode->text.sprite, 22, 1);
            mode->text.x = pos->x - (gTextWidth >> 1);
            mode->text.y = pos->y + 25;
            mode->text.flags = 0;
            mode->text.slideFrom = slide->panelFrom;
            mode->text.slideDelay = slide->panelDelay;
            mode->panel.sprite = sprite_create(panel_sprite_by_width(gTextWidth));
            sprite_set_layer(mode->panel.sprite, 30, 1);
            mode->panel.x = pos->x;
            mode->panel.y = pos->y + 33;
            mode->panel.flags = 0;
            mode->panel.slideFrom = slide->panelFrom;
            mode->panel.slideDelay = slide->panelDelay;
            if (!gLinkActive && gSaveData.noticeFlags & gModeNewBits[i]) {
                struct FeItem *mark;

                if (sprite_gfx_is_compressed(0x10D) && !sprite_gfx_is_loaded(0x10D))
                    sprite_gfx_load(0x10D);
                mark = &gMenuState->modeNew[i];
                mark->sprite = sprite_create(0x10D);
                sprite_set_layer(mark->sprite, 31, 1);
                mark->x = pos->x - 20;
                mark->y = pos->y - 16;
                mark->flags = 0;
                mark->slideFrom = slide->textFrom;
                mark->slideDelay = slide->textDelay;
            }
        }
        if (gGameMode.feReturn == 3) {
            gGameMode.feReturn = 0;
            wipe_start_full(1, 1);
            gMenuState->slideTimer = 0;
            gMenuState->step = 1;
        } else {
            gMenuState->step = 3;
        }
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gMenuState->step = 3;
        break;
    case 3:
        if (fe_cube_wipe_uncover())
            gMenuState->step = 5;
        break;
    case 5:
        switch (gMenuState->action[0]) {
        case 5:
        case 6:
            gMenuState->step = STEP_LEAVE;
            break;
        case 7:
            gMenuState->soundCue = 5;
            gMenuState->step = STEP_BACK;
            break;
        case 1:
        case 2:
        case 3:
        case 4: {
            s32 next = -1;

            if (!gLinkActive) {
                if (gGameMode.gameType == 4) {
                    if (gMenuState->modeFrom >= 0) {
                        if (gMenuState->modeFrom <= 1)
                            next = gModeCentreMoves[0][gMenuState->action[gGameMode.myLinkId] - 1];
                        else if (gMenuState->modeFrom <= 3)
                            next = gModeCentreMoves[1][gMenuState->action[gGameMode.myLinkId] - 1];
                    }
                } else {
                    next = gModeMoves[gGameMode.gameType][gMenuState->action[gGameMode.myLinkId] - 1];
                }
            } else {
                if (gGameMode.gameType != 1 && gMenuState->action[0] == 4)
                    next = 1;
                if (gGameMode.gameType != 0 && gMenuState->action[0] == 3)
                    next = 0;
                if (gGameMode.gameType != 2 && gMenuState->action[0] == 2)
                    next = 2;
            }
            if (next != -1) {
                gMenuState->soundCue = 1;
                gMenuState->modeFrom = gGameMode.gameType;
                gGameMode.gameType = next;
                mode_select_reset_icons();
            }
            break;
        }
        }
        break;
    case STEP_LEAVE:
        switch (gGameMode.gameType) {
        case 3:
        case 4:
            done = fe_cube_wipe_cover();
            break;
        default:
            done = fe_window_wipe();
            break;
        }
        break;
    case STEP_BACK:
        done = fe_slide_out(30, 1);
        break;
    }
    mode_select_draw();
    fe_bg_scroll_update();
    if (done) {
        if (gGameMode.gameType != gGameMode.unk10)
            selection_reset();
        if (gGameMode.gameType == 0 && gSaveData.cheatoVisit && !gLinkActive)
            fe_goto_state(0x11);
        else if (gLinkActive)
            fe_goto_state(gLinkModeStates[gGameMode.gameType]);
        else {
            gSaveData.noticeFlags &= ~gModeNewBits[gGameMode.gameType];
            fe_goto_state(gModeStates[gGameMode.gameType]);
        }
        ret = 1;
    }
    return ret;
}

void save_found_draw(void)
{
    sprite_anim_pingpong(gMenuState->savePicture.text.sprite, gModeAnimSpeeds[0]);
    fe_item_draw2(&gMenuState->savePicture);
    fe_item_draw2(&gMenuState->saveCup);
    fe_item_draw2(&gMenuState->saveCourse);
    fe_item_draw2(&gMenuState->confirmYes);
    fe_item_draw2(&gMenuState->confirmNo);
    fe_item_draw(&gMenuState->saveCharacter);
    fe_item_draw2(&gMenuState->saveRace);
}
#endif
