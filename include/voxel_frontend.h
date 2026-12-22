#ifndef VOXEL_FRONTEND_H
#define VOXEL_FRONTEND_H

#include "types.h"

struct Racer {
    s8 character;
    s8 unk1;
    s8 slot;
    u8 unk3;
    s8 unk4;
    u8 unk5[0xB];
};

/* What is being played: set by the menus, read by the race set-up */
struct GameMode {
    /* 00 */ s32 mode;          /* 1 GP, 2 quick race, 4 time trial, 8 jiggy, 0x10 debug, 0x20 intro, 0x80 credits */
    /* 04 */ s32 feReturn;
    /* 08 */ u32 state;
    /* 0C */ u32 gameType;
    /* 10 */ s32 unk10;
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
    /* BC */ u8 unkBC[4];
    /* C0 */ s32 raceTime;
    /* C4 */ s32 unkC4;
    /* C8 */ s32 lapTimes[5];
    /* DC */ u8 unkDC[4];
    /* E0 */ u8 localPlace;
    /* E1 */ u8 unkE1[3];
    /* E4 */ u8 myLinkId;
    /* E5 */ u8 playerCount;
    /* E6 */ u8 unkE6[6];
    /* EC */ s32 titleStep;
    /* F0 */ s32 unkF0;
    /* F4 */ u8 linkUnlockFlags[9];
    /* FD */ u8 unkFD[0xB];
    /* 108 */ s32 creditsBg2Off;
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
    /* 02C */ u32 randSeed;
    /* 030 */ u32 randSeedLink;
    /* 034 */ u8 unk34[0x10];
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
    /* 2C8 */ u8 unk2C8;
    /* 2CC */ s32 unk2CC;
    /* 2D0 */ s32 unk2D0;
    /* 2D4 */ u8 courseOrder[16];
    /* 2E4 */ u8 unk2E4[8];
    /* 2EC */ s32 unk2EC;
    /* 2F0 */ s32 unk2F0;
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

struct Fe {
    /* 0000 */ u8 unk0[4];
    /* 0004 */ u16 brightness;
    /* 0006 */ u16 brightnessShown;
    /* 0008 */ u8 unk8[0xC];
    /* 0014 */ s32 nextState;
    /* 0018 */ s32 unk18;
    /* 001C */ u32 phase;       /* 0 slides in, 1 on, 2 slides out */
    /* 0020 */ enum FeStep step;
    /* 0024 */ s32 unk24;
    /* 0028 */ s32 slideTimer;
    /* 002C */ s32 slideX;
    /* 0030 */ s32 slideY;
    /* 0034 */ s32 actionWait[4];
    /* 0044 */ u8 repeat;       /* frames until a held key counts again */
    /* 0048 */ s32 heldSide;    /* LEFT or RIGHT is held */
    /* 004C */ s32 action[4];   /* 1 up, 2 down, 3 left, 4 right, 5 A, 6 START, 7 B, 8 SELECT */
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
    /* 00A0 */ s32 unkA0;
    /* 00A4 */ s32 soundCue;
    /* 00A8 */ s32 cueHandle;
    /* 00AC */ struct FeItem courseRecords[7];
    /* 0154 */ struct FeItem cupRecords[4];
    /* 01B4 */ u8 unk1B4[0x28];
    /* 01DC */ s32 wipeStarted; /* set by wipe_start_full */
    /* 01E0 */ u8 unk1E0[0x78];
    /* 0258 */ s32 windowFlags;
    /* 025C */ void *windows[2];
    /* 0264 */ u8 unk264[0xC];
    /* 0270 */ struct FeButton title;
    /* 02A0 */ s32 titleShown;
    /* 02A4 */ u8 footerShown;
    /* 02A5 */ u8 unk2A5[3];
    /* 02A8 */ s32 unk2A8;
    /* 02AC */ s32 unk2AC;
    /* 02B0 */ struct FeButton footer;
    /* 02E0 */ u8 unk2E0[0x5B4 - 0x2E0];
    /* 05B4 */ struct FeButton confirmText;
    /* 05E4 */ struct FeButton confirmYes;
    /* 0614 */ struct FeButton confirmNo;
    /* 0644 */ u8 unk644[0xE74 - 0x644];
    /* 0E74 */ s32 unkE74;
    /* 0E78 */ u8 unkE78[0x11C0 - 0xE78];
    /* 11C0 */ s32 unk11C0;
    /* 11C4 */ u8 unk11C4[0x1474 - 0x11C4];
    /* 1474 */ s32 returnState;
    /* 1478 */ u8 unk1478[0x1A78 - 0x1478];
    /* 1A78 */ u8 rosetteLoops[9];
    /* 1A81 */ u8 unk1A81[0x1B5C - 0x1A81];
    /* 1B5C */ u8 trophyLoops[10];
    /* 1B66 */ u8 unk1B66[0x2130 - 0x1B66];
    /* 2130 */ s32 autosaveStep;
    /* 2134 */ struct FeButton autosaveText;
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

struct RaceBrightness {
    u8 unk0[4];
    u16 brightness;
};

extern struct GameMode gGameMode;
extern struct Save gSaveData;
extern struct Fe *gMenuState;
extern struct BgSystem *gBgSystem;
extern struct RaceBrightness *gRaceState;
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
extern s32 save_store_safe(void);

extern s32 unlock_flag_test(s32 flag);
extern void save_flag_set(s32 flag);
extern void save_flag_clear(s32 flag);

extern s32 rand(s32 n);
extern void *heap_alloc(u32 size, s32 flags);
extern s32 heap_free(void *p);
extern void str_format(char *dst, const char *fmt, ...);
extern s32 time_to_frames(const void *time);
extern void format_time(char *dst, s32 frames, s32 mode);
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
