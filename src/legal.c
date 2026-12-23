/* The screen with the legal text: shown for two seconds, then the intro */
#include "frontend.h"

struct Legal {
    void (*update)(void);
    void (*previous)(void);
    s32 changed;
    s32 timer;
    s32 fadeFlags;                  /* from here on a struct Brightness */
    s16 brightness;             /* 0x14: at 0x10 a fade for brightness_update */
    s16 brightnessShown;
    u8 unk18[0x28 - 0x18];
};

extern struct Legal *gLegal;
extern vu16 gVblanksSinceFrame;
extern u16 gFrameDelta;

extern void pal_obj_reset(void);
extern void pal_bg_upload(void);
extern void pal_obj_upload(void);
extern void spr_system_init(s32 count);
extern void spr_draw_all(void);
extern void feobj_init(void);
extern void feobj_update_all(void);
extern void feobj_draw_all(void);
extern void feobj_destroy_all(void);
extern void text_icon_create(void);
extern void text_icons_update(void);
extern void wipe_init(void);
extern void frame_wait(void);
extern void keys_read(void);
extern void scroll_update(void);
extern void oam_flush(void);
extern void oam_commit_cpu(void);
extern void oam_dma_commit(void);
extern void bg_update(void);
extern void brightness_update(void *fade);
extern void hdma_lock(s32 slot);
extern void hdma_open(s32 slot, s32 a1, void *dst, s32 a3, s32 a4);
void legal_wait(void);

void legal_update(void)
{
    struct Legal *legal = gLegal;

    legal->changed = legal->update != legal->previous;
    legal->update();
}

void legal_init(void)
{
    struct Legal *legal = gLegal;

    legal->timer = 120;
    legal->update = legal_wait;
    legal->previous = NULL;
    legal->changed = 1;
    legal->brightness = 0x100;
    legal->brightnessShown = 0xFF;
    bg_free();
    fe_page_load(12);
    pal_bg_set_brightness(0x100, 0);
    pal_obj_set_brightness(0x100);
    pal_obj_mark_dirty();
    scroll_set_target(0, 0);
    scroll_set_mode(4);
    scroll_start(1);
    if (spr_res_is_compressed(0) && !spr_res_is_loaded(0))
        spr_res_load(0);
    if (spr_res_is_compressed(0) && !spr_res_is_loaded(0))
        spr_res_load(0);
    hdma_open(0, 16, (void *)0x05000200, -1, 0);
    hdma_lock(0);
}

#ifdef VERSION_PROTO
#define LEGAL_SPRITES 70
#else
#define LEGAL_SPRITES 80
#endif

void legal_main(void)
{
    gLegal = mem_alloc(sizeof(struct Legal), 8);
    pal_obj_reset();
    spr_system_init(LEGAL_SPRITES);
    feobj_init();
    legal_init();
    text_icon_create();
    wipe_init();
    gVblanksSinceFrame = 0;
    while (gNextMode == -1) {
        pal_obj_set_brightness(0x100);
        frame_wait();
        gFrameDelta = gVblanksSinceFrame;
        gVblanksSinceFrame = 0;
        pal_bg_upload();
        pal_obj_upload();
        bg_update();
        if (gLinkSafeDma)
            oam_commit_cpu();
        else
            oam_dma_commit();
        keys_read();
        legal_update();
        feobj_update_all();
        scroll_update();
        feobj_draw_all();
        text_icons_update();
        spr_draw_all();
        oam_flush();
        brightness_update(&gLegal->fadeFlags);
    }
    frame_wait();
    pal_bg_upload();
    pal_obj_upload();
    feobj_destroy_all();
}

void legal_wait(void)
{
    if (gLegal->timer == 0) {
        gNextMode = 2;
        gGameMode.startPage = 31;
        gCoursePage = 31;
    } else {
        gLegal->timer--;
    }
}
