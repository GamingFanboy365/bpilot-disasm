/* The page after a cup or with a new rosette */
#include "fe_big.h"

#ifdef VERSION_PROTO
#define CUE_FLY_BACK 10
#else
#define CUE_FLY_BACK 9
#endif
#define STEP_SAVE (STEP_LEAVE - 1)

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

extern const s16 gSinTable256[256];
extern const struct FePicture gRosetteItems[ROSETTES];
extern const struct FePicture gTrophyItems[10];
extern const struct ClassRosette gClassRosettes[4];
extern const s32 gGpCupPairs[4][2];
extern const s32 gCupNameTextsBottles[4];
extern const s32 gCupNameTextsGrunty[4];
extern const s32 gCharRosettePalettes[9];
extern const s32 gCharFlyerSprites[9];
extern const s32 gCharWipeShapes[9];
extern const s32 gFeCharToRaceChar[9];

extern void wipe_start_full(s32 shape, s32 direction);
extern void pal_bg_save(u16 *buf, s32 first, s32 count);
extern void pal_bg_restore(const u16 *buf, s32 first, s32 count);
extern void pal_bg_rotate(s32 first, s32 last, s32 step);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 audio_fx_volume_mod(s32 handle, s32 volume);
extern s32 audio_fx_pitch_mod(s32 handle, s32 pitch);
extern s32 audio_halt_fx(s32 handle);
extern s32 spr_anim_loop(s32 sprite, s32 speed);
extern const struct CharInfo *char_info(s32 character);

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
