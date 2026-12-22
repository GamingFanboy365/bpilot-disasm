/* The race: main loop and one tick */
#include "gba.h"
#include "object.h"
#include "main.h"
#include "hdma.h"

#define REG_DISPSTAT REG16(0x04000004)
#define REG_IE REG16(0x04000200)

typedef void (*IntrFunc)(void);

#ifndef VERSION_PROTO
extern volatile s32 gRaceVblankSkip;
#endif
extern u32 gRaceTickVblank;
#ifdef VERSION_PROTO
extern const u8 gLinkSyncRace[];
#define gLinkSyncRaceStart gLinkSyncRace
#define gLinkSyncRaceEnd gLinkSyncRace
#else
extern const u8 gLinkSyncRaceStart[];
extern const u8 gLinkSyncRaceEnd[];
#endif
extern const u8 __iwram_lma[];
extern const u8 __iwram_size[];

extern void obj_process_staggered(void) IWRAM_CODE;
extern void obj_draw_all(void) IWRAM_CODE;
extern void race_draw_view_a(void) IWRAM_CODE;
extern void race_draw_view_b(void) IWRAM_CODE;
extern void particles_update(void);
extern void anims_update(void);
extern void obj_flush_deletes(void);
extern void music_jingle_update(void);
extern void gamesfx_update(void);
extern s32 link_get_errors_wrapper(void);
extern void ghost_restart(void);
extern void intr_save_handlers(IntrFunc *dst);
extern void intr_restore_handlers(IntrFunc *src);
extern void intr_set_handler(s32 idx, IntrFunc fn);
extern void sound_init(void);
extern void race_input_init(void);
extern void race_input_update(void);
extern void race_setup_import(void);
extern void race_keys_clear(void);
extern void race_vcount_intr(void);
extern s32 link_sync_name_wrapper(const u8 *name);
extern s32 link_sync_name_strict(const u8 *name);
extern void link_frame_hold_on_wrapper(void);
extern void link_frame_hold_off_wrapper(void);
extern void link_ack_frame_wrapper(void);
extern void vblank_wait(void);
extern void mode_end_null(void);
extern void heap_check(void);
extern void rspr_queue_reset(void);
extern void pal_slots_reset(void);
extern s32 hdma_active(s32 idx);
extern void clear_video(void);

void game_process(void)
{
    struct RaceResults *results;
    s32 *ending;
    s32 error = 0;
    u32 ended;

    obj_process_staggered();
    particles_update();
    anims_update();
    obj_draw_all();
    obj_flush_deletes();
    music_jingle_update();
    gamesfx_update();
    if (gLinkMode) {
        error = link_get_errors_wrapper();
        if (error)
            race_flag_set(RACE_QUIT);
    }
#ifdef VERSION_PROTO
    if (gGameSetup.variant == 2 && gRaceKeysHeld & 0x30F) {
        gGameSetup.variant = 0;
        race_flag_set(RACE_QUIT);
    }
#endif
    ended = 1 << RACE_QUIT | 1 << RACE_RESTART;
    ended |= 1 << RACE_FINISHED;
    if (gRaceFlags & ended) {
        race_shutdown();
        race_flag_clear(RACE_RUNNING);
        REG_BLDCNT = 0xFF;
        REG_BLDY = 16;
        race_results_export();
        results = &gRaceResults;
        ending = &results->ending;
        if (race_flag_get(RACE_QUIT)) {
            *ending = 0;
            if (gGameSetup.mode == 1)
                ghost_restart();
            if (error) {
                *ending = 4;
                gRaceResults.linkError = error;
            } else {
                *ending = 3;
            }
            race_flag_clear(RACE_QUIT);
            gNextMode = 1;
        } else if (race_flag_get(RACE_FINISHED)) {
            race_flag_clear(RACE_FINISHED);
            *ending = 1;
            gNextMode = 1;
        } else {
            *ending = 0;
            if (race_flag_get(RACE_RESTART)) {
                s32 next;
                u32 flags;

                if (gGameSetup.mode == 1)
                    ghost_restart();
                next = 2;
                flags = gRaceFlags & ~(1 << RACE_RESTART);
                *ending = next;
                gRaceFlags = flags;
                gNextMode = next;
            }
        }
        results->unk168 = gGameSetup.coins & 0xF;
        results->unk169 = gGameSetup.letters & 0xF;
    }
}

void race_main(void)
{
    IntrFunc handlers[14];
    s32 error;

    gRaceTicks = 0;
    gRaceFlags = 0;
    gRaceVblankCount = 0;
#ifndef VERSION_PROTO
    gRaceVblankSkip = 1;
#endif
    intr_save_handlers(handlers);
    CpuSet(__iwram_lma, (void *)cos_fx, (u32)__iwram_size / 2 & 0x1FFFFF);
    rng_a_seed(0x3407C7A5);
    rng_b_seed(0x3407C7A5);
    rng_c_seed(0x3407C7A5);
    sound_init();
    race_input_init();
    race_setup_import();
    game_init();
    race_keys_clear();
    REG_IME = 0;
    REG_DISPSTAT = 8;
    REG_DISPSTAT |= 0x5A20;
    REG_IE &= ~4;
    REG_IE |= 5;
    intr_set_handler(2, race_vcount_intr);
    intr_set_handler(0, race_vblank);
    gRaceFlags;
    REG_IME = 1;
    gRaceResults.linkError = 0;
    if (gLinkMode) {
        error = link_sync_name_wrapper(gLinkSyncRaceStart);
        if (error) {
            race_shutdown();
            race_flag_clear(RACE_RUNNING);
            REG_BLDCNT = 0xFF;
            REG_BLDY = 16;
            gRaceResults.ending = 4;
            gRaceResults.linkError = error;
            gNextMode = 1;
        }
    }
    if (gNextMode == -1) {
        vblank_wait();
        hdma_unlock(0);
        hdma_unlock(1);
        hdma_unlock(2);
        if (gLinkMode)
            link_frame_hold_on_wrapper();
    }
#ifndef VERSION_PROTO
    gRaceVblankSkip = 0;
#endif
    gRaceVblankCount = 0;
    while (gNextMode == -1) {
        race_input_update();
        mode_end_null();
        heap_check();
        gRaceTickVblank = gRaceVblankCount;
        game_process();
        if (gRaceTickVblank == gRaceVblankCount)
            vblank_wait();
        if (race_flag_get(RACE_RENDERER_B))
            race_draw_view_b();
        else
            race_draw_view_a();
        REG_IME = 0;
        race_flag_set(RACE_REDRAW);
        gRaceFlags ^= 0x200;
        gDrawBuffer++;
        if (gDrawBuffer == 2)
            gDrawBuffer = 0;
        gShowBuffer = gDrawBuffer + 1;
        if (gShowBuffer == 2)
            gShowBuffer = 0;
        REG_IME = 1;
        race_flag_set(RACE_FRAME_READY);
        rspr_queue_reset();
        pal_slots_reset();
        if (gLinkMode)
            link_ack_frame_wrapper();
        if (!frame_flag_get(FRAME_PAUSED))
            gRaceTicks++;
    }
#ifndef VERSION_PROTO
    gRaceVblankSkip = 1;
#endif
#ifdef VERSION_PROTO
    if (gLinkMode) {
#else
    if (gLinkMode && gRaceResults.ending != 4) {
#endif
        s32 error;

        link_frame_hold_off_wrapper();
        error = link_sync_name_strict(gLinkSyncRaceEnd);
        if (error) {
            gRaceResults.ending = 4;
            gRaceResults.linkError = error;
        }
    }
    intr_restore_handlers(handlers);
    if (hdma_active(0))
        hdma_stop(0);
    if (hdma_active(1))
        hdma_stop(1);
    if (hdma_active(2))
        hdma_stop(2);
    REG_IME = 0;
    REG_DISPSTAT &= 0xFF;
    REG_DISPSTAT |= 0x1E20;
    REG_IME = 1;
    if (gRaceResults.ending == 4) {
        REG16(0x04000000) = 0;
        clear_video();
    }
}
