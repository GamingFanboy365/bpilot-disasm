/* The mode select page */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define WIPE_SHAPE 1
#define CUE_MODE 1
#define MODE_LEAVE 10
#define MODE_BACK 11
#else
#define WIPE_SHAPE 0
#define CUE_MODE 19
#define CUE_ENTER 2
#define MODE_LEAVE STEP_LEAVE
#define MODE_BACK STEP_BACK
#endif

struct ModeSlide {
    s32 iconFrom;
    s32 panelFrom;
    s32 delay;
};

extern const s16 gSinTable256[];
extern const s32 gModeNoticeBits[6];
extern const struct ModeSlide gModeSlidesMulti[4];
extern const struct ModeSlide gModeSlidesSingle[6];
extern const s32 gModeNeighboursMulti[4][4];
extern const s32 gModeNeighboursSingle[6][4];
extern const s32 gModeNextStatesMulti[4];
extern const s32 gModeNextStatesSingle[6];
extern const s32 gModeStartFramesMulti[4];
extern const s32 gModeStartFramesSingle[6];
extern const s32 gModeAnimSpeedsMulti[4];
extern const s32 gModeAnimSpeedsSingle[6];
extern const struct FePos gModePositionsNoDogfight[3];
extern const struct FePos gModePositionsMulti[4];
extern const struct FePos gModePositionsSingle[6];
extern const s32 gModeSpritesMulti[4];
extern const s32 gModeSpritesSingle[6];
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void music_play_track(s32 track);
extern void spr_set_frame(s32 sprite, s32 frame);
extern s32 any_battle_map_unlocked(void);
extern void mode_menu_name_update(void);

static inline s16 sin_get(u32 angle)
{
    return gSinTable256[angle >> 1];
}

s32 state_01_mode_select(void)
{
    const struct ModeSlide *slide;
    const struct FePos *pos;
    struct FeButton *button;
    struct FeItem *notice;
    s32 i, n, sprite, frame, next;
    u16 scale;
    s32 ret, done;

    done = 0;
    ret = 0;
    switch (gFe->step) {
    case 0:
        music_play_track(28);
        fe_open_page(3);
        fe_bg_request(3, 3);
        selection_reset();
        fe_title_bar_create(2, 2, 2, 10);
        if (gLinkMode) {
            gFe->modeCount = 4;
            if (!any_battle_map_unlocked())
                gFe->modeCount--;
        } else {
            gFe->modeCount = 6;
        }
        for (i = 0; i < gFe->modeCount; i++) {
            /* the tables of the start frames are the wrong way round */
            if (gLinkMode) {
                sprite = gModeSpritesMulti[i];
                if (any_battle_map_unlocked())
                    pos = &gModePositionsMulti[i];
                else
                    pos = &gModePositionsNoDogfight[i];
                frame = gModeStartFramesSingle[i] << 8;
                slide = &gModeSlidesMulti[i];
            } else {
                sprite = gModeSpritesSingle[i];
                pos = &gModePositionsSingle[i];
                frame = gModeStartFramesMulti[i] << 8;
                slide = &gModeSlidesSingle[i];
            }
            button = &gFe->modes[i];
            if (spr_res_is_compressed(sprite) && !spr_res_is_loaded(sprite))
                spr_res_load(sprite);
            button->text.sprite = spr_create(sprite);
            spr_set_layer(button->text.sprite, 25, 1);
            spr_set_frame(button->text.sprite, frame);
            button->text.x = pos->x;
            button->text.y = pos->y;
            button->text.flags = 0;
            button->text.slideFrom = slide->iconFrom;
            button->text.slideDelay = slide->delay;
            if (spr_res_is_compressed(SPRITE_ID(51)) && !spr_res_is_loaded(SPRITE_ID(51)))
                spr_res_load(SPRITE_ID(51));
            button->panel.sprite = spr_create(SPRITE_ID(51));
            spr_set_layer(button->panel.sprite, 30, 1);
            button->panel.x = pos->x;
            button->panel.y = pos->y;
            button->panel.flags = 0;
            button->panel.slideFrom = slide->panelFrom;
            button->panel.slideDelay = slide->delay;
            if (!gLinkMode && (gSave.noticeFlags & gModeNoticeBits[i])) {
                if (spr_res_is_compressed(SPRITE_ID(103)) && !spr_res_is_loaded(SPRITE_ID(103)))
                    spr_res_load(SPRITE_ID(103));
                notice = &gFe->modeNotices[i];
                notice->sprite = spr_create(SPRITE_ID(103));
                spr_set_layer(notice->sprite, 31, 1);
                notice->x = pos->x - 20;
                notice->y = pos->y - 16;
                notice->flags = 0;
                notice->slideFrom = slide->iconFrom;
                notice->slideDelay = slide->delay;
            }
        }
        button = &gFe->modeName;
        button->panel.sprite = spr_create(SPRITE_ID(38));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 120;
        button->panel.y = 150;
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;
        mode_menu_name_update();
        button->text.y = button->panel.y - 8;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = button->panel.slideDelay;
#ifdef VERSION_PROTO
        if (gGameMode.feReturn == RETURN_QUIT) {
#else
        if (gGameMode.feReturn == RETURN_QUIT || gGameMode.gameType == GAME_TYPE_5) {
#endif
            gGameMode.feReturn = RETURN_NONE;
            wipe_start_full(WIPE_SHAPE, 1);
            gFe->slideTimer = 0;
            gFe->step = 1;
        } else {
            gFe->step = 3;
        }
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (counter_anim_update())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
#ifndef VERSION_PROTO
            gFe->soundCue = CUE_ENTER;
            if (gGameMode.gameType == GAME_TYPE_5)
                wipe_start_full(WIPE_SHAPE, 0);
#endif
            gFe->step = MODE_LEAVE;
            break;
        case 7:
            gFe->soundCue = CUE_BACK;
            gFe->step = MODE_BACK;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            if (gLinkMode) {
                next = gModeNeighboursMulti[gGameMode.gameType][gFe->action[0] - 1];
                if (next == 3 && !any_battle_map_unlocked())
                    next = -1;
            } else {
                next = gModeNeighboursSingle[gGameMode.gameType][gFe->action[gGameMode.myLinkId] - 1];
            }
            if (next != -1) {
                gFe->soundCue = CUE_MODE;
                gFe->previousMode = gGameMode.gameType;
                gGameMode.gameType = next;
                mode_menu_name_update();
            }
            break;
        }
        break;
    case MODE_LEAVE:
        switch (gGameMode.gameType) {
        case GAME_TYPE_4:
#ifndef VERSION_PROTO
            done = fe_cube_wipe_update();
            break;
        case GAME_TYPE_5:
            done = wipe_update();
#else
        case GAME_TYPE_5:
            done = fe_cube_wipe_update();
#endif
            break;
        default:
            done = fe_window_wipe();
            break;
        }
        break;
    case MODE_BACK:
        done = fe_slide_out(30, 1);
        break;
    }
    gFe->unk348[0] += 18;
    scale = (sin_get(gFe->unk348[0]) >> 3) + 0x100;
    for (n = 0; n < gFe->modeCount; n++) {
        button = &gFe->modes[n];
        if (n == gGameMode.gameType)
            spr_set_scale(button->panel.sprite, scale, scale, 0);
        if (gLinkMode) {
            spr_anim_pingpong(button->text.sprite, gModeAnimSpeedsMulti[n]);
        } else {
            spr_anim_pingpong(button->text.sprite, gModeAnimSpeedsSingle[n]);
            if (gSave.noticeFlags & gModeNoticeBits[n]) {
                spr_anim_loop(gFe->modeNotices[n].sprite, 0x30);
                fe_item_draw(&gFe->modeNotices[n]);
            }
        }
        fe_item_draw2(button);
    }
    fe_item_draw2(&gFe->modeName);
    fe_bg_scroll_update();
    if (done) {
        if (gGameMode.gameType == GAME_TYPE_1 && gSave.cheatoVisit && !gLinkMode) {
            fe_goto_state(24);
        } else if (gLinkMode) {
            fe_goto_state(gModeNextStatesMulti[gGameMode.gameType]);
        } else {
            gSave.noticeFlags &= ~gModeNoticeBits[gGameMode.gameType];
            fe_goto_state(gModeNextStatesSingle[gGameMode.gameType]);
        }
        ret = 1;
    }
    return ret;
}
