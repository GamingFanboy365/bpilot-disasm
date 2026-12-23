/* The title page: single player, multiplayer, options; and the page on which a character speaks.
   They share a file because the prototype's speech_update needs 12 or 13 constants in front of it (or 40 more), and the
   title page, which stands before it in the ROM, has 12. */
#include "gba.h"
#include "fe_big.h"
#include "scene.h"
#include "piece.h"

#ifdef VERSION_PROTO
#define WIPE_SHAPE 1
#define CUE_ROW 1
#define CUE_ENTER 4
#else
#define WIPE_SHAPE 0
#define CUE_ROW 18
#define CUE_ENTER 3
#endif

extern s8 gLanguage;
extern const s32 gTitleMenuTexts[3];
extern const s32 gTitleMenuSlides[3][4];
extern const struct FePos gTitleMenuPositions[3];
extern struct CubeWipe *gCubeWipe;
extern s32 counter_anim_update(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern void music_play_track(s32 track);
extern void link_stop_wrapper(void);
extern void spr_res_free(s32 resource);

s32 state_00_title_menu(void)
{
    struct FeItem *picture;
    struct FeButton *row;
    s32 i, n;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        music_play_track(28);
        if (gLinkMode) {
            link_stop_wrapper();
            gLinkMode = 0;
            gLinkSafeDma = 0;
            gGameMode.myLinkId = 0;
            gGameMode.playerCount = 1;
        }
        fe_open_page(3);
#ifdef VERSION_PROTO
        fe_bg_request(3, 3);
#else
        fe_bg_blend_init();
        selection_reset();
#endif
        picture = &gFe->titlePicture;
        if (spr_res_is_compressed(SPRITE_ID(17)) && !spr_res_is_loaded(SPRITE_ID(17)))
            spr_res_load(SPRITE_ID(17));
        picture->sprite = spr_create(SPRITE_ID(17));
        spr_set_layer(picture->sprite, 30, 1);
        picture->x = 123;
        picture->y = 48;
        picture->flags = 0;
        picture->slideFrom = 2;
        picture->slideDelay = 15;
        for (i = 0; i < 3; i++) {
            row = &gFe->titleRows[i];
            row->text.sprite = text_sprite_create(gTitleMenuTexts[i], 0x1002);
            spr_set_layer(row->text.sprite, 25, 1);
            row->text.x = gTitleMenuPositions[i].x - (gTextWidth >> 1);
            row->text.y = gTitleMenuPositions[i].y - 11;
            row->text.flags = 0;
            row->text.slideFrom = gTitleMenuSlides[i][0];
            row->text.slideDelay = gTitleMenuSlides[i][1];
            row->panel.sprite = spr_create(panel_sprite_by_width(gTextWidth));
            spr_set_layer(row->panel.sprite, 30, 1);
            row->panel.x = gTitleMenuPositions[i].x;
            row->panel.y = gTitleMenuPositions[i].y;
            row->panel.flags = 0;
            row->panel.slideFrom = gTitleMenuSlides[i][2];
            row->panel.slideDelay = gTitleMenuSlides[i][3];
        }
        if (spr_res_is_compressed(SPRITE_ID(48)) && !spr_res_is_loaded(SPRITE_ID(48)))
            spr_res_load(SPRITE_ID(48));
        gFe->titleCursors[0] = spr_create(SPRITE_ID(48));
        spr_set_layer(gFe->titleCursors[0], 20, 1);
        gFe->titleCursors[1] = spr_create(SPRITE_ID(48));
        spr_set_layer(gFe->titleCursors[1], 20, 1);
        if (gGameMode.mode & 0xA0) {
            gGameMode.mode = 0;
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
        if (gCubeWipe) {
            if (counter_anim_update())
                gFe->step = 5;
        } else {
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->action[gGameMode.myLinkId]) {
        case 5:
        case 6:
            gFe->soundCue = CUE_ENTER;
            gFe->step = STEP_LEAVE;
            break;
        case 1:
            gFe->soundCue = CUE_ROW;
            text_sprite_wave_off(gFe->titleRows[gFe->titleChoice].text.sprite);
            if (gFe->titleChoice > 0)
                gFe->titleChoice--;
            else
                gFe->titleChoice = 2;
            break;
        case 2:
            gFe->soundCue = CUE_ROW;
            text_sprite_wave_off(gFe->titleRows[gFe->titleChoice].text.sprite);
            if (gFe->titleChoice > 1)
                gFe->titleChoice = 0;
            else
                gFe->titleChoice++;
            break;
        }
        break;
    case STEP_LEAVE:
        if (fe_slide_out(30, 2)) {
            gGameMode.gameType = 0;
            switch (gFe->titleChoice) {
            case 0:
                spr_res_free(SPRITE_ID(17));
                fe_goto_state(1);
                break;
            case 1:
                fe_goto_state(62);
                break;
            case 2:
                spr_res_free(SPRITE_ID(17));
                fe_goto_state(64);
                break;
            }
            done = 1;
        }
        break;
    }
    if (!done) {
        fe_bg_scroll_update();
        fe_item_draw(&gFe->titlePicture);
        for (n = 0; n < 3; n++) {
            struct FeButton *row = &gFe->titleRows[n];
            u32 flags;

            row->panel.flags = 0;
            if (gFe->titleChoice == n) {
                if (gFe->phase == 1 && gFe->step != 0 && gFe->step <= 5) {
                    text_sprite_wave_on(row->text.sprite);
                    flags = 0;
                } else {
                    flags = 0x40;
                }
                spr_anim_pingpong(gFe->titleCursors[0], 0x48);
                spr_anim_pingpong(gFe->titleCursors[1], 0x48);
#ifdef VERSION_EUR
                if (gLanguage == 4)     /* no room beside the text */
                    flags |= 0x40;
#endif
                spr_set_pos(gFe->titleCursors[0], 20, gTitleMenuPositions[n].y, flags);
                spr_set_pos(gFe->titleCursors[1], 226, gTitleMenuPositions[n].y, flags);
                spr_set_palette(row->panel.sprite, 36);
            } else {
                spr_set_palette(row->panel.sprite, 33);
            }
            fe_item_draw2(row);
        }
    }
    return done;
}

/* Front end: a character speaks on a page of its own; Cheato's page is his shop as well */

struct SpeechBox {
    struct TextBox *dialog;     /* NULL: the speech is over */
    s32 voice;
    s32 speaker;
#ifndef VERSION_PROTO
    s32 voiceDelay;
    s32 lastSound;
#endif
};

struct TextBox {
    u8 unk0[0x20];
    struct WinFrame *frame;
};

struct ShopItem {
    s32 flag;                   /* set once it is bought */
    s32 needs;                  /* flag that puts it on sale */
    u16 price;
};

/* time_to_frames */
struct RecordTime {
    u8 unk0[8];
};

#define SPEAKER_BOTTLES 0
#define SPEAKER_CHEATO 1
#define SPEAKER_GRUNTY 2
#ifdef VERSION_PROTO
#define SPEAKER_JINJO 3
#else
#define SPEAKER_GRUNTY_2 3      /* with another picture */
#define SPEAKER_JINJO 4
#endif

#ifdef VERSION_PROTO
#define RES_BOTTLES 0x65
#define RES_CHEATO 0x64
#define RES_GRUNTY 0x66
#define RES_CAULDRON 0x67
#define RES_JINJO 0x68
#define RES_ANSWER 0x22
#define YES_FIRST 1             /* the cursor of "buy it?" starts on YES */
#define NOTICE_CHEATO 0x10      /* Save.noticeFlags: row of the main menu that is marked as new */
#else
#define RES_BOTTLES 0x6C
#define RES_CHEATO 0x6B
#define RES_GRUNTY 0x6D
#define RES_CAULDRON 0x6F
#define RES_JINJO 0x70
#define RES_ANSWER 0x23
#define YES_FIRST 0
#define NOTICE_CHEATO 0x20
#endif

#define STEP_AUTOSAVE (STEP_LEAVE - 1)

/* What happened in the shop */
enum ShopResult {
    SHOP_NOTHING,
    SHOP_TOO_EXPENSIVE,
    SHOP_ASKING,
    SHOP_BOUGHT,
    SHOP_SOLD_OUT,              /* already bought: tells again what it is */
    SHOP_LEAVE
};

extern struct PieceSeq gBottlesTalkAnims[];
extern struct PieceSeq gCheatoTalkAnims[];
extern struct PieceSeq gGruntyTalkAnims[];
extern struct PieceSeq gJinjoTalkAnims[];
extern const struct ShopItem gShopItems[SHOP_ITEMS];
extern const struct Speech gShopItemSpeech[SHOP_ITEMS];
extern const struct RecordTime gRareRaceTimes[16][2];
extern const struct RecordTime gRareLapTimes[16][2];
extern const s32 gRareNameLetters[3];

extern const struct Speech *speech_get(s32 id) __attribute__((const));
extern s32 shop_item_text_get(void) PURE;
extern void speech_box_create(struct SpeechBox *box, s32 speaker, s32 text, struct WinFrame *frame);
extern s32 speech_box_update(struct SpeechBox *box, s32 fadeIn, s32 fadeOut);
extern void counter_start(struct Counter *obj, s32 target);
extern void counter_finish(struct Counter *obj);
extern struct ShopNotice *shop_notice_create(s32 type, s32 y, s32 delay);
extern void shop_notice_set_target(struct ShopNotice *obj, s32 y, s32 stay);
extern void shop_list_build(void);
extern void shop_scroll(s32 direction);
extern void class_unlock(s32 class);
extern void win_open(void);
extern s32 sin_lerp(u16 angle);
extern void spr_anim_loop(s32 sprite, s32 speed);
extern void piece_list_init(struct Piece **list);
extern struct Piece *feobj_add_piece(struct Piece **list, s32 res, s32 memFlags);
extern void piece_delete(struct Piece **list, struct Piece *piece);
extern s32 piece_seq_once(struct Piece *piece, struct PieceSeq *seq, s32 speed);

/* (as macros on the address of the flags the code is that of the ROM; with plain fields the order differs) */
#define ITEM_SHOW(item) (*(&(item).flags) &= ~0x40)
#define ITEM_HIDE(item) (*(&(item).flags) |= 0x40)

/* The list of the shop with its cursor, or the question YES / NO about one item */
static inline u32 shop_update(void)
{
    struct FeButton *button;
    s32 i, j, k;
    u32 ret;

    if (gFe->shopAsking) {
        ret = SHOP_ASKING;
        switch (gFe->action[gGameMode.myLinkId]) {
        case 3:
            if (gFe->yesChosen == 0) {
                gFe->soundCue = CUE_MOVE;
                gFe->yesChosen = 1;
                ITEM_SHOW(gFe->confirmYes.panel);
                ITEM_HIDE(gFe->confirmNo.panel);
            }
            break;
        case 4:
            if (gFe->yesChosen != 0) {
                gFe->soundCue = CUE_MOVE;
                gFe->yesChosen = 0;
                ITEM_HIDE(gFe->confirmYes.panel);
                ITEM_SHOW(gFe->confirmNo.panel);
            }
            break;
        case 5:
        case 6:
            if (gFe->yesChosen != 0) {
                struct ShopEntry *entry;

#ifndef VERSION_PROTO
                gFe->soundCue = 26;
#endif
                entry = &gFe->shopList[gFe->shopFirst + gFe->shopRow];
                entry->sold = 1;
                unlock_flag_set(gShopItems[entry->item].flag);
                counter_start(gFe->counter, gSave.cheatoPages - entry->price);
                gSave.cheatoPages -= entry->price;
                ret = SHOP_BOUGHT;
                break;
            }
            /* fall through */
        case 7:
#ifndef VERSION_PROTO
            gFe->soundCue = CUE_BACK;
#endif
            gFe->shopAsking = 0;
            spr_free(gFe->shopRows[gFe->shopRow][0].sprite);
            spr_free(gFe->shopRows[gFe->shopRow][1].sprite);
            spr_free(gFe->shopRows[gFe->shopRow][2].sprite);
            spr_free(gFe->shopPanel.sprite);
            spr_free(gFe->confirmYes.text.sprite);
            spr_free(gFe->confirmYes.panel.sprite);
            spr_free(gFe->confirmNo.text.sprite);
            spr_free(gFe->confirmNo.panel.sprite);
            shop_list_build();
            ret = SHOP_NOTHING;
            break;
        }
    } else {
        ret = SHOP_NOTHING;
#ifndef VERSION_PROTO
        if (gFe->shopWait == 0)
#endif
        {
            switch (gFe->action[gGameMode.myLinkId]) {
            case 1:
#ifndef VERSION_PROTO
                gFe->soundCue = 18;
#endif
                if (gFe->shopFirst + gFe->shopRow == 0) {
                    if (gFe->shopCount < 4) {
                        gFe->shopFirst = 0;
                        gFe->shopRow = gFe->shopCount - 1;
                    } else {
                        gFe->shopFirst = gFe->shopCount - 4;
                        gFe->shopRow = 3;
                    }
                    for (i = 0; i < 4; i++)
                        shop_row_create(i);
                } else if (gFe->shopRow == 0) {
                    gFe->shopFirst--;
                    shop_scroll(1);
                } else {
                    gFe->shopRow--;
                }
                break;
            case 2:
#ifndef VERSION_PROTO
                gFe->soundCue = 18;
#endif
                if (gFe->shopFirst + gFe->shopRow == gFe->shopCount - 1) {
                    gFe->shopRow = 0;
                    gFe->shopFirst = 0;
                    for (j = 0; j < 4; j++)
                        shop_row_create(j);
                } else if (gFe->shopRow == 3) {
                    gFe->shopFirst++;
                    shop_scroll(0);
                } else {
                    gFe->shopRow++;
                }
                break;
            case 5:
            case 6: {
                struct ShopEntry *entry;

#ifndef VERSION_PROTO
                gFe->soundCue = 2;
#endif
                entry = &gFe->shopList[gFe->shopFirst + gFe->shopRow];
                if (entry->sold) {
                    ret = SHOP_SOLD_OUT;
                } else if (gSave.cheatoPages >= entry->price) {
                    gFe->shopAsking = 1;
                    gFe->shopRows[gFe->shopRow][0].y = 82;
                    gFe->shopRows[gFe->shopRow][1].y = 82;
                    gFe->shopRows[gFe->shopRow][2].y = 82;
                    gFe->shopPanel.y = 90;
                    gFe->yesChosen = YES_FIRST;

                    button = &gFe->confirmYes;
                    if (spr_res_is_compressed(RES_ANSWER) && !spr_res_is_loaded(RES_ANSWER))
                        spr_res_load(RES_ANSWER);
                    button->text.sprite = text_sprite_create_line(304, 0, 1);
                    spr_set_layer(button->text.sprite, 25, 0);
                    button->text.y = 112;
                    button->text.flags = 0;
                    button->text.slideFrom = 1;
                    button->text.slideDelay = 0;
                    button->panel.sprite = spr_create(RES_ANSWER);
                    spr_set_layer(button->panel.sprite, 25, 0);
                    button->panel.x = 70;
                    button->panel.y = 120;
                    button->panel.flags = 0;
                    button->panel.slideFrom = 1;
                    button->panel.slideDelay = 0;
                    if (gFe->yesChosen == 0)
                        button->panel.flags = 0x40;
                    else
                        button->panel.flags = 0;
                    button->text.x = button->panel.x - (gTextWidth >> 1);

                    button = &gFe->confirmNo;
                    button->text.sprite = text_sprite_create_line(304, 1, 1);
                    spr_set_layer(button->text.sprite, 25, 0);
                    button->text.y = 112;
                    button->text.flags = 0;
                    button->text.slideFrom = 1;
                    button->text.slideDelay = 0;
                    button->panel.sprite = spr_create(RES_ANSWER);
                    spr_set_layer(button->panel.sprite, 25, 0);
                    button->panel.x = 170;
                    button->panel.y = 120;
                    button->panel.flags = 0;
                    button->panel.slideFrom = 1;
                    button->panel.slideDelay = 0;
                    if (gFe->yesChosen != 0)
                        button->panel.flags = 0x40;
                    else
                        button->panel.flags = 0;
                    button->text.x = button->panel.x - (gTextWidth >> 1);
                    ret = SHOP_ASKING;
                } else {
                    ret = SHOP_TOO_EXPENSIVE;
                }
                break;
            }
            case 7:
                counter_finish(gFe->counter);
                ret = SHOP_LEAVE;
                break;
            }
        }
#ifndef VERSION_PROTO
        else
            gFe->shopWait--;
#endif
        if (ret != SHOP_ASKING)
            gFe->shopPanel.y = gFe->shopRow * 12 + 98;
    }

    switch (ret) {
    case SHOP_NOTHING:
        for (k = 0; k < 4; k++) {
            fe_item_draw(&gFe->shopRows[k][0]);
            fe_item_draw(&gFe->shopRows[k][1]);
            fe_item_draw(&gFe->shopRows[k][2]);
        }
        fe_item_draw(&gFe->shopPanel);
        gFe->blinkTimer++;
        if (gFe->shopFirst > 0 && (gFe->blinkTimer & 0x10))
            gFe->shopArrowUp.flags = 0;
        else
            gFe->shopArrowUp.flags = 0x40;
        if (gFe->shopFirst + 4 < gFe->shopCount && (gFe->blinkTimer & 0x10))
            gFe->shopArrowDown.flags = 0;
        else
            gFe->shopArrowDown.flags = 0x40;
        fe_item_draw(&gFe->shopArrowUp);
        fe_item_draw(&gFe->shopArrowDown);
        break;
    case SHOP_ASKING:
        fe_item_draw(&gFe->shopRows[gFe->shopRow][0]);
        fe_item_draw(&gFe->shopRows[gFe->shopRow][1]);
        fe_item_draw(&gFe->shopRows[gFe->shopRow][2]);
        fe_item_draw(&gFe->shopPanel);
        fe_item_draw2(&gFe->confirmYes);
        fe_item_draw2(&gFe->confirmNo);
        break;
    case SHOP_TOO_EXPENSIVE:
    case SHOP_BOUGHT:
    case SHOP_SOLD_OUT:
    case SHOP_LEAVE:
        gFe->keysOn = 0;
        break;
    }
    return ret;
}

/* The lap and race records become the Rare times where those are better */
#ifdef VERSION_PROTO
#define RARE_RACE_NAMES lapRecordNames      /* the prototype mixes them up: the times are right, the names are not */
#define RARE_LAP_NAMES raceRecordNames
#else
#define RARE_RACE_NAMES raceRecordNames
#define RARE_LAP_NAMES lapRecordNames
#endif
static inline void rare_times_set(void)
{
    s32 i, j, time;

    for (i = 0; i < 16; i++) {
        time = time_to_frames(&gRareRaceTimes[i][0]);
        if (gSave.raceRecords[i * 2] > time) {
            gSave.raceRecords[i * 2] = time;
            for (j = 0; j < 3; j++)
                gSave.RARE_RACE_NAMES[i * 6 + j] = gRareNameLetters[j];
        }
        time = time_to_frames(&gRareRaceTimes[i][1]);
        if (gSave.raceRecords[i * 2 + 1] > time) {
            gSave.raceRecords[i * 2 + 1] = time;
            for (j = 0; j < 3; j++)
                gSave.RARE_RACE_NAMES[i * 6 + 3 + j] = gRareNameLetters[j];
        }
        time = time_to_frames(&gRareLapTimes[i][0]);
        if (gSave.lapRecords[i * 2] > time) {
            gSave.lapRecords[i * 2] = time;
            for (j = 0; j < 3; j++)
                gSave.RARE_LAP_NAMES[i * 6 + j] = gRareNameLetters[j];
        }
        time = time_to_frames(&gRareLapTimes[i][1]);
        if (gSave.lapRecords[i * 2 + 1] > time) {
            gSave.lapRecords[i * 2 + 1] = time;
            for (j = 0; j < 3; j++)
                gSave.RARE_LAP_NAMES[i * 6 + 3 + j] = gRareNameLetters[j];
        }
    }
}

/* What an item of the shop opens besides its flag */
static inline void shop_item_apply(s32 item)
{
    switch (item) {
    case 13:
        rare_times_set();
        gSave.noticeFlags |= 4;
        break;
    case 14:
        class_unlock(3);
        break;
    case 11:
        gSave.noticeFlags |= 4;
        break;
    case 12:
        gSave.noticeFlags |= 8;
        break;
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        gSave.noticeFlags |= 2;
        break;
    }
}

/*
 * Cheato's page: the shop is open while he does not speak; when a speech ends, the keys work again.
 * (Nothing here sets "again", so the loop never comes round. The registers of the ROM show that there was a loop with its
 * test at the end, which the compiler could leave out, but not what the test was: this one is a guess.)
 */
static inline void cheato_page_update(void)
{
    s32 text;
    s32 again;

    do {
        again = 0;
        if (gFe->speechBox->dialog == NULL) {
            switch (shop_update()) {
            case SHOP_LEAVE:
                if (gSave.cheatoPages == gFe->pagesBefore)
                    text = 99;
                else
                    text = 97;
                gFe->speech = speech_get(text);
                speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
                return;
            case SHOP_TOO_EXPENSIVE:
                gFe->speech = speech_get(98);
                speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
                return;
            case SHOP_BOUGHT:
                shop_item_apply(gFe->shopList[gFe->shopFirst + gFe->shopRow].item);
                /* fall through */
            case SHOP_SOLD_OUT:
                gFe->speech = &gShopItemSpeech[gFe->shopList[gFe->shopFirst + gFe->shopRow].item];
                speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
                return;
            }
        } else if (speech_box_update(gFe->speechBox, 1, 0)) {
            gFe->keysOn = 1;
            shop_list_build();
            break;
        }
    } while (again);
}

/* All jiggies of the class were found with those of this race */
static inline s32 jiggies_complete(void)
{
    s32 won = gFe->newJiggies;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gSave.jiggies[i * 2 + gGameMode.jiggyClass] <= 5) {
            won = 0;
            break;
        }
    }
    return won;
}

s32 speech_update(s32 id, s32 nextState, s32 leaveKind)
{
    s32 page;
    s32 done = 0;

    switch ((u32)gFe->step) {
    case 0:
        gFe->speech = speech_get(id);
        switch ((u32)gFe->speech->speaker) {
        case SPEAKER_BOTTLES:
            page = 5;
            music_play_track(29);
            gFe->speakerRes = RES_BOTTLES;
            gFe->talkSeqs = gBottlesTalkAnims;
            gFe->talkSeqCount = 6;
            gFe->speakerX = 120;
            gFe->speakerY = 80;
            break;
        case SPEAKER_CHEATO:
            page = 6;
            music_play_track(24);
            gFe->speakerRes = RES_CHEATO;
            gFe->talkSeqs = gCheatoTalkAnims;
            gFe->talkSeqCount = 6;
            gFe->speakerX = 120;
            gFe->speakerY = (sin_lerp(gFe->speakerSway) * 4 >> 8) + 40;
            gFe->speakerSway += 0x300;
            break;
        case SPEAKER_GRUNTY:
            page = 7;
            music_play_track(30);
            gFe->speakerRes = RES_GRUNTY;
            gFe->talkSeqs = gGruntyTalkAnims;
            gFe->talkSeqCount = 6;
            gFe->speakerX = 135;
            gFe->speakerY = 120;
            break;
#ifndef VERSION_PROTO
        case SPEAKER_GRUNTY_2:
            page = 7;
            music_play_track(30);
            gFe->speakerRes = 0x6E;
            gFe->talkSeqs = gGruntyTalkAnims;
            gFe->talkSeqCount = 6;
            gFe->speakerX = 135;
            gFe->speakerY = 120;
            break;
#endif
        case SPEAKER_JINJO:
            page = 8;
            music_play_track(25);
            gFe->speakerRes = RES_JINJO;
            gFe->talkSeqs = gJinjoTalkAnims;
            gFe->talkSeqCount = 6;
            gFe->speakerX = 140;
            gFe->speakerY = 130;
            break;
        default:
            page = 0;
            break;
        }
        if (!is_unlocked(id)) {
            unlock_flag_set(id);
            if (shop_item_text_get() != -1) {
                gFe->shopNotice = shop_notice_create(3, -20, 120);
                shop_notice_set_target(gFe->shopNotice, 8, 0);
            }
        }
        fe_open_page(page);
        win_open();
        pal_bg_set_brightness(0x100, 0);
        if (spr_res_is_compressed(gFe->speakerRes) && !spr_res_is_loaded(gFe->speakerRes))
            spr_res_load(gFe->speakerRes);
        piece_list_init(&gFe->speaker);
        feobj_add_piece(&gFe->speaker, gFe->speakerRes, 0);
        gFe->speaker->priority = 1;
        gFe->speaker->layer = 40;
        gFe->speaker->seqPos = 0;
        gFe->speakerSeq = gFe->talkSeqs;
        gFe->speakerSway = 0;
        switch ((u32)gFe->speech->speaker) {
        case SPEAKER_GRUNTY:
#ifndef VERSION_PROTO
        case SPEAKER_GRUNTY_2:
#endif
            if (spr_res_is_compressed(RES_CAULDRON) && !spr_res_is_loaded(RES_CAULDRON))
                spr_res_load(RES_CAULDRON);
            gFe->cauldron = spr_create(RES_CAULDRON);
            spr_set_layer(gFe->cauldron, 252, 3);
            break;
        default:
            gFe->cauldron = -1;
            break;
        }
        gFe->speechBox = mem_alloc(sizeof(struct SpeechBox), 8);
        speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, NULL);
        gFe->speechFrame = gFe->speechBox->dialog->frame;
        if (gCubeWipe == NULL)
            wipe_start_full(WIPE_SHAPE, 1);
        gFe->step = 3;
        break;
    case 3:
        if (gCubeWipe ? counter_anim_update() : wipe_update()) {
            if (gFe->speech->speaker == SPEAKER_CHEATO)
                gFe->counter = counter_pay(2, gSave.cheatoPages, 1);
            gFe->step = 5;
        }
        break;
    case 5:
        switch (gFe->speech->text) {
        /* good enough for a trophy: then how to beat the champion of the cup */
        case 0x98:
        case 0x99:
        case 0x9A:
        case 0x9B:
            if (speech_box_update(gFe->speechBox, 1, 0)) {
                gFe->speech = speech_get(gGameMode.cup + 10);
                speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
            }
            break;
        /* the same from Grunty, about her cups */
        case 0xB4:
        case 0xB5:
        case 0xB6:
        case 0xB7:
            if (speech_box_update(gFe->speechBox, 1, 0)) {
                gFe->speech = speech_get(gGameMode.cup + 33);
                speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
            }
            break;
        /* a trophy of the Endurance cup: then the hint to visit Cheato */
        case 0xCB:
        case 0xCC:
        case 0xCD:
        case 0xCE:
            if (speech_box_update(gFe->speechBox, 1, 0)) {
                gFe->speech = speech_get(50);
                if (!is_unlocked(0x7C)) {
                    gSave.noticeFlags |= NOTICE_CHEATO;
                    unlock_flag_set(0x7C);
                }
                speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
            }
            break;
        /* a champion is beaten */
        case 0x9E:
        case 0xA2:
        case 0xA6:
        case 0xAB:
        case 0xBA:
        case 0xBE:
        case 0xC2:
        case 0xC6:
            if (speech_box_update(gFe->speechBox, 1, 1)) {
                grand_prix_gold_check();
                gSave.cheatoVisit = 0;
                gFe->step = STEP_AUTOSAVE;
            }
            break;
        /* the champion of the Feather Cup is beaten: Grunty's class opens the first time */
        case 0xAA:
            if (speech_box_update(gFe->speechBox, 1, 0)) {
                if (!is_unlocked(0x6E)) {
                    class_unlock(1);
                    gFe->speech = speech_get(22);
                    speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
                } else {
                    grand_prix_gold_check();
                    gSave.cheatoVisit = 0;
                    gFe->step = STEP_AUTOSAVE;
                }
            }
            break;
#ifdef VERSION_PROTO         /* (the registers show that this case stood here) */
        case 0xD9:
        case 0x108:
            if (speech_box_update(gFe->speechBox, 1, 1))
                gFe->step = STEP_AUTOSAVE;
            break;
#endif
        case 0xD0:
#ifdef VERSION_PROTO
        case 0xD3:
        case 0xD4:
        case 0xD5:
        case 0xD6:
#endif
            if (speech_box_update(gFe->speechBox, 1, 1)) {
                gSave.cheatoVisit = 0;
                gFe->step = STEP_AUTOSAVE;
            }
            break;
        /* a trophy from the Jinjos */
#ifndef VERSION_PROTO
        case 0xD3:
        case 0xD4:
        case 0xD5:
        case 0xD6:
#endif
        case 0xD7:
            if (speech_box_update(gFe->speechBox, 1, 1)) {
                if (!is_unlocked(0x7B)) {
                    unlock_flag_set(0x7B);
                    gSave.noticeFlags |= NOTICE_CHEATO;
                }
                gSave.cheatoVisit = 0;
                gFe->step = STEP_AUTOSAVE;
            }
            break;
#ifndef VERSION_PROTO
        case 0xD9:
        case 0x108:
            if (speech_box_update(gFe->speechBox, 1, 1))
                gFe->step = STEP_AUTOSAVE;
            break;
#endif
        /* Cheato: his shop, between the speeches */
        case 0x100:
        case 0x101:
        case 0x102:
        case 0x103:
        case 0x109:
        case 0x10B:
        case 0x10C:
        case 0x10D:
        case 0x10E:
        case 0x10F:
        case 0x110:
        case 0x111:
        case 0x112:
        case 0x113:
        case 0x114:
        case 0x115:
        case 0x116:
        case 0x117:
        case 0x118:
        case 0x119:
        case 0x11A:
        case 0x11B:
        case 0x11C:
        case 0x11D:
        case 0x11E:
        case 0x11F:
        case 0x120:
#ifndef VERSION_PROTO
        case 0x141:
#endif
            cheato_page_update();
            break;
        /* a jiggy race is won; one speech more when no course of the class is left */
        case 0xEF:
        case 0xFC:
            if (jiggies_complete()) {
                if (speech_box_update(gFe->speechBox, 1, 0)) {
                    if (gGameMode.jiggyClass == 1) {
                        unlock_flag_set(0x94);
                        gFe->speech = speech_get(0x53);
                    } else {
                        unlock_flag_set(0x93);
                        gSave.noticeFlags |= 0x10;
                        gFe->speech = speech_get(0x47);
                    }
                    speech_box_create(gFe->speechBox, gFe->speech->speaker, gFe->speech->text, gFe->speechFrame);
                }
            } else if (speech_box_update(gFe->speechBox, 1, 1)) {
                if (gFe->newJiggies) {
                    gFe->step = STEP_AUTOSAVE;
                } else {
                    if (leaveKind == 3)
                        wipe_start_full(WIPE_SHAPE, 0);
                    gFe->step = STEP_LEAVE;
                }
            }
            break;
        /* "TRADE PAGES?" (speech 96): no fade in */
        case 0x107:
            if (speech_box_update(gFe->speechBox, 0, 1)) {
                if (leaveKind == 3)
                    wipe_start_full(WIPE_SHAPE, 0);
                gFe->step = STEP_LEAVE;
            }
            break;
        default:
            if (speech_box_update(gFe->speechBox, 1, 1)) {
                if (gFe->speech->speaker == SPEAKER_CHEATO)
                    counter_finish(gFe->counter);
                if (gGameMode.gameType == GAME_TYPE_3 && gFe->newJiggies) {
                    gFe->step = STEP_AUTOSAVE;
                } else {
                    if (leaveKind == 3)
                        wipe_start_full(WIPE_SHAPE, 0);
                    gFe->step = STEP_LEAVE;
                }
            }
            break;
        }
        break;
    case STEP_AUTOSAVE:
        if (autosave_screen_update()) {
            if (leaveKind == 3)
                wipe_start_full(WIPE_SHAPE, 0);
            gFe->step = STEP_LEAVE;
        }
        break;
    case STEP_LEAVE:
        if (leaveKind == 3)
            done = wipe_update();
        else
            done = fe_cube_wipe_update();
        break;
    case STEP_BACK:
        done = 1;
        break;
    }

    if (done) {
        piece_free_sprite(gFe->speaker);
        piece_delete(&gFe->speaker, gFe->speaker);
        if (spr_res_is_compressed(gFe->speakerRes))
            spr_res_free(gFe->speakerRes);
        mem_free(gFe->speechBox);
        if (gFe->speech->text == 0xF1 || gFe->speech->text == 0xFE)
            gFe->nextState = 44;
        else
            gFe->nextState = nextState;
        return 1;
    }
    if (piece_seq_once(gFe->speaker, gFe->speakerSeq, 0x38)) {
        gFe->speakerSeq = &gFe->talkSeqs[rand(gFe->talkSeqCount)];
        gFe->speaker->seqPos = 0;
    }
    piece_draw(gFe->speaker, gFe->speakerX, gFe->speakerY, 0);
    switch ((u32)gFe->speech->speaker) {
    case SPEAKER_GRUNTY:
#ifndef VERSION_PROTO
    case SPEAKER_GRUNTY_2:
#endif
        spr_anim_loop(gFe->cauldron, 0x30);
        spr_set_pos(gFe->cauldron, 48, 85, 0);
        break;
    case SPEAKER_JINJO:
        fe_bg_scroll_update();
        break;
    }
    return 0;
}
