#ifndef VOXEL_FRONTEND_H
#define VOXEL_FRONTEND_H

#include "types.h"

struct Racer {
    s8 character;
    s8 plane;
    s8 slot;                    /* start place */
    s8 input;                   /* 1 this console, 2 and up linked, 6 none */
    s8 rank;                    /* 0: first */
    s32 lapsBehind;
    s32 timeBehind;
};

/* What is being played: set by the menus, read by the race set-up */
struct GameMode {
    /* 00 */ s32 mode;          /* 1 GP, 2 quick race, 4 time trial, 8 jiggy, 0x10 debug, 0x20 intro, 0x80 credits */
    /* 04 */ s32 feReturn;
    /* 08 */ u32 state;
    /* 0C */ u32 gameType;
    /* 10 */ s32 lastGameType;  /* mode select: if another one is chosen, the selections start anew; -1 always */
    /* 14 */ u32 gpClass;
    /* 18 */ u32 timeTrialClass;
    /* 1C */ u32 jiggyClass;
    /* 20 */ s32 optionRow;
    /* 24 */ s32 cup;
    /* 28 */ s32 track;
    /* 2C */ s8 chosenChars[4];
    /* 30 */ struct Racer racers[8];
    /* B0 */ s32 plane;
    /* B4 */ u8 points[8];
    /* BC */ u8 jiggyPages;     /* jiggies collected */
    /* BD */ u8 unkBD[3];
    /* C0 */ s32 raceTime;
    /* C4 */ s32 lapTime;
    /* C8 */ s32 lapTimes[5];
    /* DC */ s32 lapCount;
    /* E0 */ u8 localPlace;
    /* E1 */ u8 unkE1;
    /* E2 */ u16 trophy;       /* 0x16 best ... 0x19: metal of the cup just flown */
    /* E4 */ u8 myLinkId;
    /* E5 */ u8 playerCount;
    /* E6 */ s16 racerCount;
    /* E8 */ s32 startPage;     /* or level */
    /* EC */ u32 titleStep;
    /* F0 */ u8 notesLeft[2];   /* red, blue */
    /* F2 */ u8 unkF2[2];
    /* F4 */ u8 linkUnlockFlags[8];
    /* FC */ s16 creditsText;   /* sprite */
    /* FE */ s16 creditsX;
    /* 100 */ s16 creditsY;
    /* 102 */ u16 creditsTimer;
    /* 104 */ u16 creditsFade;  /* 1 text comes, 2 stays, 3 goes */
    /* 106 */ u16 creditsEntry;
    /* 108 */ u8 creditsBg2Off;
    /* 109 */ u8 creditsBg2Change; /* with the next course */
};

struct Save {
    /* 000 */ u8 initialised;
    /* 001 */ u8 loaded;
    /* 002 */ u8 unlockFlags[22];
    /* 018 */ s32 defaultName[3];       /* letter numbers */
    /* 024 */ u8 noticeFlags;
    /* 025 */ u8 unk25;
    /* 026 */ s16 sfxVolume;
    /* 028 */ s16 musicVolume;
    /* 02C */ u32 linkWeapons;   /* option MULTIPLAYER WEAPONS */
    /* 030 */ vu32 invertY;      /* option REVERSE CONTROLS */
    /* 034 */ u32 invertYLink[4]; /* of each player */
    /* 044 */ u8 trophies[10];
    /* 04E */ u8 trophyPlaces[10];
    /* 058 */ u8 rosettePlaces[9];
    /* 061 */ u8 jiggies[16][2];
    /* 081 */ u8 unk81;
    /* 082 */ u16 cheatoPages;
    /* 084 */ s32 raceRecords[16][2];
    /* 104 */ u8 raceRecordNames[16][2][3];
    /* 164 */ s32 lapRecords[16][2];
    /* 1E4 */ u8 lapRecordNames[16][2][3];
    /* 244 */ u8 cheatoVisit;
    /* 245 */ u8 unk245[3];
    /* 248 */ struct Racer racers[8];
    /* 2C8 */ u8 character;     /* 2C8-2F0: the Grand Prix that was left */
    /* 2CC */ s32 cup;
    /* 2D0 */ s32 track;
    /* 2D4 */ u8 courseOrder[16];
    /* 2E4 */ u8 points[8];
    /* 2EC */ u32 gpClass;
    /* 2F0 */ s32 plane;
};

/* A sprite of a menu with its position */
struct FeItem {
    s32 sprite;
    s32 x;
    s32 y;
    u32 flags;
    s32 slideFrom;              /* 0 none, 1 below, 2 above, 3 right, 4 left */
    s32 slideDelay;
};

/* A text on a panel */
struct FeButton {
    struct FeItem text;
    struct FeItem panel;
};

/* A mode of the mode page */
struct FeMode {
    struct FeItem picture;
    struct FeItem shadow;
    struct FeItem text;
    struct FeItem panel;
};

struct FeResultRow {
    struct FeItem name;
    struct FeItem panel;
    struct FeItem icon;
};

/* A picture of the rosette and trophy pages */
struct FePicture {
    s32 sprite;
    s32 x;
    s32 y;
    s32 pingpong;
    s32 speed;
};

struct ShopEntry {
    s32 item;                   /* -1: empty row */
    s32 price;
    s32 sold;
};

struct FePos {
    s32 x;
    s32 y;
};

/* How far a page is; the numbers below are its own, 0 = to be set up */
enum FeStep {
    STEP_LEAVE = 10,            /* on to the next page */
    STEP_BACK,
    STEP_ASK_RETURN             /* "return to the menu?" */
};

struct LinkXfer {
    s32 size;
    s32 pos;                    /* -1: the name is compared first */
    u8 *src;
    u8 *dst[4];
    u8 name[12];
};

struct Fe {
    /* 0000 */ u8 unk0[4];
    /* 0004 */ u16 brightness;
    /* 0006 */ u16 brightnessShown;
    /* 0008 */ u8 unk8[0xC];
    /* 0014 */ s32 nextState;
    /* 0018 */ s32 unk18;       /* only set to 0 */
    /* 001C */ u32 phase;       /* 0 slides in, 1 on, 2 slides out */
    /* 0020 */ enum FeStep step;
    /* 0024 */ s32 stepNew;      /* the step has just begun */
    /* 0028 */ s32 slideTimer;
    /* 002C */ s32 slideX;
    /* 0030 */ s32 slideY;
    /* 0034 */ s32 actionWait[4];
    /* 0044 */ u8 repeat;       /* frames until a held key counts again */
    /* 0048 */ s32 heldSide;    /* LEFT or RIGHT is held */
    /* 004C */ u32 action[4];   /* 1 up, 2 down, 3 left, 4 right, 5 A, 6 START, 7 B, 8 SELECT */
    /* 005C */ u8 phaseNew;
    /* 0060 */ struct FePos scroll[4];
    /* 0080 */ s32 ready;       /* the slide is over */
    /* 0084 */ s32 wipeActive;
    /* 0088 */ s32 wipePos;
    /* 008C */ s32 wipeOpen;
    /* 0090 */ s32 blend;
    /* 0094 */ u32 bgFade;
    /* 0098 */ s32 background;
    /* 009C */ s32 nextBackground;
    /* 00A0 */ u16 speakerSway;      /* Cheato goes up and down */
    /* 00A4 */ s32 soundCue;
    /* 00A8 */ s32 cueHandle;
    /* 00AC */ struct FeItem courseRecords[7];
    /* 0154 */ struct FeItem cupRecords[4];
    /* 01B4 */ u8 newRaceRecord;
    /* 01B5 */ u8 newLapRecord;
    /* 01B6 */ u8 newJiggies;
    /* 01B7 */ u8 bestLap;
    /* 01B8 */ struct FeItem resultsPanel;     /* also of the time sheet */
    /* 01D0 */ s8 blink;            /* negative: hidden */
    /* 01D1 */ u8 unk1D1[3];
    /* 01D4 */ s32 counter;     /* Cheato pages being paid */
    /* 01D8 */ u8 paletteWait;
    /* 01DC */ s32 wipeStarted; /* set by wipe_start_full */
    /* 01E0 */ struct FeItem modeNew[5];
    /* 0258 */ s32 windowFlags;
    /* 025C */ void *windows[2];
    /* 0264 */ u8 pulse;
    /* 0268 */ s32 titleArrows[2];      /* sprites */
    /* 0270 */ struct FeButton title;
    /* 02A0 */ s32 titleShown;
    /* 02A4 */ u8 footerShown;
    /* 02A5 */ u8 unk2A5[3];
    /* 02A8 */ struct SpeechBox *speechBox;
    /* 02AC */ struct WinFrame *speechFrame;
    /* 02B0 */ struct FeButton footer;
    /* 02E0 */ struct FeButton options[7];
    /* 0430 */ struct FeButton optionLanguage;
    /* 0460 */ struct FeButton optionWeapons[2];    /* on, off */
    /* 04C0 */ struct FeButton optionVolumes[2];
    /* 0520 */ struct FeButton optionReverse[2];    /* on, off */
    /* 0580 */ struct FeButton optionName;
    /* 05B0 */ s32 optionShown;
    /* 05B4 */ struct FeButton confirmText;
    /* 05E4 */ struct FeButton confirmYes;
    /* 0614 */ struct FeButton confirmNo;
    /* 0644 */ s32 confirmChoice;       /* 1: YES */
    /* 0648 */ struct FeButton savePicture;
    /* 0678 */ struct FeButton saveCup;
    /* 06A8 */ struct FeButton saveCourse;
    /* 06D8 */ struct FeItem saveCharacter;
    /* 06F0 */ struct FeButton saveRace;
    /* 0720 */ struct FeButton characters[9];
    /* 08D0 */ struct FeItem charCursors[4];
    /* 0930 */ struct FeButton charName;
    /* 0960 */ s32 charChanged[4];
    /* 0970 */ struct FeItem ratingBox;
    /* 0988 */ s32 ratingBoxY;          /* where the box is moving to */
    /* 098C */ struct FeItem ratings[3][6];
    /* 0B3C */ struct FeItem ratingHint;
    /* 0B54 */ u32 charChosen[4];           /* 1 its animation plays, 2 done */
    /* 0B64 */ struct FeButton classIcons[4];
    /* 0C24 */ struct FeButton className;
    /* 0C54 */ struct FeItem classCursor;
    /* 0C6C */ s32 classChanged;
    /* 0C70 */ struct FeButton planes[3];
    /* 0D00 */ struct FeButton planeName;
    /* 0D30 */ struct FeItem planeCursor;
    /* 0D48 */ s32 planeChanged;
    /* 0D4C */ struct FeResultRow cups[4];
    /* 0E6C */ s16 cupScale[4];
    /* 0E74 */ s32 cupOpponentShown;
    /* 0E78 */ struct FeButton cupPictures[2];      /* the trophy or emblem, the boss */
    /* 0ED8 */ s32 cupOpponentLoop;
    /* 0EDC */ s32 cupOpponentSpeed;
    /* 0EE0 */ s32 unkEE0;
    /* 0EE4 */ struct FeButton trackTitle;
    /* 0F14 */ struct FeButton tracks[4];
    /* 0FD4 */ struct FeButton trackJiggies[6];
    /* 10F4 */ struct Piece *speakerPieces;
    /* 10F8 */ const struct PieceSeq *speakerSeq;
    /* 10FC */ s32 speakerSprite;       /* second one of Grunty */
    /* 1100 */ const struct Speech *speech;
    /* 1104 */ s32 speakerRes;
    /* 1108 */ s32 speakerX;
    /* 110C */ s32 speakerY;
    /* 1110 */ const struct PieceSeq *speakerSeqs;
    /* 1114 */ s32 speakerSeqCount;
    /* 1118 */ struct FeItem titleLogo;
    /* 1130 */ struct FeButton titleRows[3];
    /* 11C0 */ s32 titleRow;
    /* 11C4 */ s16 nameWheel[39];       /* letter sprites */
    /* 1214 */ s32 nameLetters[3];
    /* 1220 */ struct FeItem nameSprites[3];
    /* 1268 */ s32 nameWheelLetter;
    /* 126C */ s32 nameLetterPos;
    /* 1270 */ struct FeItem nameCursor;
    /* 1288 */ s16 nameWheelTurn;       /* 8.8, on its way to 0 */
    /* 128A */ u8 namePaletteWait;
    /* 128C */ struct FeMode modes[5];
    /* 146C */ s32 modeFrom;            /* the one left last */
    /* 1470 */ s32 modeCount;
    /* 1474 */ s32 returnState;
    /* 1478 */ struct FeResultRow resultRows[8];
    /* 16B8 */ u8 unk16B8[0x48];
    /* 1700 */ struct FeButton resultPoints[8];
    /* 1880 */ u8 unk1880[0x30];
    /* 18B0 */ s32 resultPart;          /* 0 times, 1 points of the race, 2 of the cup, 3 over */
    /* 18B4 */ s32 resultsWindow;
    /* 18B8 */ u8 unk18B8[0x18D8 - 0x18B8];
    /* 18D8 */ s32 cupFinished;
    /* 18DC */ struct FeItem rosettePicture;    /* trophy or rosette just won */
    /* 18F4 */ u16 rosetteColours[0x20];
    /* 1934 */ s32 rosette;             /* trophy or rosette number */
    /* 1938 */ u8 rosetteShown;         /* a rosette, not a trophy */
    /* 193C */ struct FeButton rosetteText;
    /* 196C */ struct FeButton flyer;   /* character and plane going round the picture */
    /* 199C */ u32 flyerStep;           /* 0 to the right behind, 1 waits, 2 to the left in front, 3 waits */
    /* 19A0 */ s32 flyerWait;
    /* 19A4 */ u8 flyerRoll;
    /* 19A8 */ s32 flyerSound;
    /* 19AC */ s32 flyerVolume;
    /* 19B0 */ s32 flyerPitch;
    /* 19B4 */ struct FeItem lapNames[3];
    /* 19FC */ struct FeItem lapTimes[3];
    /* 1A44 */ struct FeItem totalName;
    /* 1A5C */ struct FeItem totalTime;
    /* 1A74 */ u8 pagesWon;
    /* 1A76 */ s16 multiFace;
    /* 1A78 */ u8 rosetteOn[9];
    /* 1A84 */ struct FeItem rosettes[9];
    /* 1B5C */ u8 trophyOn[10];
    /* 1B68 */ struct FeItem trophies[10];
    /* 1C58 */ struct FeItem sparkles[10][2];
    /* 1E38 */ u8 sparkleBack[10][2];
    /* 1E4C */ struct FeItem walker;    /* 24.8; sprite 0xCA of the trophy page */
    /* 1E64 */ u32 walkerStep;          /* 0 walks, 1 turns, 2 turns back */
    /* 1E68 */ s32 walkerTarget;
    /* 1E6C */ u8 shopAsking;           /* BUY or CANCEL? */
    /* 1E70 */ struct FeItem shopRows[4][3];
    /* 1F90 */ struct FeItem shopPanel;
    /* 1FA8 */ s8 shopRow;              /* of the cursor, 0-3 */
    /* 1FAC */ struct ShopEntry shopList[22];
    /* 20B4 */ u8 shopCount;
    /* 20B5 */ s8 shopFirst;
    /* 20B6 */ u16 pagesBefore;
    /* 20B8 */ struct FeItem shopArrowUp;
    /* 20D0 */ struct FeItem shopArrowDown;
    /* 20E8 */ struct LinkXfer linkXfer;
    /* 2110 */ u8 linkFlags[4][8];      /* of each player */
    /* 2130 */ s32 autosaveStep;
    /* 2134 */ struct FeButton autosaveText;
};

/* What someone says: gSpeeches, gShopItemSpeeches */
struct Speech {
    s32 speaker;                /* 0 Bottles, 1 Cheato, 2 Grunty, 3 Jinjo */
    s32 text;
};

/* gMenuStates */
struct FeState {
    s32 (*update)(void);
    s32 backState;
};

/* A menu or other page */
struct PageRecord {
    u8 unk0[4];
    const u8 *name;
    u8 unk8[2];
    u16 collision;
    u16 objectList;
    s16 waypoints;
    u8 unk10[0x54];
};

struct LevelRecord {
    u8 unk0[4];
    const u8 *name;
    u8 unk8[6];
    u16 collision;
    u16 objectList;
    u16 waypoints;
    u16 ceiling;
    u8 unk16[0xC];
    u16 cameraSpeed;
};

struct BgSystem {
    u8 unk0[6];
    s16 page;
    u8 unk8[0x4C];
    struct {
        s32 x;
        s32 y;
        u8 unk8[0x4C];
    } layers[4];
};

extern struct GameMode gGameMode;
extern struct Save gSaveData;
extern struct Fe *gMenuState;
extern struct BgSystem *gBgSystem;
extern const struct PageRecord gPageRecords[];
extern const s32 gFirstLevel;
extern const struct LevelRecord gLevelRecords[];
extern u8 gLinkActive;
extern s16 gTextWidth;
extern const struct FeState gMenuStates[];

extern u32 tt_class_index(void);
extern void race_points_clear(void);
extern s32 wrap_range(s32 value, s32 lo, s32 hi);
extern void page_open(s32 page);
extern void page_music_play(s32 page);
extern s32 level_is_playable(s32 level);
extern const struct LevelRecord *level_get_record(s32 level);
extern void fe_bg_scroll_reset(void);
extern void fe_bg_blend_apply(void);
extern void fe_bg_blend_init(s32 background, s32 next);
extern void fe_windows_close(void);
extern s32 fe_window_wipe(void);
extern s32 fe_cube_wipe_cover(void);
extern void fe_item_draw(struct FeItem *item);
extern void fe_item_draw2(struct FeButton *item);
extern void fe_time_sprite(struct FeItem *item, u32 kind);
extern void stats_name_text(struct FeItem *item, s32 lap);
extern void stats_cup_text(struct FeItem *item, u32 kind);
extern s32 course_text_id_get(void);
extern void fe_item_draw3(struct FeResultRow *item);
extern void fe_bg_scroll_update(void);
extern void fe_goto_state(s32 state);
extern void fe_open_page(s32 page);
extern void menu_set_background(s32 background, s32 next);
extern void menu_draw_title(s32 text, s32 textFrom, s32 panelFrom, s32 delay);
extern s32 fe_slide_in(void);
extern s32 fe_slide_out(u32 time, s32 unused);
extern s32 fe_leave_wipe_update(u32 kind);
extern s32 fe_cube_wipe_uncover(void);
extern void wipe_start_full(s32 shape, s32 direction);
extern s32 class_is_unlocked(u32 class);
extern void cup_records_draw(void);
extern void course_records_draw(s32 hideLast);
extern void text_sprite_wave_on(s16 sprite);
extern void text_sprite_wave_off(s16 sprite);
extern s16 text_create_line(s32 text, s32 line, s32 flags);
extern void sprite_set_palette(s32 sprite, s32 palette);
extern void sprite_set_anim(s32 sprite, s32 anim, s32 a2);
extern void sprite_set_scale(s32 sprite, s32 x, s32 y, s32 angle);
extern void sprite_set_frame(s32 sprite, s32 frame);
extern void sprite_step_anim(s32 sprite, s32 speed);
extern void sprite_anim_pingpong(s32 sprite, s32 speed);
extern void charsel_name_update(s32 replace);

extern s32 save_store_safe(void);
extern s32 speech_update(s32 speech, s32 nextState, s32 leaveKind);
extern s32 menu_character_select(s32 nextState, s32 leaveKind);
extern s32 planesel_update(s32 nextState, s32 leaveKind);
extern s32 classsel_update(u32 *choice, s32 nextState, s32 leaveKind);
extern s32 cupsel_update(s32 nextState, s32 leaveKind);
extern s32 tracksel_update(s32 nextState, s32 leaveKind);
extern s32 confirm_update(s32 title, s32 question, s32 yesState, s32 noState);
extern s32 name_entry_update(s32 nextState);
extern s32 rosette_page_update(s32 nextState, s32 rosette);
extern s32 results_update(void);
extern s32 race_start(s32 next);
extern s32 autosave_screen_update(void);
extern void selection_reset(void);
extern void save_defaults(void);
extern void game_state_reset(s32 keepSelection);
extern s32 gp_result_speech_id(void);
extern s32 rand_range(s32 lo, s32 hi);

extern s32 unlock_flag_test(s32 flag);
extern void save_flag_set(s32 flag);
extern void save_flag_clear(s32 flag);

extern s32 rand(s32 n);
extern void *heap_alloc(s32 size, u8 flags);
extern s32 heap_free(void *p);
extern void str_format(u8 *dst, const u8 *fmt, ...);
extern s32 time_to_frames(const void *time);
extern void format_time(u8 *dst, s32 frames, s32 mode);
extern s16 text_create_by_id(s32 text, s32 flags);
extern s16 text_create(const char *str, s32 flags);
extern s32 sprite_create(s16 resource);
extern void sprite_destroy(s32 sprite);
extern void sprite_set_layer(s32 sprite, s32 layer, s32 a2);
extern void sprite_draw_at(s32 sprite, s32 x, s32 y, u32 flags);
extern s32 sprite_gfx_is_compressed(s32 resource);
extern s32 sprite_gfx_is_loaded(s32 resource);
extern void sprite_gfx_load(s32 resource);
extern void sprite_res_set_shared(s32 resource);
extern s16 panel_sprite_by_width(s32 width);
extern s16 title_panel_sprite_by_width(s32 width);
extern void blend_lerp(s32 a0, s32 a1, s32 a2, s32 a3, s32 t);
extern void blend_set_mode(s32 mode);
extern void blend_set_first(s32 a0, s32 a1);
extern void blend_set_second(s32 a0, s32 a1);
extern void bg_free(void);
extern void pal_bg_set_brightness(s32 brightness, u16 mask);
extern void pal_obj_set_brightness(s32 brightness);
extern void pal_obj_mark_dirty(void);
extern void camera_set_xy(s32 x, s32 y);
extern void camera_set_mode2(s32 mode);
extern void camera2d_start(s32 a0);
extern void win_open(void);
extern void *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom);
extern void win_erase(void *window);
extern void wipe_start(s32 shape, s32 direction);
extern s32 wipe_update(void);

#endif
