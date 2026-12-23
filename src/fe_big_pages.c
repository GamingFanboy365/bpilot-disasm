/*
 * The front end's screens from the speech after a jiggy course to the character select page,
 * in the order of the ROM; the original probably had them in one file. The order matters:
 * GCC 3.4 gives the constants of a file one running number, and where that number passes from
 * ..9 to ..0 decides which of two addresses gets the first register (charsel_update of the prototype).
 */
#include "gba.h"
#include "fe_big.h"

#ifdef VERSION_PROTO
#define WIPE_SHAPE 1
#define STEP_WIPE 10
#define SPR_CONFETTI 166
#define NUMBER_PANEL 34
#define NUMBER_X 170
#define PALETTE_GROUP_PICTURE 154
#define CUE_FLY_BACK 10
#define WIN_PAGE_KIND 2
#define CUE_MODE 1
#define MODE_LEAVE 10
#define MODE_BACK 11
#define ROW_WIDTH 130
#define CUE_MAP_ENTER 4
#define CUE_MAP_CANCEL 3
#define PICTURE_FADE_OUT() (gFe->bgFade = 9)
#define CUE_PICK 1
#define CUE_CHOOSE 8
#define CUE_TAKE_BACK 9
#else
#define WIPE_SHAPE 0
#define STEP_WIPE STEP_LEAVE
#define SPR_CONFETTI 178
#define NUMBER_PANEL 35
#define NUMBER_X 180
#define PALETTE_GROUP_PICTURE 157
#define CUE_FLY_BACK 9
#define WIN_PAGE_KIND 3
#define CUE_MODE 19
#define CUE_ENTER 2
#define MODE_LEAVE STEP_LEAVE
#define MODE_BACK STEP_BACK
#define ROW_WIDTH 145
#define CUE_MAP_ENTER 3
#define CUE_MAP_CANCEL 4
#define PICTURE_FADE_OUT() fe_windows_fade_out()
#define CUE_PICK 19
#define CUE_CHOOSE 7
#define CUE_TAKE_BACK 8
#endif
#define STEP_SAVE (STEP_LEAVE - 1)

#define CHAR_FLAG(character) ((character) + 100)

#define LOAD_SPRITE(res) \
    if (spr_res_is_compressed(res) && !spr_res_is_loaded(res)) \
        spr_res_load(res)

#define FREE_SPRITE(res) \
    if (spr_res_is_compressed(res) && spr_res_is_loaded(res)) \
        spr_res_free(res)

struct WinSprite {
    s16 sprite;
    s32 speed;
};

struct FePicture {
    s32 sprite;
    s32 x;
    s32 y;
    s32 pingpong;
    s32 speed;
#ifndef VERSION_PROTO
    s32 unk14;
#endif
};

struct ClassRosette {
    s32 rosette;
    s32 flag;
};

struct CharInfo {
    u8 unk0[12];
    s32 sound;
};

struct ModeSlide {
    s32 iconFrom;
    s32 panelFrom;
    s32 delay;
};

extern const s32 gWinSequenceNextStates[4];
extern const s32 gBossWinPages[];
extern const s32 gJiggyPagesTotal[7];
extern const s32 gJiggySpeeches[];
extern const struct WinSprite gCharWinSprites[];
extern const struct FePos gWinRacerPositions[3];
extern const s32 gWinRacerLayers[3];
extern const u32 gCharWipeShapes[9];
extern const s32 gCharCheerVoices[9][2];
extern const s32 gFinalStandingsRowY[4];
extern u16 gPalBgDirty;
extern const s16 gSinTable256[256];
extern const struct FePicture gRosetteItems[ROSETTES];
extern const struct FePicture gTrophyItems[10];
extern const struct ClassRosette gClassRosettes[4];
extern const s32 gGpCupPairs[4][2];
extern const s32 gCupNameTextsBottles[4];
extern const s32 gCupNameTextsGrunty[4];
extern const s32 gCharRosettePalettes[9];
extern const s32 gCharFlyerSprites[9];
extern const s32 gFeCharToRaceChar[9];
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
extern const s32 gBattleMapNames[4];
extern const struct FePos gTrackRowPositions[4];
extern const s32 gTrackRowSlides[4][2];
extern const s8 gCharSelectNeighbours[9][4];    /* left, right, up, down */
extern const s32 gCharSelectStats[9][3];
extern const s32 gCharSelectStatRowY[3];
extern const s32 gCharSelectSlides[9][2];
extern const s32 gCharSelectNamePos[2];
extern const struct FePos gCharSelectPositions[9];
extern const s32 gCharPadFrames[9];
extern const s32 gCharSelectChosenAnims[9];
extern const s32 gCharSelectIdleAnims[9];
extern const struct FePos gCharSelectLayers[9];
extern const s32 gCharSelectSprites[9];
#ifdef VERSION_EUR
extern s8 gLanguage;
#endif

extern void cup_unlock(s32 cup, s32 class);
extern void class_unlock(s32 class);
extern void pages_award(s32 pages);
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void music_play_track(s32 track);
extern void spr_set_frame(s32 sprite, s32 frame);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 rand(s32 range);
extern s32 rand_range(s32 from, s32 to);
extern void results_order_sort(void);
extern void win_sequence_prop_update(s32 i);
extern void results_draw(s32 showPoints);
extern void results_rows_create(void);
extern void bg_realloc(void);
extern void bg_system_alloc(void);
extern void bg_system_free(void);
extern void objtile_bitmap_mode_on(void);
extern void objtile_bitmap_mode_off(void);
extern void pal_bg_load(s32 palette);
extern void res_load_to(void *dst, s32 type, s32 index, u32 *size);
extern void multi_results_leave_on_button(void);
extern void pal_bg_save(u16 *buf, s32 first, s32 count);
extern void pal_bg_restore(const u16 *buf, s32 first, s32 count);
extern void pal_bg_rotate(s32 first, s32 last, s32 step);
extern s32 audio_fx_volume_mod(s32 handle, s32 volume);
extern s32 audio_fx_pitch_mod(s32 handle, s32 pitch);
extern s32 audio_halt_fx(s32 handle);
extern void spr_anim_loop(s32 sprite, s32 speed);
extern const struct CharInfo *char_info(s32 character);
extern s32 any_battle_map_unlocked(void);
extern void mode_menu_name_update(void);
extern void battlesel_highlight_update(s32 map);
extern s32 charsel_char_allowed(s32 character, s32 player);
extern void charsel_name_update(s32 replace);
extern void charsel_cursors_place(void);
extern s32 spr_anim_once(s32 sprite, s32 speed);
extern void heap_check(void);

/* Pages for the jiggies collected; the sixth cup of them all unlocks the last page */
s32 state_43_jiggy_result_speech(void)
{
    if (gFe->step == 0) {
        if (gGameMode.feReturn == 1) {
            s32 old = gSave.jiggies[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.jiggyClass];

            gFe->newJiggies = gGameMode.jiggyPages > old;
            if (gFe->newJiggies) {
                pages_award(gJiggyPagesTotal[gGameMode.jiggyPages] - gJiggyPagesTotal[old]);
                gSave.jiggies[(gGameMode.cup * 4 + gGameMode.track) * 2 + gGameMode.jiggyClass] = gGameMode.jiggyPages;
                if (gGameMode.jiggyPages == 6 && !is_unlocked(UNLOCK_ID(0xAB))) {
                    gSave.noticeFlags |= 0x10;
                    unlock_flag_set(UNLOCK_ID(0xAB));
                }
            }
        } else {
            gFe->newJiggies = 0;
        }
    }
    if (gGameMode.feReturn == 1) {
#ifdef VERSION_PROTO
        return speech_update(gJiggySpeeches[gGameMode.jiggyPages * 2 + gGameMode.jiggyClass], 41, 2);
#else
        if (speech_update(gJiggySpeeches[gGameMode.jiggyPages * 2 + gGameMode.jiggyClass], 41, 3))
            goto done;
#endif
    } else {
        switch (gGameMode.jiggyClass) {
#ifdef VERSION_PROTO
        case 0:
            return speech_update(0x46, 41, 2);
        case 1:
            return speech_update(0x52, 41, 2);
#else
        case 0:
            if (speech_update(0x46, 41, 3))
                goto done;
            break;
        case 1:
            if (speech_update(0x52, 41, 3))
                goto done;
            break;
#endif
        }
    }
    return 0;
#ifndef VERSION_PROTO
done:
    gFe->trackWipe = 1;
    return 1;
#endif
}

s32 state_39_jiggy_speech(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        return speech_update(0x3B, 0x28, 2);
    case 1:
        return speech_update(0x48, 0x28, 2);
    }
    return 0;
}

s32 state_35_endurance_result_speech(void)
{
    if (gFe->step == 0) {
        local_place_get();
        trophy_store(9);
    }
    if (gGameMode.localPlace <= 2) {
        unlock_flag_set(0x8E);
        unlock_flag_set(0x91);
        return speech_update(gp_result_speech_get(), 1, 2);
    }
    return speech_update(0x33, 1, 2);
}

s32 state_31_endurance_speech(void)
{
    return speech_update(0x2D, 0x20, 3);
}

s32 state_30_jinjo_result_speech(void)
{
    if (gFe->step == 0) {
        local_place_get();
        trophy_store(8);
    }
    if (gGameMode.localPlace <= 2) {
        unlock_flag_set(0x8D);
        unlock_flag_set(0x92);
        return speech_update(gp_result_speech_get(), 1, 2);
    }
    return speech_update(0x3A, 1, 2);
}

s32 state_26_jinjo_speech(void)
{
    return speech_update(0x34, 0x1B, 3);
}

/* The boss after the race: a win opens the next cup, the last one the next class */
s32 state_18_gp_boss_result_speech(void)
{
#ifndef VERSION_PROTO                   /* no pages for beating a boss yet */
    if (gFe->step == 0 && gGameMode.feReturn == 1) {
        gGameMode.notes = 0;
        pages_award(gBossWinPages[gGameMode.gpClass]);
    }
#endif
    switch (gGameMode.gpClass) {
    case 0:
        switch ((u32)gGameMode.cup) {
        case 0:
            if (gGameMode.feReturn == 1) {
                cup_unlock(1, 0);
                return speech_update(0xE, 1, 2);
            }
            return speech_update(0xF, 19, 2);
        case 1:
            if (gGameMode.feReturn == 1) {
                cup_unlock(2, 0);
                return speech_update(0x10, 1, 2);
            }
            return speech_update(0x11, 19, 2);
        case 2:
            if (gGameMode.feReturn == 1) {
                cup_unlock(3, 0);
                return speech_update(0x12, 1, 2);
            }
            return speech_update(0x13, 19, 2);
        case 3:
            if (gGameMode.feReturn == 1) {
                unlock_flag_set(0x8F);
                return speech_update(0x14, 1, 2);
            }
            return speech_update(0x15, 19, 2);
        }
        break;
    case 1:
        switch ((u32)gGameMode.cup) {
        case 0:
            if (gGameMode.feReturn == 1) {
                cup_unlock(1, 1);
                return speech_update(0x25, 1, 2);
            }
            return speech_update(0x26, 19, 2);
        case 1:
            if (gGameMode.feReturn == 1) {
                cup_unlock(2, 1);
                return speech_update(0x27, 1, 2);
            }
            return speech_update(0x28, 19, 2);
        case 2:
            if (gGameMode.feReturn == 1) {
                cup_unlock(3, 1);
                return speech_update(0x29, 1, 2);
            }
            return speech_update(0x2A, 19, 2);
        case 3:
            if (gGameMode.feReturn == 1) {
                class_unlock(2);
                return speech_update(0x2B, 23, 3);
            }
            return speech_update(0x2C, 19, 2);
        }
        break;
    }
    return 0;
}

s32 state_20_gp_win_sequence(void)
{
    struct FeItem *racer, *item, *drop;
    s32 i, j, k, m, page;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        if (gGameMode.feReturn == 2) {
            gGameMode.state = gWinSequenceNextStates[fe_get_mode_class()];
            return state_18_gp_boss_result_speech();
        }
        music_play_track(26);
        switch (fe_get_mode_class()) {
        case 0:
            page = gGameMode.cup + 13;
            break;
        case 1:
            page = gGameMode.cup + 17;
            break;
        default:
            page = -1;
            break;
        }
        fe_open_page(page);
#ifndef VERSION_PROTO
        gGameMode.racers[1].character = gSave.racers[1].character;
        results_order_sort();
#endif
        for (i = 0; i < 3; i++) {
#ifndef VERSION_PROTO
            {
                struct Fe *fe = gFe;

                fe->winChars[i] = -1;
                for (j = 0; j < 8; j++) {
                    if (fe->resultPlaces[j] == i) {
                        fe->winChars[i] = gGameMode.racers[j].character;
                        break;
                    }
                }
            }
#endif
            racer = &gFe->winRacers[i];
#ifdef VERSION_PROTO
            racer->sprite = spr_create(gCharWinSprites[gSave.racers[i].character].sprite);
            spr_set_layer(racer->sprite, 30, 0);
#else
            racer->sprite = spr_create(gCharWinSprites[gFe->winChars[i]].sprite);
            spr_set_layer(racer->sprite, gWinRacerLayers[i], 0);
#endif
            spr_set_frame(racer->sprite, rand(0x1000));
            racer->x = -1;
            racer->y = gWinRacerPositions[i].y << 8;
            racer->flags = 0;
            racer->slideFrom = 0;
            racer->slideDelay = 0;
        }
        for (k = 0; k < 35; k++) {
            item = &gFe->confetti[k];
            switch (rand(8)) {
            case 0:
                item->sprite = spr_create(SPR_CONFETTI);
                break;
            case 1:
            case 2:
                item->sprite = spr_create(SPR_CONFETTI + 1);
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
                item->sprite = spr_create(SPR_CONFETTI + 2);
                break;
            }
#ifdef VERSION_PROTO
            spr_set_layer(item->sprite, 25, 0);
#else
            spr_set_layer(item->sprite, 21, 0);
#endif
            spr_set_frame(item->sprite, rand(4));
            item->flags = 0;
            if (k & 1)
                item->flags = 1;
            item->x = rand(240 << 8);
            item->y = rand(160 << 8);
            item->slideFrom = 0;
            item->slideDelay = 0;
            gFe->confettiSpeeds[k].x = rand_range(-128, 128);
            gFe->confettiSpeeds[k].y = rand_range(32, 256);
            gFe->confettiAnimSpeeds[k] = rand_range(8, 32);
        }
        gFe->winTimer = 0;
#ifndef VERSION_PROTO
        for (i = 0; i < 3; i++)
            gFe->cheerWait[i] = rand(120) + 300;
#endif
        wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in()) {
            snd_play(233, 0xC0, 0x10000);
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
        case 7:
            wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 0);
            gFe->step = STEP_WIPE;
            break;
        }
        break;
    case STEP_WIPE:
        if (wipe_update()) {
            fe_goto_state(22);
            done = 1;
        }
        break;
    }
    fe_bg_scroll_update();
    if (done)
        return 1;
    gFe->winTimer++;
#ifdef VERSION_PROTO
    win_sequence_prop_update(2);
    win_sequence_prop_update(0);
    win_sequence_prop_update(1);
#else
    for (i = 0; i < 3; i++) {
        if (gFe->cheerWait[i] == 0) {
            snd_play(gCharCheerVoices[gFe->winChars[i]][rand(2)], 0xC0, 0x10000);
            gFe->cheerWait[i] = rand(120) + 120;
        } else {
            gFe->cheerWait[i]--;
        }
    }
#endif
    for (m = 0; m < 35; m++) {
        drop = &gFe->confetti[m];
        drop->x += gFe->confettiSpeeds[m].x;
        drop->y += gFe->confettiSpeeds[m].y;
        drop->x = wrap_range(drop->x, 0, 240 << 8);
        drop->y = wrap_range(drop->y, 0, 160 << 8);
        if (gFe->winTimer > 30 && gFe->scroll[0].x < 480 << 8)
            drop->x -= 0x100;
        spr_anim_pingpong(drop->sprite, gFe->confettiAnimSpeeds[m]);
        spr_set_pos(drop->sprite, drop->x, drop->y, drop->flags | 0x80);
    }
#ifndef VERSION_PROTO
    win_sequence_prop_update(2);
    win_sequence_prop_update(1);
    win_sequence_prop_update(0);
#endif
    return 0;
}

s32 state_16_gp_result_speech(void)
{
    if (gGameMode.localPlace <= 2)
        return speech_update(gp_result_speech_get(), 0x11, 3);
    switch (gGameMode.gpClass) {
    case 0:
        return speech_update(9, 1, 2);
    case 1:
        return speech_update(0x20, 1, 2);
    }
    return 0;
}

s32 state_13_gp_cup_speech(void)
{
    s32 speech;

    switch (gGameMode.gpClass) {
    case 0:
        speech = gGameMode.cup + 1;
        break;
    case 1:
        speech = gGameMode.cup + 0x18;
        break;
    default:
        speech = -1;
        break;
    }
    return speech_update(speech, 14, 3);
}

s32 state_11_gp_intro_speech(void)
{
    switch (gGameMode.gpClass) {
    case 0:
        return speech_update(0, 12, 2);
    case 1:
        return speech_update(0x17, 12, 2);
    }
    return 0;
}

s32 state_59_multi_results(void)
{
    struct FeButton *button;
    struct FeItem *icon;
    s32 place;
    s32 i;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(11);
        wipe_start_full(WIPE_SHAPE, 1);
        place = gGameMode.racers[gGameMode.myLinkId].place;
        gFe->mapPicture = spr_create(13);
        spr_set_layer(gFe->mapPicture, 25, 0);
        spr_set_frame(gFe->mapPicture, place << 8);
        gGameMode.feReturn = 0;
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update()) {
            fe_slide_setup(20, 8, 5);
            gFe->step = 7;
        }
        break;
    case 7:
        for (i = 0; gGameMode.racers[i].place != gFe->resultPlace; i++)
            ;
        button = &gFe->placeName;
        button->text.sprite = text_sprite_create_line(21, gFe->resultPlace, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 142;
        button->text.flags = 0;
        button->text.slideFrom = 4;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(32));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = 70;
        button->panel.y = button->text.y + 8;
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        icon = &gFe->placeIcon;
        icon->sprite = spr_create(char_icon_sprite_get(gGameMode.racers[i].character));
        spr_set_layer(icon->sprite, 25, 1);
        icon->x = 114;
        icon->y = 150;
        icon->flags = 0;
        icon->slideFrom = 1;
        icon->slideDelay = 0;

        button = &gFe->placeNumber;
        button->text.sprite = text_sprite_create_line(289, i, 1);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.y = 142;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(SPRITE_ID(NUMBER_PANEL));
        spr_set_layer(button->panel.sprite, 25, 1);
        button->panel.x = NUMBER_X;
        button->panel.y = button->text.y + 8;
        button->panel.flags = 0;
        button->panel.slideFrom = 3;
        button->panel.slideDelay = 0;
        button->text.x = button->panel.x - (gTextWidth >> 1);

        gFe->resultPlace = wrap_range(gFe->resultPlace + 1, 0, gGameMode.playerCount - 1);
        gFe->step = 4;
        break;
    case 4:
        if (fe_slide_in()) {
            gFe->resultWait = 90;
            gFe->step = 5;
        }
        multi_results_leave_on_button();
        break;
    case 5:
        if (gFe->resultWait == 0)
            gFe->step = 6;
        else
            gFe->resultWait--;
        multi_results_leave_on_button();
        break;
    case 6:
        if (fe_slide_out(20, 2))
            gFe->step = 7;
        multi_results_leave_on_button();
        break;
    case STEP_LEAVE:
        if (fe_cube_wipe_update()) {
            fe_goto_state(51);
            done = 1;
        }
        break;
    }
    spr_set_pos(gFe->mapPicture, 168, 34, 0);
    if (done)
        return 1;
    fe_item_draw2(&gFe->placeName);
    fe_item_draw(&gFe->placeIcon);
    fe_item_draw2(&gFe->placeNumber);
    return 0;
}

/* The character flies past behind the picture and comes back in front of it */
static inline void rosette_page_draw(void)
{
    struct FeItem *item;
    s32 wave;
    u16 scale;
    u32 step;

    if (!gFe->paletteWait) {
        gFe->paletteWait = 3;
        pal_bg_rotate(17, 31, -1);
    } else {
        gFe->paletteWait--;
    }
    gFe->pulse += 6;
    wave = gSinTable256[gFe->pulse >> 1];
    scale = wave + 0x80;
    item = &gFe->rosettePicture;
    if (gFe->rosetteShown) {
        if (gRosetteItems[gFe->rosette].pingpong)
            spr_anim_pingpong(item->sprite, gRosetteItems[gFe->rosette].speed);
        else
            spr_anim_loop(item->sprite, gRosetteItems[gFe->rosette].speed);
    } else {
        if (gTrophyItems[gFe->rosette].pingpong)
            spr_anim_pingpong(item->sprite, gTrophyItems[gFe->rosette].speed);
        else
            spr_anim_loop(item->sprite, gTrophyItems[gFe->rosette].speed);
    }
    spr_set_scale(item->sprite, scale, scale, 0);
    fe_item_draw(item);
    fe_item_draw2(&gFe->rosetteText);
    step = gFe->flyerStep;
    switch (step) {
    case 0:
        gFe->flyer.x += 2;
        if (gFe->flyer.x > 260) {
            gFe->flyerWait = 60;
            gFe->flyerStep = step + 1;
        } else if (++gFe->flyerWait == 60) {
            gFe->soundCue = CUE_FLY_BACK;
        }
        if (gFe->flyer.x < 120) {
            gFe->flyerVolume++;
        } else {
            if ((gFe->flyerVolume > 0) & (gFrameCounter & 1))
                gFe->flyerVolume--;
            gFe->flyerPitch -= 0x100;
        }
        break;
    case 1:
        if (gFe->flyerWait == 0) {
            gFe->flyerVolume = 1;
            gFe->flyerPitch = 0x14000;
            gFe->flyer.flags &= ~1;
            spr_set_scale(gFe->flyer.sprite, 0x100, 0x100, 0);
            spr_set_layer(gFe->flyer.sprite, 25, 0);
            gFe->flyer.y = 120;
            gFe->flyerStep++;
        } else {
            gFe->flyerWait--;
            if (gFe->flyerVolume > 0)
                gFe->flyerVolume--;
        }
        break;
    case 2:
        gFe->flyer.x -= 3;
        if (gFe->flyer.x < -30) {
            gFe->flyerWait = 60;
            gFe->flyerStep = 3;
        } else if (++gFe->flyerWait == 30) {
            gFe->soundCue = CUE_FLY_BACK;
        }
        if (gFe->flyer.x > 120) {
            if (gFe->flyerVolume < 250)
                gFe->flyerVolume += 3;
        } else {
            if (gFe->flyerVolume > 1)
                gFe->flyerVolume -= 2;
            gFe->flyerPitch -= 0x100;
        }
        break;
    case 3:
        if (gFe->flyerWait == 0) {
            gFe->flyerVolume = 1;
            gFe->flyerPitch = 0x14000;
            gFe->flyer.flags |= 1;
            spr_set_scale(gFe->flyer.sprite, 0x80, 0x80, 0);
            gFe->flyer.y = 50;
            spr_set_layer(gFe->flyer.sprite, 25, 1);
            gFe->flyerStep = 0;
        } else {
            gFe->flyerWait--;
            if (gFe->flyerVolume > 0)
                gFe->flyerVolume--;
        }
        break;
    }
    audio_fx_volume_mod(gFe->flyerSound, gFe->flyerVolume);
    audio_fx_pitch_mod(gFe->flyerSound, gFe->flyerPitch);
    spr_anim_pingpong(gFe->flyer.sprite, 0x20);
    fe_item_draw(&gFe->flyer);
}

/* rosette: -1 for the trophy of the cup just flown */
s32 rosette_page_update(s32 nextState, s32 rosette)
{
    struct FeItem *item;
    struct FeButton *button;
    s32 done = 0;

    switch (gFe->step) {
    case 0: {
        s32 text, row;

        fe_open_page(10);
        gFe->rosetteShown = 0;
        row = gCharRosettePalettes[gGameMode.chosenChars[gGameMode.myLinkId]] * 16;
        pal_bg_save(gFe->rosetteColours, row, 16);
        pal_bg_restore(gFe->rosetteColours, 0, 16);
        pal_bg_save(gFe->rosetteColours, row + 16, 16);
        pal_bg_restore(gFe->rosetteColours, 16, 16);
        fe_title_bar_create(0x90, 0, 0, 10);
        if (rosette == -1) {
            switch (gSave.gpClass) {
            case 0:
            case 1:
                trophy_store(gGpCupPairs[gGameMode.cup][gGameMode.gpClass]);
                break;
            case 2:
                trophy_store(9);
                break;
            case 3:
                trophy_store(8);
                break;
            }
            switch (fe_get_mode_class()) {
            default:
                gFe->rosette = -1;
                text = 0;
                break;
            case 3:
                gFe->rosette = 8;
                text = 0x3A;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            case 0:
            case 1:
                gFe->rosette = gGpCupPairs[gGameMode.cup][gGameMode.gpClass];
                if (fe_get_mode_class() == 1)
                    text = gCupNameTextsGrunty[gGameMode.cup];
                else
                    text = gCupNameTextsBottles[gGameMode.cup];
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            case 2:
                gFe->rosette = 9;
                text = 0x39;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            }
            if (!is_unlocked(gFe->rosette + 0x85)) {
                gSave.noticeFlags |= 0x20;
                unlock_flag_set(gFe->rosette + 0x85);
            }
            item = &gFe->rosettePicture;
            if (spr_res_is_compressed(gTrophyItems[gFe->rosette].sprite)
                && !spr_res_is_loaded(gTrophyItems[gFe->rosette].sprite))
                spr_res_load(gTrophyItems[gFe->rosette].sprite);
            item->sprite = spr_create(gTrophyItems[gFe->rosette].sprite);
            spr_set_layer(item->sprite, 30, 0);
            item->x = 120;
            item->y = 80;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            spr_set_palette(item->sprite, (u16)gGameMode.trophy);
        } else {
            gFe->rosetteShown = 1;
            item = &gFe->rosettePicture;
            if (spr_res_is_compressed(gRosetteItems[rosette].sprite) && !spr_res_is_loaded(gRosetteItems[rosette].sprite))
                spr_res_load(gRosetteItems[rosette].sprite);
            item->sprite = spr_create(gRosetteItems[rosette].sprite);
            spr_set_layer(item->sprite, 30, 0);
            item->x = 120;
            item->y = 80;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            if (!is_unlocked(rosette + 0x8F)) {
                gSave.noticeFlags |= 0x20;
                unlock_flag_set(rosette + 0x8F);
            }
            switch (rosette) {
            case 6:
                text = 0x2D;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            case 7:
                text = 0x91;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            case 8:
                text = 0x92;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            case 4:
                text = 0x2C;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            case 5:
                text = 0x12B;
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
                break;
            default:
                text = 0;
                break;
            }
        }
        button = &gFe->rosetteText;
        button->text.sprite = text_sprite_create(text, 0x1002);
        spr_set_layer(button->text.sprite, 25, 1);
        button->text.x = 120 - (gTextWidth >> 1);
        button->text.y = 137;
        button->text.flags = 0;
        button->text.slideFrom = 0;
        button->text.slideDelay = 0;
        button->panel.sprite = spr_create(panel_sprite_by_width(gTextWidth));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = 120;
        button->panel.y = 148;
        button->panel.flags = 0;
        button->panel.slideFrom = 0;
        button->panel.slideDelay = 0;

        {
        struct FeItem *flyer = &gFe->flyer;
        flyer->sprite = spr_create(gCharFlyerSprites[gGameMode.chosenChars[gGameMode.myLinkId]]);
        spr_set_layer(flyer->sprite, 30, 1);
        flyer->x = -20;
        flyer->y = 50;
        flyer->flags = 1;
        flyer->slideFrom = 0;
        flyer->slideDelay = 0;
        spr_set_scale(flyer->sprite, 0x80, 0x80, 0);
        {
#ifdef VERSION_PROTO
            s32 sound = 0xFD;
#else
            s32 sound = char_info(gFeCharToRaceChar[gGameMode.chosenChars[gGameMode.myLinkId]])->sound;
#endif

            gFe->flyerVolume = 1;
            gFe->flyerPitch = 0x14000;
            gFe->flyerSound = snd_play(sound, gFe->flyerVolume, gFe->flyerPitch);
        }
        }
        gFe->flyerStep = 0;
        gFe->unk1DEC = 0;
        gFe->paletteWait = 0;
        gFe->step = 3;
        break;
    }
    case 3:
        switch (fe_get_mode_class()) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (wipe_update())
                gFe->step = 5;
            break;
        }
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
        case 7: {
            s32 fresh;

            if (!gFe->rosetteShown && gGameMode.gameType == GAME_TYPE_1) {
                u32 class = fe_get_mode_class();

                fresh = 0;
                if (!is_unlocked(gClassRosettes[class].flag))
                    fresh = 1;
                gFe->rosette = gClassRosettes[class].rosette;
                if (class <= 1)
                    fresh &= gGameMode.cup == CUP_3;
            } else {
                fresh = 0;
            }
            if (fresh) {
                s32 res;

                item = &gFe->rosettePicture;
                spr_free(item->sprite);
                res = gRosetteItems[gFe->rosette].sprite;
                if (spr_res_is_compressed(res) && !spr_res_is_loaded(res))
                    spr_res_load(res);
                item->sprite = spr_create(res);
                spr_set_layer(item->sprite, 25, 0);
                if (!is_unlocked(gFe->rosette + 0x8F)) {
                    gSave.noticeFlags |= 0x20;
                    unlock_flag_set(gFe->rosette + 0x8F);
                }
                gFe->rosetteShown = 1;
            } else if (gGameMode.gameType == GAME_TYPE_2) {
                gFe->step = STEP_SAVE;
            } else {
                gFe->step = STEP_LEAVE;
            }
            break;
        }
        }
        break;
    case STEP_SAVE:
        if (autosave_screen_update())
            gFe->step = STEP_LEAVE;
        break;
    case STEP_LEAVE:
        done = fe_cube_wipe_update();
        break;
    case STEP_BACK:
        done = fe_cube_wipe_update();
        break;
    }
    if (done) {
        audio_halt_fx(gFe->flyerSound);
        fe_goto_state(nextState);
        return 1;
    }
    rosette_page_draw();
    return 0;
}

s32 state_58_timetrial_rosette(void)
{
    if (is_unlocked(0x7A))
        return rosette_page_update(1, 8);
    switch (gGameMode.timeTrialClass) {
    case 0:
        return rosette_page_update(1, 6);
    case 1:
        return rosette_page_update(1, 7);
    }
    return 0;
}

s32 state_45_jiggy_rosette(void)
{
    switch (gGameMode.jiggyClass) {
    case 0:
        return rosette_page_update(1, 4);
    case 1:
        return rosette_page_update(1, 5);
    }
    return 0;
}

s32 state_22_gp_rosette(void)
{
    switch (gGameMode.gpClass) {
    case 0:
    case 1:
        return rosette_page_update(gWinSequenceNextStates[fe_get_mode_class()], -1);
    case 2:
    case 3:
        return rosette_page_update(gWinSequenceNextStates[fe_get_mode_class()], -1);
    }
    return 0;
}

s32 win_page_update(s32 page, s32 nextState, s32 a2, s32 a3)
{
    s32 i;
#ifdef VERSION_PROTO
    s32 done = 0;
#else
    s32 done;
    s32 leave = 0;
#endif

    switch (gFe->step) {
    case 0:
        switch (fe_get_mode_class()) {
        case 2:
#ifdef VERSION_PROTO
            bg_system_alloc();
#else
            bg_realloc();
#endif
            objtile_bitmap_mode_on();
            pal_bg_load(PALETTE_GROUP_PICTURE);
            pal_bg_set_brightness(0x100, 0);
            gPalBgDirty = -1;
            res_load_to((void *)0x06000000, 10, 0, 0);
            REG16(0x04000000) = 0x7444;
            REG16(0x04000020) = 0x100;
            REG16(0x04000022) = 0;
            REG16(0x04000024) = 0;
            REG16(0x04000026) = 0x100;
            REG16(0x04000018) = 0;
            REG16(0x0400001A) = 0;
            REG32(0x04000028) = 0;
            REG32(0x0400002C) = 0;
            REG32(0x0400000C) |= 1;
            results_rows_create();
            for (i = 0; i < gGameMode.racerCount; i++) {
                struct FeResultRow *row = &gFe->resultRows[i];
                struct FeButton *points = &gFe->resultPoints[i];
                struct FeItem *player = &gFe->resultPlayers[i];

                row->name.x -= 48;
                row->panel.x -= 48;
                row->icon.x -= 48;
                row->name.y -= 12;
                row->panel.y -= 12;
                row->icon.y -= 12;
                points->text.x -= 48;
                points->panel.x -= 48;
                points->text.y -= 12;
                points->panel.y -= 12;
                player->x -= 48;
                player->y -= 12;
            }
            break;
        case 3:
            fe_open_page(page);
            fe_title_bar_create(320, 2, 2, 10);
            results_rows_create();
            break;
        default:
            fe_open_page(page);
            break;
        }
        switch (a2) {
        case 2:
            gFe->step = 2;
            break;
        case 3:
            wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 1);
            gFe->step = 1;
            break;
        }
        break;
    case 1:
        fe_slide_setup(120, 8, 8);
        if (wipe_update())
            gFe->step = 3;
        break;
    case 2:
        if (counter_anim_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
        case 7:
            gFe->step = 6;
            break;
        }
        break;
    case 6:
        if (fe_slide_out(120, 1)) {
            if (a3 == 3)
                wipe_start_full(gCharWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]], 0);
            gFe->step = STEP_LEAVE;
        }
        break;
    case STEP_LEAVE:
#ifndef VERSION_PROTO
        done = 0;
#endif
        switch (a3) {
        case 2:
            done = fe_cube_wipe_update();
            break;
        case 3:
            done = wipe_update();
            break;
        }
        if (done) {
            if (fe_get_mode_class() == 2) {
                bg_system_free();
                objtile_bitmap_mode_off();
            }
            fe_goto_state(nextState);
#ifndef VERSION_PROTO
            leave = 1;
#endif
        }
        break;
    }
#ifdef VERSION_PROTO
    switch (gGameMode.gameType) {
    case 2:
    case 3:
        fe_bg_scroll_update();
        break;
    }
    if (done)
        return 1;
#else
    if (leave)
        return 1;
#endif
    switch (fe_get_mode_class()) {
    case 2:
    case 3:
        results_draw(1);
        break;
    }
    return 0;
}

s32 state_57_timetrial_win_page(void)
{
    if (is_unlocked(0x7A))
        return win_page_update(0x1B, 0x3A, 2, 3);
    switch (fe_get_mode_class()) {
    case 0:
        return win_page_update(0x19, 0x3A, 2, 3);
    case 1:
        return win_page_update(0x1A, 0x3A, 2, 3);
    }
    return 0;
}

s32 state_44_jiggy_win_page(void)
{
    switch (fe_get_mode_class()) {
    case 0:
        return win_page_update(0x17, 0x2D, WIN_PAGE_KIND, 3);
    case 1:
        return win_page_update(0x18, 0x2D, WIN_PAGE_KIND, 3);
    }
    return 0;
}

s32 state_21_gp_win_page(void)
{
    switch (fe_get_mode_class()) {
    case 2:
        return win_page_update(0x1C, 0x16, 3, 3);
    case 3:
        return win_page_update(0x1D, 0x16, 3, 3);
    }
    return 0;
}

s32 state_36_final_standings(void)
{
    s32 order[4];
    s32 used[4];
    s32 i;
    s32 j, n;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        fe_open_page(0x15);
        fe_title_bar_create(311, 0, 0, 0);
        wipe_start_full(WIPE_SHAPE, 1);
        for (j = 0; j < gGameMode.playerCount; j++)
            used[j] = 0;
        for (n = 0; n < gGameMode.playerCount; n++) {
            s32 best = -1;
            s32 points = -1;
            s32 k;

            for (k = 0; k < gGameMode.playerCount; k++) {
                if (!used[k] && gGameMode.points[k] > points) {
                    best = k;
                    points = gGameMode.points[k];
                }
            }
            used[best] = 1;
            order[n] = best;
        }
        for (n = 0; n < gGameMode.playerCount; n++) {
            struct FeResultRow *row = &gFe->finalRows[n];

            if (order[n] == gGameMode.myLinkId) {
                gFe->battleMapList.myRow[0] = n;
                row->name.sprite = text_sprite_create_line(289, order[n], 0x1001);
            } else {
                row->name.sprite = text_sprite_create_line(289, order[n], 1);
            }
            spr_set_layer(row->name.sprite, 25, 1);
            row->name.y = gFinalStandingsRowY[n] - 8;
            row->name.flags = 0;
            row->name.slideFrom = 0;
            row->name.slideDelay = 0;
            row->panel.sprite = spr_create(SPRITE_ID(34));
            spr_set_layer(row->panel.sprite, 25, 1);
            row->panel.x = 185;
            row->panel.y = row->name.y + 8;
            row->panel.flags = 0;
            row->panel.slideFrom = 0;
            row->panel.slideDelay = 0;
            row->name.x = row->panel.x - (gTextWidth >> 1);
            row->icon.sprite = spr_create(char_icon_sprite_get(gGameMode.racers[order[n]].character));
            spr_set_layer(row->icon.sprite, 25, 1);
            row->icon.x = 230;
            row->icon.y = row->panel.y;
            row->icon.flags = 0;
            row->icon.slideFrom = 0;
            row->icon.slideDelay = 0;
        }
        gGameMode.feReturn = 0;
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
        case 7:
            gFe->step = STEP_LEAVE;
            break;
        }
        break;
    case STEP_LEAVE:
        if (fe_cube_wipe_update()) {
            fe_goto_state(1);
            done = 1;
        }
        break;
    }
    if (done)
        return 1;
    text_sprite_wave_on(gFe->finalRows[gFe->battleMapList.myRow[0]].name.sprite);
    for (i = 0; i < gGameMode.playerCount; i++)
        fe_item_draw3(&gFe->finalRows[i]);
    return 0;
}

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
    gFe->pulse += 18;
    scale = (sin_get(gFe->pulse) >> 3) + 0x100;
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
        return fe_cube_wipe_update();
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

s32 state_69_dogfight_map(void)
{
    struct FeButton *button;
    s32 i, previous;
    s32 ret, done;

    done = 0;
    ret = 0;
    switch (gFe->step) {
    case 0:
        fe_open_page(3);
        fe_title_bar_create(9, 4, 3, 0);
        fe_slide_setup(35, 8, 8);
        gFe->battleMapList.count = 0;
        if (is_unlocked(UNLOCK_ID(0xA5))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 0;
            gFe->battleMapList.count++;
        }
        if (is_unlocked(UNLOCK_ID(0xA6))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 1;
            gFe->battleMapList.count++;
        }
        if (is_unlocked(UNLOCK_ID(0xA7))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 2;
            gFe->battleMapList.count++;
        }
        if (is_unlocked(UNLOCK_ID(0xA8))) {
            gFe->battleMapList.ids[gFe->battleMapList.count] = 3;
            gFe->battleMapList.count++;
        }
        {
            struct FeButton *title = &gFe->trackTitle;

            title->text.sprite = text_sprite_create(49, 2);
            spr_set_layer(title->text.sprite, 22, 1);
            title->text.x = 120 - (gTextWidth >> 1);
            title->text.y = 31;
            title->text.flags = 0;
            title->text.slideFrom = 1;
            title->text.slideDelay = 13;
            if (spr_res_is_compressed(SPRITE_ID(45)) && !spr_res_is_loaded(SPRITE_ID(45)))
                spr_res_load(SPRITE_ID(45));
            spr_res_set_shared(SPRITE_ID(45));
            title->panel.sprite = spr_create(SPRITE_ID(31));
            spr_set_layer(title->panel.sprite, 30, 1);
            title->panel.x = 120;
            title->panel.y = 42;
            title->panel.flags = 0;
            title->panel.slideFrom = 1;
            title->panel.slideDelay = 13;
            spr_set_palette(title->panel.sprite, 36);
        }
        for (i = 0; i < gFe->battleMapList.count; i++) {
            button = &gFe->battleMaps[i];
            if (gGameMode.track == i)
                button->text.sprite = text_sprite_create(gBattleMapNames[gFe->battleMapList.ids[i]], 0x1001);
            else
                button->text.sprite = text_sprite_create(gBattleMapNames[gFe->battleMapList.ids[i]], 1);
            spr_set_layer(button->text.sprite, 22, 1);
            button->text.x = 120 - (gTextWidth >> 1);
            button->text.y = gTrackRowPositions[i].y - 8;
            button->text.flags = 0;
            button->text.slideFrom = gTrackRowSlides[i][0];
            button->text.slideDelay = gTrackRowSlides[i][1];
            button->panel.sprite = spr_create(panel_sprite_by_width_2(ROW_WIDTH));
            spr_set_layer(button->panel.sprite, 30, 1);
            button->panel.x = gTrackRowPositions[i].x + (ROW_WIDTH + 16) / 2;
            button->panel.y = gTrackRowPositions[i].y;
            button->panel.flags = 0;
            button->panel.slideFrom = gTrackRowSlides[i][0];
            button->panel.slideDelay = gTrackRowSlides[i][1];
        }
        if (gGameMode.feReturn == 3) {
            gGameMode.feReturn = 0;
            wipe_start_full(WIPE_SHAPE, 1);
            gFe->slideTimer = 0;
            gFe->step = 1;
        } else {
            gFe->step = 2;
        }
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gFe->step = 2;
        break;
    case 2:
        if (counter_anim_update())
            gFe->step = 3;
        break;
    case 3:
        if (gFe->slideTimer == 0)
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 1:
            gFe->soundCue = 1;
            previous = gGameMode.track;
            if (previous == 0)
                gGameMode.track = gFe->battleMapList.count - 1;
            else
                gGameMode.track = previous - 1;
            battlesel_highlight_update(previous);
            break;
        case 2:
            gFe->soundCue = 1;
            previous = gGameMode.track;
            if (gGameMode.track == gFe->battleMapList.count - 1)
                gGameMode.track = 0;
            else
                gGameMode.track = previous + 1;
            battlesel_highlight_update(previous);
            break;
        case 5:
        case 6:
            gFe->soundCue = CUE_MAP_ENTER;
            wipe_start_full(WIPE_SHAPE, 0);
            gFe->step = STEP_LEAVE;
            break;
        case 7:
            gFe->soundCue = CUE_MAP_CANCEL;
            if (gGameMode.gameType == 2)
                PICTURE_FADE_OUT();
            for (i = 0; i < gFe->battleMapList.count; i++) {
                button = &gFe->battleMaps[i];
                button->text.slideFrom = 4;
                button->panel.slideFrom = 3;
            }
            gFe->trackTitle.text.slideFrom = 2;
            gFe->trackTitle.text.slideDelay = 15;
            gFe->trackTitle.panel.slideFrom = 2;
            gFe->trackTitle.panel.slideDelay = 15;
            gFe->step = STEP_BACK;
            break;
        case 8:
            if (gGameMode.gameType == 2)
                PICTURE_FADE_OUT();
            gFe->step = STEP_ASK_RETURN;
            break;
        }
        break;
    case STEP_LEAVE:
        done = fe_leave_wipe_update(3);
        break;
    case STEP_BACK:
        done = fe_slide_out(35, 1);
        break;
    case STEP_ASK_RETURN:
        done = fe_slide_out(20, 1);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        fe_goto_state(70);
        ret = 1;
    } else {
        fe_item_draw2(&gFe->trackTitle);
        for (i = 0; i < gFe->battleMapList.count; i++) {
            button = &gFe->battleMaps[i];
            if (gGameMode.track == i) {
                text_sprite_wave_on(button->text.sprite);
                spr_set_palette(button->panel.sprite, 36);
            } else {
                spr_set_palette(button->panel.sprite, 33);
            }
            fe_item_draw2(button);
        }
    }
    return ret;
}

s32 charsel_update(s32 nextState, s32 leaveKind)
{
    s32 left, done;

    done = 0;
    left = 0;
    switch (gFe->step) {
    case 0: {
        struct FeButton *button;
        struct FeItem *item;
        s32 i, player, row, icon;
#ifdef VERSION_EUR
        s32 sprite;
#endif

        fe_open_page(3);
        switch ((u32)gGameMode.state) {
#ifndef VERSION_PROTO
        case 3:
        case 9:
        case 68:
            fe_bg_request(3, 3);
            break;
#endif
        case 37:
            fe_bg_request(0, 1);
            break;
        case 46:
#ifdef VERSION_PROTO
        case 68:
#endif
            fe_bg_request(3, 0);
            break;
        }
        fe_title_bar_create(3, 2, 2, 10);
        for (i = 0; i < 9; i++) {
            s32 sprite;

            button = &gFe->charIcons[i];
            if (is_unlocked(CHAR_FLAG(i)))
                sprite = gCharSelectSprites[i];
            else
                sprite = SPRITE_ID(82);
            LOAD_SPRITE(sprite);
            button->text.sprite = spr_create(sprite);
            spr_set_layer(button->text.sprite, gCharSelectLayers[i].x, 1);
            spr_set_anim(button->text.sprite, gCharSelectIdleAnims[i], rand(0x1000));
            button->text.x = gCharSelectPositions[i].x;
            button->text.y = gCharSelectPositions[i].y;
            button->text.flags = 0;
            button->text.slideFrom = gCharSelectSlides[i][0];
            button->text.slideDelay = gCharSelectSlides[i][1];
            LOAD_SPRITE(SPRITE_ID(98));
            button->panel.sprite = spr_create(SPRITE_ID(98));
            spr_set_layer(button->panel.sprite, gCharSelectLayers[i].y, 1);
            button->panel.x = gCharSelectPositions[i].x;
            button->panel.y = gCharSelectPositions[i].y;
            button->panel.flags = 0;
            button->panel.slideFrom = gCharSelectSlides[i][0];
            button->panel.slideDelay = gCharSelectSlides[i][1];
            spr_set_frame(button->panel.sprite, gCharPadFrames[i] << 8);
        }
        button = (struct FeButton *)&gFe->charName;
        button->text.y = gCharSelectNamePos[1] - 8;
        button->text.flags = 0;
        button->text.slideFrom = 3;
        button->text.slideDelay = 0;
        LOAD_SPRITE(SPRITE_ID(36));
#ifdef VERSION_PROTO
        spr_res_set_shared(SPRITE_ID(36));
#endif
        button->panel.sprite = spr_create(SPRITE_ID(36));
        spr_set_layer(button->panel.sprite, 30, 1);
        button->panel.x = gCharSelectNamePos[0];
        button->panel.y = gCharSelectNamePos[1];
        button->panel.flags = 0;
        button->panel.slideFrom = 4;
        button->panel.slideDelay = 0;
        for (player = 0; player < gGameMode.playerCount; player++) {
            struct FeItem *item;
            gFe->charStates[player] = 0;
            item = &gFe->charCursors[player];
            if (gLinkMode) {
#ifdef VERSION_EUR
                switch (gLanguage) {
                case 0:
                    sprite = 85;
                    break;
                case 1:
                case 3:
                    sprite = 88;
                    break;
                case 2:
                    sprite = 86;
                    break;
                case 4:
                    sprite = 87;
                    break;
                default:
                    sprite = -1;
                    break;
                }
#else
                s32 sprite = SPRITE_ID(85);
#endif
                LOAD_SPRITE(sprite);
                spr_res_set_shared(sprite);
                item->sprite = spr_create(sprite);
                spr_set_frame(item->sprite, player << 8);
            } else {
                LOAD_SPRITE(SPRITE_ID(84));
                item->sprite = spr_create(SPRITE_ID(84));
            }
            item->flags = 0;
        }
        item = &gFe->charStatPanel;
        LOAD_SPRITE(SPRITE_ID(100));
        item->sprite = spr_create(SPRITE_ID(100));
        spr_set_layer(item->sprite, 30, 1);
        item->x = 232;
        item->y = 160;
        item->flags = 0;
        item->slideFrom = 1;
        item->slideDelay = 0;
        LOAD_SPRITE(SPRITE_ID(101));
        for (row = 0; row < 3; row++) {
            for (icon = 0; icon < 3; icon++) {
                item = &gFe->charStats[row][icon];

                item->sprite = spr_create(SPRITE_ID(101));
                spr_set_layer(item->sprite, 25, 1);
                spr_set_anim(item->sprite, row, 0x100);
                item->x = -1;
                item->y = -1;
                item->flags = 0;
                item->slideFrom = 1;
                item->slideDelay = 0;
            }
        }
        charsel_name_update(0);
        charsel_cursors_place();
        gFe->step = 3;
        break;
    }
    case 3:
        if (counter_anim_update())
            gFe->step = 5;
        break;
    case 5: {
        s32 ready = 1;
        s32 moved = 0;
        s32 i;

        for (i = 0; i < gGameMode.playerCount; i++) {
            switch (gFe->charStates[i]) {
            case 0: {
                s32 character;

                ready = 0;
                gFe->charChanged[i] = 0;
                character = gGameMode.chosenChars[i];
                switch (gFe->action[i]) {
                case 3:
                    gFe->charChanged[i] = 1;
                    do {
                        character = gCharSelectNeighbours[character][0];
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                case 4:
                    gFe->charChanged[i] = 1;
                    do {
                        character = gCharSelectNeighbours[character][1];
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                case 1: {
                    s32 tries = 0;

                    do {
                        if (++tries > 2) {
#ifndef VERSION_PROTO
                            gFe->soundCue = 25;
#endif
                            gFe->charChanged[i] = 0;
                            character = gGameMode.chosenChars[i];
                        } else {
                            gFe->charChanged[i] = 1;
                            character = gCharSelectNeighbours[character][2];
                        }
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                }
                case 2: {
                    s32 tries = 0;

                    do {
                        if (++tries > 2) {
#ifndef VERSION_PROTO
                            gFe->soundCue = 25;
#endif
                            gFe->charChanged[i] = 0;
                            character = gGameMode.chosenChars[i];
                        } else {
                            gFe->charChanged[i] = 1;
                            character = gCharSelectNeighbours[character][3];
                        }
                    } while (!is_unlocked(CHAR_FLAG(character)) || !charsel_char_allowed(character, i));
                    break;
                }
                case 5:
                case 6:
                    if (gGameMode.myLinkId == i)
                        gFe->soundCue = CUE_CHOOSE;
                    spr_set_anim(gFe->charIcons[gGameMode.chosenChars[i]].text.sprite,
                        gCharSelectChosenAnims[gGameMode.chosenChars[i]], 0);
                    gFe->charStates[i] = 1;
                    break;
                case 7:
                    if (i == 0) {
#ifndef VERSION_PROTO
                        gFe->soundCue = CUE_BACK;
#endif
                        gFe->step = STEP_BACK;
                    }
                    break;
#ifdef VERSION_PROTO
                case 8:
                    if (i == 0) {
                        s32 player;

                        for (player = 0; player < gGameMode.playerCount; player++)
                            gFe->charCursors[player].flags |= 0x40;
                        gFe->step = STEP_ASK_RETURN;
                    }
                    break;
#endif
                }
                if (gFe->charChanged[i]) {
                    if (is_unlocked(CHAR_FLAG(character))) {
                        moved = 1;
                        gGameMode.chosenChars[i] = character;
                        if (gGameMode.myLinkId == i)
                            gFe->soundCue = CUE_PICK;
                    }
                }
                break;
            }
            case 1:
                ready = 0;
                if (spr_anim_once(gFe->charIcons[gGameMode.chosenChars[i]].text.sprite, 0x60))
                    gFe->charStates[i] = 2;
                break;
            case 2:
                if (gFe->action[i] == 7) {
                    if (gGameMode.myLinkId == i)
                        gFe->soundCue = CUE_TAKE_BACK;
                    spr_set_anim(gFe->charIcons[gGameMode.chosenChars[i]].text.sprite,
                        gCharSelectIdleAnims[gGameMode.chosenChars[i]], 0);
                    gFe->charStates[i] = 0;
                }
                break;
            }
        }
        if (moved)
            charsel_cursors_place();
        if (ready)
            gFe->step = STEP_LEAVE;
        break;
    }
    case STEP_LEAVE:
        done = fe_leave_wipe_update(leaveKind);
        break;
    case STEP_BACK:
        done = fe_window_wipe();
        break;
    case STEP_ASK_RETURN:
        done = fe_slide_out(20, 1);
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        s32 i;

        for (i = 0; i < 9; i++) {
            FREE_SPRITE(gCharSelectSprites[i]);
            FREE_SPRITE(SPRITE_ID(100));
            FREE_SPRITE(SPRITE_ID(101));
            FREE_SPRITE(SPRITE_ID(9));
        }
        fe_goto_state(nextState);
        left = 1;
    } else {
        struct FeItem *item;
        s32 i, player, row, icon;

        if (gFe->charChanged)   /* the array: always true */
            charsel_name_update(1);
        fe_item_draw2((struct FeButton *)&gFe->charName);
        if (gFe->step != STEP_ASK_RETURN) {
            for (player = 0; player < gGameMode.playerCount; player++) {
                item = &gFe->charCursors[player];
                if (gFe->phase == 1) {
                    if (gLinkMode && gGameMode.myLinkId == player && (gFrameCounter >> 3 & 1))
                        item->flags |= 0x40;
                    else
                        item->flags &= ~0x40;
                } else {
                    item->flags |= 0x40;
                }
                if (!gLinkMode)
                    spr_anim_loop(item->sprite, 0x80);
                fe_item_draw(item);
            }
        }
        for (i = 0; i < 9; i++) {
            s32 idle = 1;
            s32 player;

            for (player = 0; player < gGameMode.playerCount; player++) {
                if (gGameMode.chosenChars[player] == i && gFe->charStates[player] != 0)
                    idle = 0;
            }
            if (idle) {
                if (is_unlocked(CHAR_FLAG(i)))
                    spr_anim_pingpong(gFe->charIcons[i].text.sprite, 0x60);
                else
                    spr_anim_loop(gFe->charIcons[i].text.sprite, 0x18);
            }
            fe_item_draw2(&gFe->charIcons[i]);
        }
        item = &gFe->charStatPanel;
        fe_item_draw(item);
        for (row = 0; row < 3; row++) {
            s32 value = gCharSelectStats[gGameMode.chosenChars[gGameMode.myLinkId]][row];

            for (icon = 0; icon < 3; icon++) {
                struct FeItem *icon_ = &gFe->charStats[row][icon];

                icon_->x = item->x + icon * 8 - 21;
                icon_->y = item->y + gCharSelectStatRowY[row];
                if (icon * 2 < value)
                    icon_->flags &= ~0x40;
                else
                    icon_->flags |= 0x40;
                if (value >> 1 == icon && (value & 1)) {
                    icon_->flags &= ~0x40;
                    spr_set_frame(icon_->sprite, 0);
                } else {
                    spr_set_frame(icon_->sprite, 0x100);
                }
                fe_item_draw(icon_);
            }
        }
    }
    heap_check();
    return left;
}
