/* The loop of the front end */
#include "gba.h"
#include "fe_big.h"

extern vu16 gVblanksSinceFrame;
extern u16 gFrameDelta;
extern u16 *gPalBgSource;
extern u16 *gPalBgOut;
extern u16 gPalBgDirty;

extern void link_alloc(void);
extern void link_free(void);
extern u32 link_player_count_wrapper(void);
extern void link_keys_exchange(u32 players);
extern s32 music_current(void);
extern void audio_halt_tune(void);
extern void pal_obj_reset(void);
extern void spr_system_init(s32 count);
extern void feobj_init(void);
extern void feobj_update_all(void);
extern void feobj_draw_all(void);
extern void feobj_destroy_all(void);
extern void fe_init(void);
extern void fe_update(void);
extern void fe_vblank_intr(void);
extern void vblank_intr(void);
extern void text_icon_create(void);
extern void text_icons_update(void);
extern void wipe_init(void);
extern void intr_set_handler(s32 idx, void (*fn)(void));
extern void frame_wait(void);
extern void pal_bg_upload(void);
extern void pal_obj_upload(void);
extern void bg_update(void);
extern void oam_commit_cpu(void);
extern void oam_dma_commit(void);
extern void oam_flush(void);
extern void keys_read(void);
extern void scroll_update(void);
extern void spr_draw_all(void);
extern void brightness_update(void *fade);
extern void save_load_or_init(void);

void fe_main(void)
{
    s32 i;

    link_alloc();
#ifdef VERSION_PROTO
    audio_halt_tune();
#else
    if (music_current() != 28)
        audio_halt_tune();
#endif
    gFe = mem_alloc(sizeof(struct Fe), 8);
#ifdef VERSION_PROTO
    if (!gSave.initialised) {
        gSave.initialised = 1;
        save_load_or_init();
    }
    pal_obj_reset();
    spr_system_init(70);
#else
    pal_obj_reset();
    spr_system_init(80);
#endif
    feobj_init();
    fe_init();
    text_icon_create();
    wipe_init();
    gVblanksSinceFrame = 0;
    intr_set_handler(0, fe_vblank_intr);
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
        if (gFe->bgFade)
            fe_bg_blend_apply();
        if (gFe->wipeActive) {
            s32 pos = gFe->wipePos;

            if (pos < 0x10000)
                REG16(0x04000040) = pos < 0 ? 0xFF : pos | 0xFF;
        }
        keys_read();
#ifdef VERSION_PROTO
        if (gLinkMode) {
#else
        if (gLinkMode && !gFe->linkBusy) {
#endif
            if (link_player_count_wrapper())
                link_keys_exchange(link_player_count_wrapper());
        }
        fe_update();
        feobj_update_all();
        scroll_update();
        feobj_draw_all();
        text_icons_update();
        spr_draw_all();
        oam_flush();
        if (gBgSystem->page == 3) {
            s32 rest;

            if (fe_get_mode_class() == 1) {
                if (gFe->bgTint < 0x100) {
                    gFe->bgTint += 8;
                    if (gFe->bgTint > 0x100)
                        gFe->bgTint = 0x100;
                }
            } else if (gFe->bgTint > 0) {
                gFe->bgTint -= 8;
                if (gFe->bgTint < 0)
                    gFe->bgTint = 0;
            }
            rest = 0x100 - gFe->bgTint;
            for (i = 0; i < 16; i++) {
                s32 color[3];

                color[0] = (gFe->bgColors2[i][0] * gFe->bgTint >> 8) + (gFe->bgColors[i][0] * rest >> 8);
                color[1] = (gFe->bgColors2[i][1] * gFe->bgTint >> 8) + (gFe->bgColors[i][1] * rest >> 8);
                color[2] = (gFe->bgColors2[i][2] * gFe->bgTint >> 8) + (gFe->bgColors[i][2] * rest >> 8);
                gPalBgSource[i + 240] = color[0] + (color[1] << 5) + (color[2] << 10);
                gPalBgOut[i + 240] = color[0] + (color[1] << 5) + (color[2] << 10);
            }
#ifdef VERSION_PROTO
            gPalBgDirty = 0x8000;
#else
            gPalBgDirty |= 0x8000;
#endif
        }
        brightness_update(gFe);
    }
    frame_wait();
    pal_bg_upload();
    pal_obj_upload();
    feobj_destroy_all();
    intr_set_handler(0, vblank_intr);
    if (!gLinkMode)
        link_free();
}
