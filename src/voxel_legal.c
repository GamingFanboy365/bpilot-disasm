/* The screen with the legal text: two seconds, then the intro */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_frontend.h"
#include "voxel_hdma.h"

struct Legal {
    /* 00 */ void (*update)(void);
    /* 04 */ void (*previous)(void);
    /* 08 */ s32 changed;
    /* 0C */ s32 timer;
    /* 10 */ s32 fadeFlags;                  /* from here on a struct Brightness */
    /* 14 */ s16 brightness;    /* at 0x10 a struct Brightness */
    /* 16 */ s16 brightnessShown;
    /* 18 */ u8 unk18[0xC];
    /* 24 */ u16 *palette;      /* gradient of the letters, by HDMA */
};

extern struct Legal *gLegalScreenState;
extern s32 gNextMainMode;
extern s16 gSelectedLevel;
extern u8 gLinkSafeCopy;
extern vu16 gVblanksSinceFrame;
extern u16 gTextWavePhase;
extern struct { vu16 held; vu16 pressed; } gJoyHeld;

extern void *asset_load_or_ptr(s32 type, s32 index, s32 memflags, u32 *sizeOut);
extern s32 obj_palette_find_bank(s32 id);
extern void hdma_vblank(void), vblank_handler(void);
extern void irq_set_handler(s32 idx, void (*fn)(void));
extern void sprite_system_reset(void), sprite_system_init(s32 count);
extern void debug_text_init(void), debug_text_draw(void);
extern void obj_system_init(void), obj_update_all(void), obj_draw_all(void), obj_destroy_all(void);
extern void text_icons_init(void), text_icons_update(void);
extern void wipe_init(void), frame_wait(void), stub_joypad_update(void);
extern void pal_bg_upload(void), pal_obj_upload(void), bg_update(void);
extern void oam_commit_cpu(void), oam_dma_commit(void), oam_shadow_flush(void);
extern void camera2d_update(void), sprite_draw_all(void);
extern void brightness_update(void *fade);
void legal_init(void);
void legal_state_call(void);
void legal_wait(void);

/* The gradient goes to the OBJ palette that holds palette 0x11 */
void legal_vblank_intr(void)
{
    s32 bank = obj_palette_find_bank(0x11);

    if (bank == -1) {
        if (!gHdmaSlots[0].lock)
            hdma_lock(0);
    } else {
        if (gHdmaSlots[0].lock)
            hdma_unlock(0);
        gHdmaSlots[0].buffers[1] = gHdmaSlots[0].buffers[0] = gHdmaSlots[0].display = gHdmaSlots[0].draw = gLegalScreenState->palette;
        gHdmaSlots[0].reg = (vu16 *)(0x05000200 + bank * 32);
    }
    hdma_vblank();
    vblank_handler();
}

void legal_screen_main(void)
{
    gLegalScreenState = heap_alloc(sizeof(struct Legal), 8);
    sprite_system_reset();
    sprite_system_init(64);
    debug_text_init();
    obj_system_init();
    legal_init();
    text_icons_init();
    wipe_init();
    gVblanksSinceFrame = 0;
    irq_set_handler(0, legal_vblank_intr);
    while (gNextMainMode == -1) {
        pal_obj_set_brightness(0x100);
        frame_wait();
        gTextWavePhase = gVblanksSinceFrame;
        gVblanksSinceFrame = 0;
        pal_bg_upload();
        pal_obj_upload();
        bg_update();
        if (gLinkSafeCopy)
            oam_commit_cpu();
        else
            oam_dma_commit();
        stub_joypad_update();
        if (gJoyHeld.pressed & 0x200)   /* L: debug menu */
            gNextMainMode = 3;
        legal_state_call();
        obj_update_all();
        camera2d_update();
        obj_draw_all();
        text_icons_update();
        sprite_draw_all();
        debug_text_draw();
        oam_shadow_flush();
        brightness_update(&gLegalScreenState->fadeFlags);
    }
    frame_wait();
    pal_bg_upload();
    pal_obj_upload();
    obj_destroy_all();
    irq_set_handler(0, vblank_handler);
}

void legal_init(void)
{
    struct Legal *legal = gLegalScreenState;

    legal->timer = 120;
    legal->update = legal_wait;
    legal->previous = NULL;
    legal->changed = 1;
    legal->brightness = 0x100;
    legal->brightnessShown = 0xFF;
    bg_free();
    page_open(12);
    pal_bg_set_brightness(0x100, 0);
    pal_obj_set_brightness(0x100);
    pal_obj_mark_dirty();
    camera_set_xy(0, 0);
    camera_set_mode2(4);
    camera2d_start(1);
    if (sprite_gfx_is_compressed(0x107) && !sprite_gfx_is_loaded(0x107))
        sprite_gfx_load(0x107);
    if (sprite_gfx_is_compressed(0x106) && !sprite_gfx_is_loaded(0x106))
        sprite_gfx_load(0x106);
    gLegalScreenState->palette = asset_load_or_ptr(10, 0, 0, NULL);
    hdma_open(0, 16, (vu16 *)0x05000200, -1, 0);
    hdma_lock(0);
}

void legal_state_call(void)
{
    struct Legal *legal = gLegalScreenState;

    legal->changed = legal->update != legal->previous;
    legal->update();
}

void legal_wait(void)
{
    if (gLegalScreenState->timer == 0) {
        gNextMainMode = 1;
        gGameMode.startPage = 14;
        gSelectedLevel = 14;
        gGameMode.titleStep = 0;
    } else {
        gLegalScreenState->timer--;
    }
}

#endif
