#ifndef FE_BIG_H
#define FE_BIG_H

/* The large screens of the front end (fe_big_*.c) */
#include "frontend.h"

/* These come before the screens in the original file, and GCC noticed that they only read memory */
#define PURE __attribute__((pure))

/* Fe.soundCue */
#ifdef VERSION_PROTO
#define CUE_MOVE 1
#define CUE_BACK 5
#else
#define CUE_MOVE 20
#define CUE_BACK 4
#endif

extern u32 fe_get_mode_class(void) PURE;
extern s32 time_to_frames(const void *time) PURE;
extern s32 track_name_text_get(s32 track) PURE;
extern s32 course_id_get(s32 track) PURE;
extern s32 char_icon_sprite_get(s32 character) PURE;
extern s32 default_opponent_get(void) PURE;
extern s32 is_jinjo_class(void) PURE;
extern s32 music_volume_get(void) PURE;
extern s32 sfx_volume_get(void) PURE;
extern s32 class_race_count(u32 class) PURE;
extern s32 gp_result_speech_get(void) PURE;

extern void fe_open_page(s32 page);
extern void fe_bg_request(s32 background, s32 how);
extern void fe_bg_scroll_update(void);
extern void fe_windows_close(void);
extern void fe_windows_fade_out(void);
extern void fe_title_bar_create(s32 text, s32 textFrom, s32 panelFrom, s32 delay);
extern void fe_footer_create(s32 kind, s32 textFrom, s32 panelFrom, s32 delay);
extern void fe_slide_setup(s32 time, s32 x, s32 y);
extern s32 fe_slide_in(void);
extern s32 fe_slide_out(s32 time, u32 scrollKind);
extern s32 fe_leave_wipe_update(u32 kind);

#endif
