/* The earlier race loop: nothing calls it. The rest of it is in scene.c */
#include "frontend.h"
#include "link.h"

/* What the consoles send each other */
struct ScenePacket {
    u8 type;
    u8 full;
    u16 pressed;
    u16 held;
    u8 unk6[10];
};

/* As in scene.h, with the fields only this function uses */
struct Scene {
    u8 flags;
    u8 unk1[3];
    u16 brightness;
    s16 unk6;
    u8 unk8[0xC];
    s32 exit;                   /* 0x14 */
    u8 paused;                  /* 0x18 */
    u8 player;
    u8 pausePressed;
    u8 previousState;
    u8 state;                   /* 0x1C */
    u8 blinkDone;
    vu8 wipe;
    u8 unk1F[9];
    s32 timer;                  /* 0x28 */
    u8 unk2C[0x1F4 - 0x2C];
    s32 inputDelay;             /* 0x1F4 */
    struct ScenePacket packet;  /* 0x1F8 */
    u16 keysPressed[4][10];     /* 0x208: per player, last frames */
    u16 keysHeld[4][10];
    u8 inputCount[4];           /* 0x2A8 */
};

/* wipe_start */
#ifdef VERSION_PROTO
#define WIPE_SHAPE 14
#else
#define WIPE_SHAPE 10
#endif

extern struct Scene *gScene;
extern u8 gPauseAllowed;
extern u8 gWorldPaused;
#ifdef VERSION_PROTO
extern u8 gLinkVblankResult;
#else
extern vu8 gLinkVblankResult;
#endif
extern vu16 gVblanksSinceFrame;
extern u32 gFrameCounter;
extern const u8 gLinkSyncOldScene[];

extern void scene_alloc(void);
extern void scene_set_state(s32 state);
extern void scene_change_state(s32 state);
extern void scene_vblank(void);
extern void scene_vblank_upload(void);
extern s32 page_is_champion_stage(s32 page);
extern void race_times_clear(void);
extern void pause_update(void);
extern void blend_regs_clear(void);
extern void pal_obj_reset(void);
extern void spr_system_init(s32 count);
extern void spr_draw_all(void);
extern void objtile_bitmap_mode_on(void);
extern void oam_flush(void);
extern void feobj_init(void);
extern void feobj_update_all(void);
extern void feobj_draw_all(void);
extern void feobj_destroy_all(void);
extern void vblank_wait(void);
extern void frame_wait(void);
extern void vblank_intr(void);
extern void vcount_intr(void);
extern void intr_set_handler(s32 idx, void (*fn)(void));
extern void soft_reset_lock_set(void);
extern void wipe_init(void);
extern void wipe_start(s32 shape, s32 direction);
extern void hdma_lock(s32 slot);
extern void hdma_unlock(s32 slot);
extern void hdma_stop(s32 channel);
extern void keys_read(void);
extern void brightness_update(void *fade);
extern void rand_sync_seed(u32 seed);

void scene_main_old(void)
{
    struct ScenePacket packet;
    s32 i, players;

    scene_alloc();
    gCurrentPage = gCoursePage;
    gCoursePage = -1;
    if (page_is_champion_stage(gCurrentPage))
        gGameMode.mode = 2;
    blend_regs_clear();
    blend_set_mode(0);
    blend_set_first(0, 16);
    blend_set_second(0x3F, 16);
    blend_lerp(0, 16, 16, 0, 0x80);
    pal_obj_reset();
    spr_system_init(40);
    objtile_bitmap_mode_on();
    feobj_init();
    race_times_clear();
    gGameMode.jiggyPages = 0;
    gGameMode.notes = 0;
    gScene->brightness = 0x100;
    gScene->unk6 = -1;
    vblank_wait();
    soft_reset_lock_set();
    intr_set_handler(0, scene_vblank);
    wipe_init();
    gVblanksSinceFrame = 0;
    if (gLinkMode) {
        if (link_sync_name(gLinkSyncOldScene)) {
            gNextMode = 1;
            gGameMode.state = 0x3F;
        } else {
            link_frame_hold_on();
            rand_sync_seed(0x3407C7A5);
        }
        gFrameCounter = 0;
    }
    while (gNextMode == -1) {
        gScene->blinkDone = 1;
        frame_wait();
        scene_vblank_upload();
        keys_read();
        if (!gLinkMode) {
            gScene->keysPressed[0][0] = gKeysHeld.pressed;
            gScene->keysHeld[0][0] = gKeysHeld.held;
            gScene->inputCount[0] = 1;
            if (gKeysHeld.pressed & 8)
                gScene->pausePressed ^= 1;
        } else {
            players = link_player_count();
            if (!gLinkVblankResult) {
                gScene->packet.full = 1;
                gScene->packet.pressed = gKeysHeld.pressed;
                gScene->packet.held = gKeysHeld.held;
                link_send(&gScene->packet);
                for (i = 0; i < players; i++) {
                    link_recv(&packet, sizeof(packet), i);
                    gScene->keysPressed[i][0] = packet.pressed;
                    gScene->keysHeld[i][0] = packet.held;
                    gScene->inputCount[i] = 1;
                    if (gScene->keysPressed[i][0] & 8) {
                        gScene->pausePressed ^= 1;
                        gScene->keysPressed[i][0] ^= 8;
                    }
                }
            }
            if (gScene->inputDelay) {
                for (i = 0; i < players; i++) {
                    gScene->keysHeld[i][0] = -1;
                    gScene->inputCount[i] = 1;
                }
                gScene->pausePressed = 0;
                gScene->inputDelay--;
            }
        }
        if (gLinkMode && link_get_errors()) {
            scene_change_state(5);
            gGameMode.state = 0x3F;
            gScene->exit = 1;
        }
        pause_update();
        if (!gWorldPaused)
            feobj_update_all();
        switch (gScene->state) {
        case 0:
            break;
        case 1:                 /* the picture opens */
            gPauseAllowed = 0;
            if (gScene->timer == 0) {
                gScene->brightness = 0x100;
                wipe_start(WIPE_SHAPE, 1);
                gScene->wipe = 1;
                gScene->timer = 1;
            }
            if (gScene->wipe == 0) {
                gKeysHeld.noReset = 0;
                switch (gGameMode.mode) {
                case 1:
                case 2:
                case 4:
                case 8:
                    scene_set_state(2);
                    break;
                case 0x10:
                    scene_set_state(2);
                    break;
                case 0x20:
                case 0x40:
                    scene_set_state(4);
                    break;
                case 0x100:
                    if (gLinkMode) {
                        /* and nothing of the dogfight */
                    }
                    break;
                }
            }
            break;
        case 2:
            if (gScene->timer == 0) {
                /* nothing is left of the race itself */
            }
            break;
        case 3:
            gPauseAllowed = 0;
            break;
        case 4:
            gPauseAllowed = 0;
            break;
        case 5:                 /* closes, then the exit is the next mode */
            gPauseAllowed = 0;
            if (gScene->timer == 0) {
                wipe_start(WIPE_SHAPE, 0);
                gScene->wipe = 1;
                gScene->timer = 1;
            }
            if (gScene->wipe == 0) {
                gScene->brightness = 0;
                if (gGameMode.mode == 0x40)
                    gGameMode.mode = 1;
                gNextMode = gScene->exit;
            }
            break;
        }
        feobj_draw_all();
        spr_draw_all();
        oam_flush();
        brightness_update(gScene);
        if (gLinkMode)
            link_ack_frame();
    }
    if (gLinkMode)
        link_frame_hold_off();
    link_keys_clear();
    pal_obj_mark_dirty();
    hdma_lock(0);
    frame_wait();
    scene_vblank_upload();
    frame_wait();
    intr_set_handler(0, vblank_intr);
    intr_set_handler(2, vcount_intr);
    hdma_stop(0);
    hdma_stop(1);
    hdma_unlock(0);
    REG16(0x04000000) &= 0x9FFF;
    feobj_destroy_all();
    gWorldPaused = 0;
}
