#ifndef FRONTEND_H
#define FRONTEND_H

#include "types.h"
#include "ids.h"

struct Racer {
    s8 character;
    s8 plane;                   /* only the voxel prototype has planes to choose; -1 */
    s8 slot;
    u8 input;                   /* 1 this console, 2 and up linked, 6 none (voxel prototype) */
    s8 place;                   /* in the last race, 0 first */
    u8 unk5[3];
    s32 finished;               /* 8 */
    s32 behind;                 /* 0xC: time behind the winner */
};

/* An enum and not an s32: classsel_update needs GCC to know that it is another type */
enum Cup {
    CUP_0,
    CUP_1,
    CUP_2,
    CUP_3
};

/* Fe.soundCue. An enum and not an s32: shop_update needs GCC to know that it is another type (prototype) */
enum SoundCue {
#ifdef VERSION_PROTO
    CUE_MOVE = 1,
    CUE_BACK = 5
#else
    CUE_BACK = 4,
    CUE_MOVE = 20
#endif
};

enum PlaneClass {
    PLANE_CLASS_1,
    PLANE_CLASS_2,
    PLANE_CLASS_3,
    PLANE_CLASS_4
};

/* The same here: state_01_mode_select, fe_init */
enum RaceReturn {
    RETURN_NONE,
    RETURN_WON,
    RETURN_LOST,
    RETURN_QUIT
};

/* Rows of the mode select page; the link page has the first four */
enum GameType {
    GAME_TYPE_0,
    GAME_TYPE_1,
    GAME_TYPE_2,
    GAME_TYPE_3,
    GAME_TYPE_4,
    GAME_TYPE_5
};

/* What is being played: set by the menus, read by the race set-up */
struct GameMode {
    s32 mode;                   /* 1 GP, 2 quick race, 4 time trial, 8 jiggy, 0x100 dogfight */
    enum RaceReturn feReturn;
    s32 state;
    enum GameType gameType;
    enum PlaneClass gpClass;    /* 0x10 */
    enum PlaneClass timeTrialClass;
    enum PlaneClass jiggyClass;
    enum Cup cup;
    s32 track;                  /* 0x20 */
    s32 ghostCourse;            /* course of the time trial ghost, -1 none */
    s32 ghostCharacter;
    s8 chosenChars[4];
    struct Racer racers[8];     /* 0x30 */
    u8 points[8];               /* 0xB0 */
    u8 jiggyPages;              /* 0xB8 */
    u8 notes;
    u8 unkBA[2];
    s32 raceTime;               /* 0xBC */
    s32 bestRaceTime;
    s32 raceTime2;              /* 0xC4 */
    s32 lapTimes[3];
    s32 lapCount;
    u8 localPlace;              /* 0xD8 */
    u8 unkD9;
    s16 trophy;
    u8 myLinkId;
    u8 playerCount;
    s16 racerCount;
    s32 startPage;              /* 0xE0 */
    u8 linkUnlockFlags[9];
    u8 unkED;
    s16 creditsSprite;          /* 0xEE: the text shown, -1 none */
    s16 creditsX;
    s16 creditsY;
    u16 creditsTimer;
    u16 creditsFade;            /* 0 wait, 1 in, 2 shown, 3 out */
    u16 creditsStep;            /* of gCreditsScript */
    u8 creditsShift;
    u8 creditsShiftChange;
};

struct Save {
    u8 initialised;
    u8 loaded;
    u8 unlockFlags[22];
    s32 defaultName[3];         /* 0x18: letter numbers */
    u8 noticeFlags;
    u8 unk25;
    s16 sfxVolume;
    s16 musicVolume;
    u8 unk2A[2];
    u32 randSeed;               /* 0x2C */
    u32 randSeedLink;
    u8 trophies[10];            /* 0x34 */
    u8 trophyPlaces[10];
#ifdef VERSION_PROTO
    u8 rosettePlaces[ROSETTES];
    u8 jiggies[33];
#else
    u8 rosettePlaces[ROSETTES];
    u8 jiggies[32];             /* 0x52: course * 2 + class, like the records */
#endif
    u16 cheatoPages;            /* 0x72 */
    s32 raceRecords[32];     /* 0x74 */
    u8 raceRecordNames[16 * 2 * 3];
    s32 lapRecords[32];      /* 0x154 */
    u8 lapRecordNames[16 * 2 * 3];
    s32 highestCourse;          /* 0x234 */
    u32 linkHighestCourse[4];
    u8 cheatoVisit;             /* 0x248 */
    u8 unk249[3];
    struct Racer racers[8];     /* 0x24C */
    u8 gpCharacter;             /* 0x2CC: the saved GP */
    u8 unk2CD[3];
    enum Cup gpCup;             /* 0x2D0 */
    s32 gpTrack;
    u8 courseOrder[16];         /* 0x2D8 */
    u8 gpPoints[8];             /* 0x2E8 */
    enum PlaneClass gpClass;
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

struct FeResultRow {
    struct FeItem name;
    struct FeItem panel;
    struct FeItem icon;
};

struct FePos {
    s32 x;
    s32 y;
};

/* The prototype has no PHOTO ALBUM */
#ifdef VERSION_PROTO
#define SHOP_ITEMS 20
#else
#define SHOP_ITEMS 21
#endif

/* gSpeeches: who speaks and what */
struct Speech {
    s32 speaker;                /* 0 Bottles, 1 Cheato, 2 and 3 Grunty, 4 Jinjo */
    s32 text;
};

struct ShopEntry {
    s32 item;
    s32 price;
    s32 sold;
};

/* An object of the front end's own list (feobj_*.c), positions in 1/256 pixel */
struct Counter;
struct ShopNotice;
struct SpeechBox;
struct WinFrame;
struct Piece;
struct PieceSeq;

/* How far a page is; the numbers below are its own, 0 = to be set up */
enum FeStep {
#ifdef VERSION_PROTO
    STEP_LEAVE = 10,            /* on to the next page */
#else
    STEP_LEAVE = 11,
#endif
    STEP_BACK,
    STEP_ASK_RETURN             /* "return to the menu?" */
};

/* Offsets of the usa build; the prototype has less in it */
struct CupRow {
    struct FeItem pad;
    struct FeItem panel;
    struct FeItem name;
};

struct Fe {
    u8 unk0[4];
    u16 brightness;
    u16 brightnessShown;        /* the last one that was set */
    u8 unk8[0x14 - 8];
    s16 bgTint;                 /* 0x14: the last 16 colours of background 3, 0 first set, 0x100 second */
    u16 bgColors[16][3];
    u16 bgColors2[16][3];       /* 0x76 */
    u8 unkD6[2];
    s32 nextState;              /* 0xD8 */
    s32 unkDC;                  /* only set to 0 */
    u32 phase;
    enum FeStep step;
#ifndef VERSION_PROTO
    u8 unkE8[4];
#endif
    s32 stepNew;                /* 0xEC: the step has just begun */
    s32 slideTimer;             /* 0xF0 */
    s32 slideX;
    s32 slideY;
    s32 actionWait[4];          /* 0xFC: frames until the held key of each player repeats */
    u8 actionRepeat;            /* 0x10C: frames until a held direction counts again */
    s32 heldSide;               /* 0x110: 0x10 right or 0x20 left is held */
    u32 action[4];              /* 0x114: 1 up, 2 down, 3 left, 4 right, 5 A, 6 START, 7 B, 8 SELECT */
    u8 phaseNew;                /* 0x124: the phase has just begun */
    u8 unk125[3];
    struct FePos scroll[4];     /* 0x128 */
    s32 keysOn;                 /* 0x148: 0 while a page slides in or out, no key counts */
    s32 wipeActive;             /* 0x14C */
    s32 wipePos;
    s32 wipeOpen;
    s32 blend;                  /* 0x158 */
    s32 bgFade;
    u32 background;             /* 0x160 */
    s32 nextBackground;
    u16 speakerSway;            /* 0x168: angle, for the height of Cheato */
    u8 unk16A[2];
    enum SoundCue soundCue;     /* 0x16C */
    s32 cueSound;               /* handle of the sound played last for a soundCue */
    struct FeItem courseRecords[7];     /* 0x174 */
    struct FeItem cupRecords[4];        /* 0x21C */
    u8 newRaceRecord;           /* 0x27C */
    u8 newLapRecord;
    u8 newJiggies;
    u8 bestLap;
    struct FeItem backdrop;     /* 0x280: behind the results and the time sheet */
    s8 blinkTimer;              /* 0x298 */
    u8 unk299[3];
    struct Counter *counter;     /* 0x29C */
    struct ShopNotice *shopNotice;      /* 0x2A0 */
    u8 paletteWait;             /* 0x2A4 */
    s32 keepWindow;             /* the next page does not switch window 0 off */
#ifdef VERSION_PROTO
    s32 wipeStarted;            /* set by wipe_start_full */
#endif
    struct FeItem modeNotices[6];       /* 0x2AC */
    s32 windowFlags;            /* 0x33C */
    void *windows[2];           /* 0x340 */
    u8 pulse;                   /* 0x348: of a scale that pulses */
    u8 unk349[3];
    s32 titleCursors[2];        /* 0x34C: left and right of the chosen row */
    struct FeButton title;      /* 0x354 */
    s32 titleShown;
    u8 footerShown;             /* 0x388 */
    u8 unk389[3];
    struct SpeechBox *speechBox;        /* 0x38C */
    struct WinFrame *speechFrame;       /* its window, for the next speech */
    struct FeButton footer;     /* 0x394 */
    u32 optionChoice;           /* 0x3C4 */
    struct FeButton options[5]; /* 0x3C8 */
    struct FeButton languageName;       /* 0x4B8 */
    struct FeButton musicBar;   /* 0x4E8 */
    struct FeButton sfxBar;
    struct FeButton playerName; /* 0x548 */
    s32 optionShown;            /* 0x578: row that has the light panel, -1 none */
    struct FeButton confirmText;        /* 0x57C */
    struct FeButton confirmYes;
    struct FeButton confirmNo;
    s32 yesChosen;              /* 0x60C: of confirm_update */
    struct FeButton savedPicture;       /* 0x610: page of the saved GP */
    struct FeButton savedCup;   /* 0x640 */
    struct FeButton savedCourse;
    struct FeItem savedPlayer;  /* 0x6A0 */
    struct FeButton savedRace;  /* 0x6B8 */
    struct FeButton charIcons[9];       /* 0x6E8 */
    struct FeItem charCursors[4];       /* 0x898 */
    struct FeItem charName;     /* 0x8F8 */
    struct FeItem charNamePanel;
    s32 charChanged[4];         /* 0x928 */
    struct FeItem charStatPanel;        /* 0x938 */
    struct FeItem charStats[3][6];      /* 0x950: speed and so on, 3 icons each are used */
    u32 charStates[4];          /* 0xB00: 0 choosing, 1 its animation runs, 2 chosen */
    struct FeButton classIcons[4];      /* 0xB10 */
    struct FeButton className;  /* 0xBD0 */
    struct FeItem classCursor;  /* 0xC00 */
    s32 classChanged;           /* 0xC18 */
    struct CupRow cupRows[4];   /* 0xC1C */
    struct FeItem cupBadges[4]; /* 0xD3C: won */
    s16 cupScales[4];           /* 0xD9C */
    s32 cupOpponentShown;       /* 0xDA4 */
    struct FeButton cupPictures[2];     /* 0xDA8: trophy or emblem, opponent */
    s32 cupOpponentLoop;        /* 0xE08 */
    s32 cupOpponentSpeed;
    u8 unkE10[4];
#ifndef VERSION_PROTO
    s32 trackWipe;              /* track select opens with a wipe */
#endif
    struct FeButton trackTitle; /* 0xE18: cup name on track select */
    struct FeButton battleMaps[4];      /* 0xE48 */
    struct FeButton trackJiggies[6];    /* 0xF08 */
    struct Piece *speaker;      /* 0x1028: the one who speaks (speech_update) */
    struct PieceSeq *speakerSeq;
    s32 cauldron;               /* 0x1030: a second sprite for Grunty, else -1 */
    const struct Speech *speech;        /* 0x1034 */
    s32 speakerRes;
    s32 speakerX;
    s32 speakerY;               /* 0x1040 */
    struct PieceSeq *talkSeqs;  /* one is chosen at random again and again */
    s32 talkSeqCount;
    u8 unk104C[4];
    struct FeItem titlePicture; /* 0x1050 */
    struct FeButton titleRows[3];
    s32 titleChoice;            /* 0x10F8 */
#ifdef VERSION_PROTO
    s16 nameWheel[40];
    s32 nameLetters[3];         /* 0x1150, 0x114C here */
#else
    s16 nameWheel[41];          /* 0x10FC: letter sprites, -1 when not to be seen */
    s32 nameLetters[4];         /* 0x1150: the last one is where the wheel stands on END */
#endif
    struct FeItem nameItems[3]; /* 0x1160 */
    s32 nameLetter;             /* 0x11A8: letter on top of the wheel */
    s32 namePosition;           /* which of the 3 is being chosen, 3 END */
    struct FeItem nameCursor;   /* 0x11B0 */
    s16 nameWheelTurn;          /* 0x11C8: 1/256 angle */
    u8 nameColourWait;
    struct FeButton modes[6];   /* 0x11CC */
    struct FeButton modeName;   /* 0x12EC */
    s32 previousMode;           /* 0x131C */
    s32 modeCount;              /* 0x1320 */
    s32 returnState;            /* 0x1324 */
    struct FeResultRow resultRows[8];   /* 0x1328 */
    u8 unk1568[0x15B0 - 0x1568];
    struct FeButton resultPoints[8];    /* 0x15B0 */
    u8 unk1730[0x1760 - 0x1730];
    struct FeItem resultPlayers[4];     /* 0x1760 */
    s32 resultPart;             /* 0x17C0: 0 places, 1 points of this race, 2 all points, 3 the end */
    s32 backdropShown;          /* 0x17C4: on the results page */
    u8 unk17C8[0x17E8 - 0x17C8];
    s32 cupFinished;            /* 0x17E8 */
#ifndef VERSION_PROTO
    u8 resultPlaces[8];         /* 0x17EC: row of each racer */
    s8 winChars[4];             /* 0x17F4: characters of the first three */
#endif
    struct FeItem winRacers[3]; /* 0x17F8 */
    struct FeItem confetti[35]; /* 0x1840: on the win page */
    struct FePos confettiSpeeds[35];    /* 0x1B88 */
    s32 confettiAnimSpeeds[35]; /* 0x1CA0 */
    s32 winTimer;               /* 0x1D2C */
#ifndef VERSION_PROTO
    s32 cheerWait[3];           /* 0x1D30 */
#endif
    struct FeItem rosettePicture;       /* 0x1D3C: a rosette or trophy was won */
    u16 rosetteColours[32];     /* 0x1D54 */
    s32 rosette;                /* 0x1D94 */
    u8 rosetteShown;            /* 0x1D98: the picture is a rosette, not a trophy */
    struct FeButton rosetteText;        /* 0x1D9C */
    struct FeItem flyer;        /* 0x1DCC: the character flies past */
    s32 flyerStep;              /* 0x1DE4: 0 to the right, 1 wait, 2 to the left, 3 wait */
    s32 flyerWait;
    u8 unk1DEC;                 /* only set to 0 */
    s32 flyerSound;             /* 0x1DF0 */
    s32 flyerVolume;
    s32 flyerPitch;
    struct FeResultRow finalRows[4];    /* 0x1DFC */
    struct {
        u8 myRow[1];            /* the row of finalRows with the own player */
        u8 count;
        u8 ids[4];
    } battleMapList;            /* 0x1F1C */
#ifdef VERSION_PROTO
    struct FeItem lapNames[3];  /* 0x1F24: the time sheet */
    struct FeItem lapTimes[3];
    struct FeItem totalName;    /* 0x1FB4 */
    struct FeItem totalTime;
    u8 pagesWon;
    s16 mapPicture;             /* 0x1FE6 */
    s32 resultWait;
    u8 resultPlace;             /* 0x1FEC: place shown now */
    struct FeButton placeName;  /* 0x1FF0 */
    struct FeItem placeIcon;
    struct FeButton placeNumber;        /* 0x2038 */
    u8 rosettesShown[9];         /* 0x2068, 0x2044 here */
    struct FeItem rosettes[9];  /* 0x2050 here */
    u8 trophiesShown[10];
    struct FeItem trophies[10]; /* 0x2134 */
    struct FeItem sparkles[10][2];
    u8 sparkleBack[10][2];      /* 0x2404: plays backwards */
    struct FeItem walker;       /* 0x2418: positions in 1/256 pixel */
    struct FeResultRow bubble;  /* 0x2430 */
    s32 walkerStep;             /* 0x2478 */
    s32 walkerTarget;
    u16 walkerWait;             /* 0x2480 */
    u8 walks;                   /* until the walker comes to the middle and speaks */
    u8 shopAsking;
#else
    struct FeItem lapNames[3];  /* 0x1F24: the time sheet */
    struct FeItem lapTimes[3];
    struct FeItem totalName;    /* 0x1FB4 */
    struct FeItem totalTime;
    u8 pagesWon;                /* 0x1FE4 */
    s16 mapPicture;             /* 0x1FE6 */
    s32 resultWait;
    u8 resultPlace;             /* 0x1FEC: place shown now */
    struct FeButton placeName;  /* 0x1FF0 */
    struct FeItem placeIcon;
    struct FeButton placeNumber;        /* 0x2038 */
    u8 rosettesShown[10];        /* 0x2068 */
    struct FeItem rosettes[10]; /* 0x2074 */
    u8 trophiesShown[10];         /* 0x2164 */
    struct FeItem trophies[10]; /* 0x2170 */
    struct FeItem sparkles[10][2];      /* 0x2260 */
    u8 sparkleBack[10][2];      /* 0x2440: plays backwards */
    struct FeItem walker;       /* 0x2454: positions in 1/256 pixel */
    struct FeResultRow bubble;  /* 0x246C: a mark, the balloon and its text */
    s32 walkerStep;             /* 0x24B4 */
    s32 walkerTarget;
    u16 walkerWait;             /* 0x24BC */
    struct FeButton trophyText; /* 0x24C0 */
    struct FeItem trophyCursor; /* 0x24F0: positions in 1/256 pixel */
    s32 cursorSpeedX;           /* 0x2508 */
    s32 cursorSpeedY;
    u8 trophyEgg;               /* 0x2510: the cursor is on the last rosette */
    u8 shopAsking;              /* 0x2511: "buy it?" */
    u8 shopWait;                /* frames without keys */
#endif
    struct FeItem shopRows[4][3];       /* 0x2514 */
    struct FeItem shopPanel;    /* 0x2634 */
    s8 shopRow;                 /* 0x264C */
    struct ShopEntry shopList[SHOP_ITEMS];      /* 0x2650 */
    u8 shopCount;               /* 0x274C */
    s8 shopFirst;
    u16 pagesBefore;            /* 0x274E */
    struct FeItem shopArrowUp;  /* 0x2750 */
    struct FeItem shopArrowDown;
    s32 linkXfer[10];           /* 0x2780: struct LinkXfer */
    u8 linkFlags[4][12];        /* 0x27A8 */
    s32 linkWait;
#ifndef VERSION_PROTO
    u8 linkBusy;                /* 0x27DC */
    u8 unk27DD[3];
#endif
    s32 autosaveStep;           /* 0x27E0 */
    struct FeButton autosaveText;
#ifndef VERSION_PROTO
    struct FeItem autosavePanel2;       /* 0x2814: Europe, for the second line in French */
    s32 galleryPage;            /* 0x282C */
    struct FeItem galleryLeft;  /* 0x2830: arrows */
    struct FeItem galleryRight; /* 0x2848 */
    struct FeButton galleryNumber;      /* 0x2860 */
    struct FeItem gallerySprites[2];    /* 0x2890 */
    u8 gallerySpriteCount;      /* 0x28C0 */
    u8 galleryBitmap;           /* 0x28C1: the page is a picture in mode 4 */
#endif
};

/* gFeStates */
struct FeState {
    s32 (*update)(void);
    s32 backState;
};

struct BgSystem {
    u8 unk0[6];
    s16 page;
};

extern struct GameMode gGameMode;
extern struct Save gSave;
extern struct Fe *gFe;
extern struct BgSystem *gBgSystem;
extern u8 gLinkMode;
extern u8 gLinkSafeDma;
extern s32 gNextMode;
extern s16 gCoursePage;
extern s16 gCurrentPage;
extern u32 gFrameCounter;
extern s16 gTextWidth;
extern s16 gTextHeight;
extern const struct FeState gFeStates[73];

/* fe_*.c, records.c, shop.c */
extern u32 fe_get_mode_class(void);
extern void race_points_clear(void);
extern s32 wrap_range(s32 value, s32 lo, s32 hi);
extern void fe_page_load(s32 page);
extern void fe_bg_scroll_reset(void);
extern void fe_bg_blend_apply(void);
#ifdef VERSION_PROTO
extern void fe_bg_blend_init(s32 background, s32 next);
#else
extern void fe_bg_blend_init(void);
#endif
extern void fe_goto_state(s32 state);
extern s32 fe_window_wipe(void);
extern s32 fe_cube_wipe_update(void);
extern void fe_item_draw(struct FeItem *item);
extern void fe_item_draw2(struct FeButton *item);
extern s32 track_name_text_get(s32 track);
extern void fe_time_sprite(struct FeItem *item, s32 kind);
extern void stats_name_text(struct FeItem *item, s32 lap);
extern s32 save_store_safe(void);
extern s32 tt_wins_count(s32 cup);
extern s32 tt_lap_wins_count(s32 cup);
extern s32 jc_wins_count(s32 cup);
extern void stats_cup_text(struct FeItem *item, u32 kind);
extern s32 autosave_screen_update(void);
extern void selection_reset(void);
extern void game_state_reset(s32 keepMode);
extern void local_place_get(void);
extern struct Counter *counter_pay(s32 type, s32 amount, s32 stay);
extern s32 gp_result_speech_get(void);
extern void trophy_store(s32 trophy);
extern void grand_prix_gold_check(void);
extern void results_order_sort(void);
extern void fe_item_draw3(struct FeResultRow *item);
extern s32 all_times_beaten(s32 bottles);
extern void shop_row_create(s32 row);
extern s32 shop_item_text_get(void);

/* Shared screens */
extern s32 results_update(void);
extern s32 name_entry_update(s32 nextState);
extern s32 speech_update(s32 speech, s32 nextState, s32 leaveKind);
extern s32 rosette_page_update(s32 nextState, s32 rosette);
extern s32 win_page_update(s32 page, s32 nextState, s32 a2, s32 a3);
extern s32 charsel_update(s32 nextState, s32 leaveKind);
extern s32 classsel_update(enum PlaneClass *choice, s32 nextState, s32 leaveKind);
extern s32 cupsel_update(s32 nextState, s32 leaveKind);
extern s32 tracksel_update(s32 nextState, s32 leaveKind);
extern s32 confirm_update(s32 title, s32 question, s32 yesState, s32 noState);
extern s32 race_start(s32 nextState);

/* Save data */
extern s32 is_unlocked(s32 flag);
extern void unlock_flag_set(s32 flag);
extern s32 save_store(void);
extern void save_defaults(void);
extern void save_unpack(void);
extern void save_pack(void);

/* Framework */
extern s32 rand(s32 n);
extern s32 rand_range(s32 lo, s32 hi);
extern u32 rand_sync_get(void);
extern void rand_sync_seed(u32 seed);
extern void *mem_alloc(s32 size, u8 flags);
extern s32 mem_free(void *p);
/* The original returns nothing: with the usual s32 the order of the argument loads differs */
extern void sprintf(char *dst, const char *fmt, ...);
extern s32 time_to_frames(const void *time);
extern s16 text_sprite_create(s32 text, s32 flags);
extern s16 text_sprite_create_line(s32 text, s32 line, s32 flags);
extern s16 text_sprite_create_str(const char *str, s32 flags);
extern void text_sprite_wave_on(s16 sprite);
extern void text_sprite_wave_off(s16 sprite);
extern s32 spr_create(s16 resource);
extern void spr_free(s32 sprite);
extern void spr_free_byte(s8 *sprite);
extern struct Sprite *spr_ptr(s32 sprite);
extern void spr_set_layer(s32 sprite, s32 layer, s32 a2);
extern void spr_set_pos(s32 sprite, s32 x, s32 y, u32 flags);
extern void spr_set_scale(s32 sprite, s32 x, s32 y, s32 a3);
extern void spr_set_palette(s32 sprite, s32 palette);
extern void spr_set_anim(s32 sprite, s32 anim, s32 a2);
extern void spr_anim_pingpong(s32 sprite, s32 speed);
extern s32 spr_res_is_compressed(s32 resource);
extern s32 spr_res_is_loaded(s32 resource);
extern void spr_res_load(s32 resource);
extern void spr_res_set_shared(s32 resource);
extern s32 panel_sprite_width(s32 resource);
extern s16 panel_sprite_by_width(s32 width);
extern s16 panel_sprite_by_width_2(s32 width);
extern void blend_lerp(s32 a0, s32 a1, s32 a2, s32 a3, s32 t);
extern void blend_set_mode(s32 mode);
extern void blend_set_first(s32 a0, s32 a1);
extern void blend_set_second(s32 a0, s32 a1);
extern void bg_free(void);
extern void pal_bg_set_brightness(s32 brightness, u16 mask);
extern void pal_obj_set_brightness(s32 brightness);
extern void pal_obj_mark_dirty(void);
extern void scroll_set_target(s32 a0, s32 a1);
extern void scroll_set_mode(s32 mode);
extern void scroll_start(s32 a0);
extern void win_erase(void *window);
extern void win_close(void);
extern void wipe_start(s32 shape, s32 direction);
extern s32 wipe_update(void);

#endif
