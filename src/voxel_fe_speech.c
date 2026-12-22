/* Front end: the page of a speaking character, with Cheato's shop */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"
#include "voxel_sprite.h"
#include "voxel_piece.h"

/* first part, the rest is in voxel_text.h */
struct TextBox {
    u8 unk0[0x20];
    struct WinFrame *frame;
};

struct SpeechBox {
    struct TextBox *box;
    s32 voice;
    s32 speaker;
};

struct RareTime {
    s32 minutes;
    s32 seconds;
};

#define SPEAKER_BOTTLES 0
#define SPEAKER_CHEATO 1
#define SPEAKER_GRUNTY 2
#define SPEAKER_JINJO 3

/* "new" beside a mode of the mode page: 1 << mode */
#define NOTICE_CUP 1
#define NOTICE_TIME_TRIAL 2
#define NOTICE_JIGGY 4
#define NOTICE_SHOP 8

extern struct CubeWipe *gCubeWipe;
extern const struct PieceSeq gBottlesTalkSeqs[];
extern const struct PieceSeq gCheatoTalkSeqs[];
extern const struct PieceSeq gGruntyTalkSeqs[];
extern const struct PieceSeq gJinjoTalkSeqs[];
extern const struct RareTime gRareRaceTimes[16][2];
extern const struct RareTime gRareLapTimes[16][2];
extern const s32 gRareInitials[3];
extern const struct Speech gShopItemSpeeches[22];

extern const struct Speech *speech_get(s32 id);
extern s32 sin_lerp(s32 angle);
extern void sprite_gfx_unload(s32 resource);
extern void piece_list_init(struct Piece **list);
extern struct Piece *piece_add(struct Piece **list, s32 res, u8 memFlags);
extern void piece_destroy(struct Piece **list, struct Piece *piece);
extern s32 piece_seq_once(struct Piece *piece, const struct PieceSeq *seq, s32 speed);
extern void speech_box_create(struct SpeechBox *speech, s32 speaker, s32 text, struct WinFrame *frame);
extern s32 speech_text_update(struct SpeechBox *speech, s32 fadeIn, s32 fadeOut);
extern s32 counter_obj_create(s32 type, s32 value, s32 hold);
extern void counter_obj_finish(s32 counter);
extern void gp_trophy_unlock_check(void);
extern u32 shop_update(void);
extern void shop_list_build(void);
extern void class_unlock(s32 class);

#define SAY() speech_box_create(gMenuState->speechBox, gMenuState->speech->speaker, gMenuState->speech->text, gMenuState->speechFrame)

/* leaveKind 3: circle wipe, else the cubes */
s32 speech_update(s32 speech, s32 nextState, s32 leaveKind)
{
    s32 done = 0;

    switch (gMenuState->step) {
    case 0: {
        s32 page;

        gMenuState->speech = speech_get(speech);
        switch ((u32)gMenuState->speech->speaker) {
        case SPEAKER_BOTTLES:
            page = 5;
            gMenuState->speakerRes = 0xAA;
            gMenuState->speakerSeqs = gBottlesTalkSeqs;
            gMenuState->speakerSeqCount = 6;
            gMenuState->speakerX = 120;
            gMenuState->speakerY = 80;
            break;
        case SPEAKER_CHEATO:
            page = 6;
            gMenuState->speakerRes = 0xA9;
            gMenuState->speakerSeqs = gCheatoTalkSeqs;
            gMenuState->speakerSeqCount = 6;
            gMenuState->speakerX = 120;
            gMenuState->speakerY = (sin_lerp(gMenuState->speakerSway) * 4 >> 8) + 40;
            gMenuState->speakerSway += 0x300;
            break;
        case SPEAKER_GRUNTY:
            page = 7;
            gMenuState->speakerRes = 0xAB;
            gMenuState->speakerSeqs = gGruntyTalkSeqs;
            gMenuState->speakerSeqCount = 6;
            gMenuState->speakerX = 135;
            gMenuState->speakerY = 120;
            break;
        case SPEAKER_JINJO:
            page = 8;
            gMenuState->speakerRes = 0xAD;
            gMenuState->speakerSeqs = gJinjoTalkSeqs;
            gMenuState->speakerSeqCount = 6;
            gMenuState->speakerX = 140;
            gMenuState->speakerY = 130;
            break;
        default:
            page = 0;
            break;
        }
        save_flag_set(speech);
        fe_open_page(page);
        win_open();
        pal_bg_set_brightness(0x100, 0);
        if (sprite_gfx_is_compressed(gMenuState->speakerRes) && !sprite_gfx_is_loaded(gMenuState->speakerRes))
            sprite_gfx_load(gMenuState->speakerRes);
        piece_list_init(&gMenuState->speakerPieces);
        piece_add(&gMenuState->speakerPieces, gMenuState->speakerRes, 0);
        gMenuState->speakerPieces->priority = 1;
        gMenuState->speakerPieces->layer = 40;
        gMenuState->speakerPieces->seqPos = 0;
        gMenuState->speakerSeq = gMenuState->speakerSeqs;
        gMenuState->speakerSway = 0;
        if (gMenuState->speech->speaker == SPEAKER_GRUNTY) {
            if (sprite_gfx_is_compressed(0xAC) && !sprite_gfx_is_loaded(0xAC))
                sprite_gfx_load(0xAC);
            gMenuState->speakerSprite = sprite_create(0xAC);
            sprite_set_layer(gMenuState->speakerSprite, 0xFC, 3);
        } else {
            gMenuState->speakerSprite = -1;
        }
        gMenuState->speechBox = heap_alloc(sizeof(struct SpeechBox), 8);
        speech_box_create(gMenuState->speechBox, gMenuState->speech->speaker, gMenuState->speech->text, NULL);
        gMenuState->speechFrame = gMenuState->speechBox->box->frame;
        if (gCubeWipe == NULL)
            wipe_start_full(1, 1);
        gMenuState->step = 3;
        break;
    }
    case 3: {
        s32 open;

        if (gCubeWipe)
            open = fe_cube_wipe_uncover();
        else
            open = wipe_update();
        if (open) {
            if (gMenuState->speech->speaker == SPEAKER_CHEATO)
                gMenuState->counter = counter_obj_create(0x37, gSaveData.cheatoPages, 1);
            gMenuState->step = 5;
        }
        break;
    }
    case 5:
        switch (gMenuState->speech->text) {
        case 0x79:
        case 0x7A:
        case 0x7B:
        case 0x7C:
            if (speech_text_update(gMenuState->speechBox, 1, 0)) {
                gMenuState->speech = speech_get(gGameMode.cup + 11);
                SAY();
            }
            break;
        case 0x8F:
        case 0x90:
        case 0x91:
        case 0x92:
            if (speech_text_update(gMenuState->speechBox, 1, 0)) {
                gMenuState->speech = speech_get(gGameMode.cup + 33);
                SAY();
            }
            break;
        case 0xA1:
        case 0xA2:
        case 0xA3:
        case 0xA4:
            if (speech_text_update(gMenuState->speechBox, 1, 0)) {
                gMenuState->speech = speech_get(50);
                if (!unlock_flag_test(0x7B)) {
                    gSaveData.noticeFlags |= NOTICE_SHOP;
                    save_flag_set(0x7B);
                }
                SAY();
            }
            break;
        case 0x7F:
        case 0x82:
        case 0x85:
        case 0x88:
        case 0x95:
        case 0x98:
        case 0x9B:
        case 0x9E:
            if (speech_text_update(gMenuState->speechBox, 1, 1)) {
                gp_trophy_unlock_check();
                gSaveData.cheatoVisit = 0;
                gMenuState->step = 9;
            }
            break;
        case 0xAC:
            if (speech_text_update(gMenuState->speechBox, 1, 1)) {
                gSaveData.noticeFlags |= NOTICE_SHOP;
                gSaveData.cheatoVisit = 0;
                gMenuState->step = 9;
            }
            break;
        case 0xA6:
        case 0xA8:
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xAD:
        case 0xAF:
        case 0xB1:
        case 0xB3:
        case 0xB4:
        case 0xD6:
            if (speech_text_update(gMenuState->speechBox, 1, 1)) {
                gSaveData.cheatoVisit = 0;
                gMenuState->step = 9;
            }
            break;
        case 0x80:
        case 0x83:
        case 0x86:
        case 0x89:
        case 0x96:
        case 0x99:
        case 0x9C:
        case 0x9F:
            if (speech_text_update(gMenuState->speechBox, 1, 1))
                gMenuState->step = 9;
            break;
        case 0xBF:
        case 0xCB: {
            s32 all = gMenuState->newJiggies;
            s32 i;

            for (i = 0; i < 16; i++) {
                if (gSaveData.jiggies[i][gGameMode.jiggyClass] < 6) {
                    all = 0;
                    break;
                }
            }
            if (all) {
                if (speech_text_update(gMenuState->speechBox, 1, 0)) {
                    if (gGameMode.jiggyClass == 1) {
                        save_flag_set(0x93);
                        gMenuState->speech = speech_get(0x53);
                    } else {
                        save_flag_set(0x92);
                        gSaveData.noticeFlags |= NOTICE_SHOP;
                        gMenuState->speech = speech_get(0x47);
                    }
                    SAY();
                }
            } else {
                if (speech_text_update(gMenuState->speechBox, 1, 1)) {
                    if (gMenuState->newJiggies) {
                        gMenuState->step = 9;
                    } else {
                        if (leaveKind == 3)
                            wipe_start_full(1, 0);
                        gMenuState->step = 10;
                    }
                }
            }
            break;
        }
        case 0xCE:
        case 0xCF:
        case 0xD0:
        case 0xD1:
        case 0xD7:
        case 0xD9:
        case 0xDA:
        case 0xDB:
        case 0xDC:
        case 0xDD:
        case 0xDE:
        case 0xDF:
        case 0xE0:
        case 0xE1:
        case 0xE2:
        case 0xE3:
        case 0xE4:
        case 0xE5:
        case 0xE6:
        case 0xE7:
        case 0xE8:
        case 0xE9:
        case 0xF7:
        case 0xF8:
        case 0xF9:
        case 0xFA:
        case 0xFB:
            if (gMenuState->speechBox->box == NULL) {
                switch (shop_update()) {
                case 0:
                case 2:
                    break;
                case 4: {
                    s32 id;

                    if (gSaveData.cheatoPages == gMenuState->pagesBefore)
                        id = 0x63;
                    else
                        id = 0x61;
                    gMenuState->speech = speech_get(id);
                    SAY();
                    break;
                }
                case 1:
                    gMenuState->speech = speech_get(0x62);
                    SAY();
                    break;
                case 3:
                    switch (gMenuState->shopList[gMenuState->shopFirst + gMenuState->shopRow].item) {
                    case 10: {
                        s32 i, j;

                        for (i = 0; i < 16; i++) {
                            if (gSaveData.raceRecords[i][0] > time_to_frames(&gRareRaceTimes[i][0])) {
                                gSaveData.raceRecords[i][0] = time_to_frames(&gRareRaceTimes[i][0]);
                                for (j = 0; j < 3; j++)
                                    gSaveData.lapRecordNames[i][0][j] = gRareInitials[j];
                            }
                            if (gSaveData.raceRecords[i][1] > time_to_frames(&gRareRaceTimes[i][1])) {
                                gSaveData.raceRecords[i][1] = time_to_frames(&gRareRaceTimes[i][1]);
                                for (j = 0; j < 3; j++)
                                    gSaveData.lapRecordNames[i][1][j] = gRareInitials[j];
                            }
                            if (gSaveData.lapRecords[i][0] > time_to_frames(&gRareLapTimes[i][0])) {
                                gSaveData.lapRecords[i][0] = time_to_frames(&gRareLapTimes[i][0]);
                                for (j = 0; j < 3; j++)
                                    gSaveData.raceRecordNames[i][0][j] = gRareInitials[j];
                            }
                            if (gSaveData.lapRecords[i][1] > time_to_frames(&gRareLapTimes[i][1])) {
                                gSaveData.lapRecords[i][1] = time_to_frames(&gRareLapTimes[i][1]);
                                for (j = 0; j < 3; j++)
                                    gSaveData.raceRecordNames[i][1][j] = gRareInitials[j];
                            }
                        }
                        gSaveData.noticeFlags |= NOTICE_TIME_TRIAL;
                        break;
                    }
                    case 11:
                        class_unlock(3);
                        break;
                    case 8:
                        gSaveData.noticeFlags |= NOTICE_TIME_TRIAL;
                        break;
                    case 9:
                        gSaveData.noticeFlags |= NOTICE_JIGGY;
                        break;
                    case 13:
                        if (unlock_flag_test(0x6F)) {
                            save_flag_set(0xA8);
                            save_flag_set(0xA9);
                        }
                    case 3:
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 14:
                        gSaveData.noticeFlags |= NOTICE_CUP;
                        break;
                    }
                    gMenuState->speech = &gShopItemSpeeches[gMenuState->shopList[gMenuState->shopFirst + gMenuState->shopRow].item];
                    SAY();
                    break;
                }
            } else {
                if (speech_text_update(gMenuState->speechBox, 1, 0)) {
                    gMenuState->ready = 1;
                    shop_list_build();
                }
            }
            break;
        case 0xD5:
            if (speech_text_update(gMenuState->speechBox, 0, 1)) {
                if (leaveKind == 3)
                    wipe_start_full(1, 0);
                gMenuState->step = 10;
            }
            break;
        default:
            if (speech_text_update(gMenuState->speechBox, 1, 1)) {
                if (gMenuState->speech->speaker == SPEAKER_CHEATO)
                    counter_obj_finish(gMenuState->counter);
                if (gGameMode.gameType == 2 && gMenuState->newJiggies) {
                    gMenuState->step = 9;
                } else {
                    if (leaveKind == 3)
                        wipe_start_full(1, 0);
                    gMenuState->step = 10;
                }
            }
            break;
        }
        break;
    case 9:
        if (autosave_screen_update()) {
            if (leaveKind == 3)
                wipe_start_full(1, 0);
            gMenuState->step = 10;
        }
        break;
    case 10:
        if (leaveKind == 3)
            done = wipe_update();
        else
            done = fe_cube_wipe_cover();
        break;
    case 11:
        done = 1;
        break;
    }
    if (done) {
        piece_free_sprite(gMenuState->speakerPieces);
        piece_destroy(&gMenuState->speakerPieces, gMenuState->speakerPieces);
        if (sprite_gfx_is_compressed(gMenuState->speakerRes))
            sprite_gfx_unload(gMenuState->speakerRes);
        heap_free(gMenuState->speechBox);
        if (gMenuState->speech->text == 0xC1 || gMenuState->speech->text == 0xCD)
            gMenuState->nextState = 0x24;
        else
            gMenuState->nextState = nextState;
        return 1;
    }
    if (piece_seq_once(gMenuState->speakerPieces, gMenuState->speakerSeq, 0x38)) {
        gMenuState->speakerSeq = &gMenuState->speakerSeqs[rand(gMenuState->speakerSeqCount)];
        gMenuState->speakerPieces->seqPos = 0;
    }
    piece_draw(gMenuState->speakerPieces, gMenuState->speakerX, gMenuState->speakerY, 0);
    switch (gMenuState->speech->speaker) {
    case SPEAKER_GRUNTY:
        sprite_step_anim(gMenuState->speakerSprite, 0x30);
        sprite_draw_at(gMenuState->speakerSprite, 48, 85, 0);
        break;
    case SPEAKER_JINJO:
        fe_bg_scroll_update();
        break;
    }
    return 0;
}

#endif
