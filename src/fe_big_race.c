/* The results page after a race: places and times, points of the race, points of the cup */
#include "fe_big.h"

#define RACERS 8
#define SPRITE_PLAYER 0x4E
#define SPRITE_POINTS SPRITE_ID(0x21)
#define SPRITE_BACKDROP SPRITE_ID(0x63)

#ifdef VERSION_PROTO
#define WIPE_SHAPE 1
#define CUE_NEXT 4
#define PLAY_NEXT_SOUND(sound)
#else
#define WIPE_SHAPE 0
#define CUE_NEXT 3
#define PLAY_NEXT_SOUND(sound) snd_play(sound, 0xC0, 0x10000)
#endif

#ifdef VERSION_EUR
extern s8 gLanguage;
#endif
extern const s32 gResultsRowY[RACERS];
extern const s32 gCharNames[];
extern const u16 gRacerJinjoPalettes[];
extern const s32 gRacePages[RACERS];
extern const s32 gGpPages[RACERS][4];
extern const s32 gPointsForPlace[RACERS];
extern const struct FePos gResultsBackdropPos;
extern const char gFmtDecimal[];
extern const char gFmtPlusColon[];

#ifdef VERSION_PROTO
extern s32 music_volume_calc(void);
extern void music_play(s32 track);
extern void music_set_volume(s32 volume);
#else
extern void music_play_track(s32 track);
#endif
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 div(s32 denom, s32 num);
extern void wipe_start_full(s32 shape, s32 direction);
extern void spr_set_frame(s32 sprite, s32 frame);
extern void spr_res_free(s32 resource);
extern void results_draw(s32 showPoints);

s32 results_update(void)
{
    s32 left, done;
    s8 i;
    s32 place, wave;
    struct FeResultRow *row;
    struct FeButton *points;

    done = 0;
    left = 0;
    switch (gFe->step) {
    case 0:
        fe_open_page(3);
#ifdef VERSION_PROTO
        music_play(3);
        music_set_volume(music_volume_calc());
#else
        music_play_track(3);
#endif
        fe_title_bar_create(5, 2, 2, 10);
        if (gGameMode.gameType == GAME_TYPE_0)
            pages_award(gRacePages[gGameMode.racers[gGameMode.myLinkId].place]);
        else
            pages_award(gGpPages[gGameMode.racers[gGameMode.myLinkId].place][fe_get_mode_class()]);
        wipe_start_full(WIPE_SHAPE, 1);
        for (i = 0; i < RACERS; i++) {
            s8 character;

            place = gGameMode.racers[i].place;
            row = &gFe->resultRows[i];
            character = gGameMode.racers[i].character;
            if (i == gGameMode.myLinkId)
                wave = 0x1000;
            else
                wave = 0;
            row->name.sprite = text_sprite_create(gCharNames[character], wave | 1);
            spr_set_layer(row->name.sprite, 22, 1);
            row->name.x = 48;
            row->name.y = gResultsRowY[place] - 8;
            row->name.flags = 0;
            row->name.slideFrom = 4;
            row->name.slideDelay = place;
            row->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
            spr_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = (gTextWidth >> 1) + 48;
            row->panel.y = row->name.y + 8;
            row->panel.flags = 0;
            row->panel.slideFrom = row->name.slideFrom;
            row->panel.slideDelay = row->name.slideDelay;
            if (spr_res_is_compressed(char_icon_sprite_get(character)) && !spr_res_is_loaded(char_icon_sprite_get(character)))
                spr_res_load(char_icon_sprite_get(character));
            row->icon.sprite = spr_create(char_icon_sprite_get(character));
            spr_set_layer(row->icon.sprite, 25, 1);
            row->icon.x = 24;
            row->icon.y = row->panel.y;
            row->icon.flags = 0;
            row->icon.slideFrom = row->name.slideFrom;
            row->icon.slideDelay = row->name.slideDelay;
            if (character == 3 && fe_get_mode_class() == 3 && i >= gGameMode.playerCount)
                spr_set_palette(row->icon.sprite, gRacerJinjoPalettes[i]);
            if (gLinkMode && i < gGameMode.playerCount) {
                struct FeItem *item = &gFe->resultPlayers[i];
                s32 sprite;

#ifdef VERSION_EUR
                switch (gLanguage) {
                case 0:
                    sprite = 78;
                    break;
                case 1:
                case 3:
                    sprite = 81;
                    break;
                case 2:
                    sprite = 79;
                    break;
                case 4:
                    sprite = 80;
                    break;
                default:
                    sprite = -1;
                    break;
                }
#else
                sprite = SPRITE_ID(SPRITE_PLAYER);
#endif
                spr_res_set_shared(sprite);
                item->sprite = spr_create(sprite);
                spr_set_layer(item->sprite, 22, 1);
                spr_set_frame(item->sprite, i << 8);
                item->x = 10;
                item->y = row->icon.y;
                item->flags = 0;
                item->slideFrom = row->name.slideFrom;
                item->slideDelay = row->name.slideDelay;
            }
        }
        spr_res_load(SPRITE_BACKDROP);
        gFe->backdrop.sprite = spr_create(SPRITE_BACKDROP);
        spr_set_layer(gFe->backdrop.sprite, 40, 1);
        spr_set_scale(gFe->backdrop.sprite, 0x180, 0x180, 0);
        gFe->backdrop.x = gResultsBackdropPos.x;
        gFe->backdrop.y = gResultsBackdropPos.y;
        gFe->backdrop.flags = 0x80;
        gFe->backdrop.slideFrom = 1;
        gFe->backdrop.slideDelay = 0;
        gFe->backdropShown = 1;
        gFe->resultPart = 0;
        fe_slide_setup(20, 6, 4);
        gFe->step = 1;
        break;
    case 1:
        fe_slide_in();
        if (wipe_update())
            gFe->step = 3;
        break;
    case 3:
        if (fe_slide_in()) {
            gFe->title.text.slideFrom = 0;
            gFe->title.panel.slideFrom = 0;
            gFe->backdrop.slideFrom = 0;
            for (i = 0; i < RACERS; i++) {
                row = &gFe->resultRows[i];
                row->icon.slideFrom = 0;
                row->name.slideFrom = 0;
                row->panel.slideFrom = 0;
                if (gLinkMode && i < gGameMode.playerCount)
                    gFe->resultPlayers[i].slideFrom = 0;
            }
            for (i = 0; i < RACERS; i++) {
                place = gGameMode.racers[i].place;
                points = &gFe->resultPoints[i];

                if (spr_res_is_compressed(SPRITE_POINTS) && !spr_res_is_loaded(SPRITE_POINTS))
                    spr_res_load(SPRITE_POINTS);
                spr_res_set_shared(SPRITE_POINTS);
                points->panel.sprite = spr_create(SPRITE_POINTS);
                spr_set_layer(points->panel.sprite, 30, 1);
                points->panel.x = 190;
                points->panel.y = gResultsRowY[place];
                points->panel.flags = 0;
                points->panel.slideFrom = 3;
                points->panel.slideDelay = place;
                if (gGameMode.racers[i].character == gGameMode.chosenChars[gGameMode.myLinkId])
                    wave = 0x1000;
                else
                    wave = 0;
                if (place == 0) {
                    points->text.sprite = text_sprite_create_line(0x81, 0, wave | 1);
                } else {
                    switch ((u32)gGameMode.racers[i].finished) {
                    case 1: {
                        char *text = mem_alloc(0x100, 8);
                        s32 minutes = div(60 * 60, gGameMode.racers[i].behind);
                        s32 seconds = div(60, gGameMode.racers[i].behind) - minutes * 60;

                        sprintf(text, gFmtPlusColon, minutes, seconds);
                        points->text.sprite = text_sprite_create_str(text, wave | 1);
                        mem_free(text);
                        break;
                    }
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                        points->text.sprite = text_sprite_create_line(0x82, gGameMode.racers[i].finished - 2, wave | 1);
                        break;
                    }
                }
                spr_set_layer(points->text.sprite, 22, 1);
                points->text.x = 190 - (gTextWidth >> 1);
                points->text.y = points->panel.y - 8;
                points->text.flags = 0;
                points->text.slideFrom = points->panel.slideFrom;
                points->text.slideDelay = points->panel.slideDelay;
            }
            fe_slide_setup(46, 3, 2);
            gFe->step = 4;
            *(s32 *)gFe->unk148 = 0;
        }
        break;
    case 4:
        if (fe_slide_in()) {
            gFe->step = 5;
            fe_slide_setup(0, 6, 4);
        }
        break;
    case 5:
        switch (gFe->action[0]) {
        case 5:
        case 6:
            gFe->soundCue = CUE_NEXT;
            switch (gFe->resultPart) {
            case 0:
                PLAY_NEXT_SOUND(0xBC);
                gFe->title.text.slideFrom = 2;
                gFe->title.panel.slideFrom = 2;
                if (gGameMode.gameType == GAME_TYPE_0) {
                    for (i = 0; i < RACERS; i++) {
                        row = &gFe->resultRows[i];
                        row->icon.slideFrom = 4;
                        row->name.slideFrom = 4;
                        row->panel.slideFrom = 4;
                        if (gLinkMode && i < gGameMode.playerCount)
                            gFe->resultPlayers[i].slideFrom = 4;
                    }
                    gFe->resultPart = 3;
                } else {
                    gFe->resultPart++;
                }
                gFe->step = 6;
                break;
            case 1:
                PLAY_NEXT_SOUND(0xBC);
                for (i = 0; i < RACERS; i++) {
                    row = &gFe->resultRows[i];
                    row->icon.slideFrom = 4;
                    row->name.slideFrom = 4;
                    row->panel.slideFrom = 4;
                    if (gLinkMode && i < gGameMode.playerCount)
                        gFe->resultPlayers[i].slideFrom = 4;
                }
                gFe->resultPart++;
                gFe->step = 6;
                break;
            case 2: {
                s32 course;

                PLAY_NEXT_SOUND(0xC6);
                gFe->cupFinished = gGameMode.track == class_race_count(fe_get_mode_class()) - 1;
                course = course_id_get(gGameMode.track) + 1;
                if (!gLinkMode && gSave.highestCourse < course) {
                    gSave.noticeFlags |= 0xD;
                    gSave.highestCourse = course;
                }
                local_place_get();
                if (!gFe->cupFinished || gGameMode.localPlace <= 2) {
                    gGameMode.track++;
                    if (!gLinkMode) {
                        gSave.cheatoVisit = 1;
                        gSave.gpCup = gGameMode.cup;
                        gSave.gpTrack = gGameMode.track;
                        gSave.gpCharacter = gGameMode.chosenChars[gGameMode.myLinkId];
                        gSave.gpClass = gGameMode.gpClass;
                        for (i = 0; i < RACERS; i++) {
                            gSave.racers[i].character = gGameMode.racers[i].character;
                            gSave.racers[i].unk1 = gGameMode.racers[i].unk1;
                            gSave.racers[i].slot = gGameMode.racers[i].slot;
                            gSave.racers[i].unk3 = gGameMode.racers[i].unk3;
                            gSave.racers[i].place = gGameMode.racers[i].place;
                            gSave.gpPoints[i] = gGameMode.points[i];
                        }
                    }
                }
                gFe->resultPart = 3;
                gFe->step = 6;
                break;
            }
            }
            break;
        }
        break;
    case 6:
        if (fe_slide_out(30, 1))
            gFe->step = 7;
        break;
    case 7:
        for (i = 0; i < RACERS; i++) {
            place = gGameMode.racers[i].place;

            if (gGameMode.racers[i].character == gGameMode.chosenChars[gGameMode.myLinkId])
                wave = 0x1000;
            else
                wave = 0;
            switch (gFe->resultPart) {
            case 1: {
                char *text;
                s32 won;

                spr_free(gFe->title.text.sprite);
                spr_free(gFe->title.panel.sprite);
                fe_title_bar_create(6, 2, 2, 10);
                points = &gFe->resultPoints[i];
                spr_free(points->text.sprite);
                text = mem_alloc(0x100, 8);
                won = gPointsForPlace[place];
                sprintf(text, gFmtDecimal, won);
                points->text.sprite = text_sprite_create_str(text, wave | 1);
                mem_free(text);
                points->text.x = 190 - (gTextWidth >> 1);
                spr_free(points->panel.sprite);
                points->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
                spr_set_layer(points->panel.sprite, 30, 1);
                gGameMode.points[i] += won;
                break;
            }
            case 2: {
                char *text;

                spr_free(gFe->title.text.sprite);
                spr_free(gFe->title.panel.sprite);
                fe_title_bar_create(7, 2, 2, 10);
                points = &gFe->resultPoints[i];
                spr_free(points->text.sprite);
                text = mem_alloc(0x100, 8);
                sprintf(text, gFmtDecimal, gGameMode.points[i]);
                points->text.sprite = text_sprite_create_str(text, wave | 1);
                mem_free(text);
                points->text.x = 190 - (gTextWidth >> 1);
                spr_free(points->panel.sprite);
                points->panel.sprite = spr_create(panel_sprite_by_width_2(gTextWidth));
                spr_set_layer(points->panel.sprite, 30, 1);
                break;
            }
            }
        }
        if (gFe->resultPart == 2)
            results_order_sort();
        if (gFe->resultPart == 3) {
            switch (fe_get_mode_class()) {
            case 0:
            case 1:
                if (gFe->cupFinished && gGameMode.localPlace > 2) {
                    wipe_start_full(WIPE_SHAPE, 0);
                    gFe->step = STEP_LEAVE;
                } else {
                    gFe->step = STEP_LEAVE - 1;
                }
                break;
            case 2:
            case 3:
                if (gFe->cupFinished) {
                    wipe_start_full(WIPE_SHAPE, 0);
                    gFe->step = STEP_LEAVE;
                } else {
                    gFe->step = STEP_LEAVE - 1;
                }
                break;
            }
        } else {
            fe_slide_setup(46, 3, 2);
            gFe->step = 4;
        }
        break;
    case STEP_LEAVE - 1:
        if (autosave_screen_update()) {
            wipe_start_full(WIPE_SHAPE, 0);
            gFe->step = STEP_LEAVE;
        }
        break;
    case STEP_LEAVE:
        if (wipe_update()) {
            done = 1;
            spr_free(gFe->backdrop.sprite);
            spr_res_free(SPRITE_BACKDROP);
            gFe->backdropShown = 0;
        }
        break;
    }
    fe_bg_scroll_update();
    if (done) {
        if (gGameMode.gameType == GAME_TYPE_0) {
            fe_goto_state(6);
        } else if (gFe->cupFinished) {
            if (gLinkMode) {
                fe_goto_state(36);
            } else {
                switch (fe_get_mode_class()) {
                case 0:
                case 1:
                    fe_goto_state(16);
                    break;
                case 2:
                    if (gGameMode.localPlace <= 2)
                        fe_goto_state(21);
                    else
                        fe_goto_state(35);
                    break;
                case 3:
                    if (gGameMode.localPlace <= 2)
                        fe_goto_state(21);
                    else
                        fe_goto_state(30);
                    break;
                }
            }
        } else {
            switch (fe_get_mode_class()) {
            case 0:
            case 1:
                fe_goto_state(14);
                break;
            case 2:
                fe_goto_state(33);
                break;
            case 3:
                fe_goto_state(28);
                break;
            }
        }
        left = 1;
    } else {
        results_draw(0);
    }
    return left;
}
