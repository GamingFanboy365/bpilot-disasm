/* The race: set-up, one tick, main loop, interrupt handlers, random numbers */
#include "gba.h"
#include "object.h"
#include "main.h"
#include "game.h"

extern struct Rng gRngA;
extern struct Rng gRngB;
extern struct Rng gRngC;
extern u8 gLinkVblankResult;

extern void audio_process_veneer(void);
extern void sound_vblank(void);
extern void vblank_signal(void);
extern s32 link_vblank_wrapper(void);
void race_regs_commit_a(void);
extern void race_regs_commit_b(void);
extern void race_shutdown_a_stub(void);
extern void race_shutdown_b_stub(void);
extern void hdma_vblank(void);
extern void camera_follow_vblank(void);
extern void pal_commit(void);
extern void pal_flush(void) IWRAM_CODE;
extern void rspr_upload_frames(void) IWRAM_CODE;
extern void obj_free_all(void);
extern void gamesfx_stop_all(void);

extern void rng_seed(struct Rng *rng, u32 seed);
extern u32 rng_get(struct Rng *rng);
extern s32 rng_below(s32 n, struct Rng *rng);
extern s32 rng_range(s32 lo, s32 hi, struct Rng *rng);

void race_keys_clear(void)
{
    gRaceKeysHeld = 0;
    gRaceKeysPressed = 0;
}

void race_results_export(void)
{
    s32 i, j;

    for (i = 0; i < gGameMode.racerCount; i++) {
        gRaceResults.place[i] = gGameSetup.place[i];
        for (j = 0; j < 3; j++)
            gRaceResults.lapMarks[i][j] = gGameSetup.racer[i].lapMarks[j];
    }
}

void race_vcount_intr(void)
{
    audio_process_veneer();
}

void race_shutdown(void)
{
    obj_free_all();
    gamesfx_stop_all();
    if (race_flag_get(RACE_RENDERER_B))
        race_shutdown_b_stub();
    else
        race_shutdown_a_stub();
}

extern void pal_init(void);
extern void obj_reset_all(void);
extern void race_setup_ovl_a(void);
extern void race_setup_ovl_b(void);
extern void spr_init(void);
extern void particles_init(void);
extern void anims_clear(void);
extern void audio_halt_tune(void);
extern void snd_stop_all(void);
extern void sound_disable(void);
extern void sound_enable(void);
extern void hits_find_play_area(void);
extern void aiPlayerInit(void);
extern void playerInit(void);
extern void race_grid_setup(void);
extern void weaponInit(void);
extern void ai_boss_init_1(void);
extern void ai_boss_init_2(void);
extern void weaponbossInit(void);
extern void gamesfx_init(void);
extern void music_queue_reset(void);
extern void obj_spawn_level_objects(const struct LevelObject *list);
extern void fade_to_normal(void);

void game_init(void)
{
    s32 i;
    struct Object *obj;

    REG_BLDCNT = 0xFFFF;
    REG_BLDY = 16;
    {
        u16 zero = 0;
        CpuSet(&zero, (void *)VRAM, CPU_FILL | 0x8000);
    }
    {
        u16 hidden = 0xF8F8;
        CpuSet(&hidden, (void *)OAM, CPU_FILL | 0x200);
    }
    audio_halt_tune();
    snd_stop_all();
    sound_disable();
    gRaceFlags &= 0xFFFEDDCC;
    gDrawBuffer = 0;
    gShowBuffer = 1;
    if (gGameSetup.mode == 3)
        race_flag_set(RACE_RENDERER_B);
    if (gGameSetup.course == 44)
        race_flag_set(RACE_FADING);
    gFrameCount = 9;
    pal_init();
    obj_reset_all();
    if (race_flag_get(RACE_RENDERER_B))
        race_setup_ovl_b();
    else
        race_setup_ovl_a();
    spr_init();
    particles_init();
    anims_clear();
    race_flag_set(6);
    race_flag_set(RACE_RUNNING);
    sound_enable();
    for (i = 0; i < gGameSetup.racerCount; i++)
        gGameSetup.unk28[i] = 1;
    hits_find_play_area();
#ifdef VERSION_PROTO
    if (gGameSetup.mode == 6)
        race_grid_setup();
#endif
    if (gGameSetup.mode != 3) {
        aiPlayerInit();
        playerInit();
        weaponInit();
    } else {
        ai_boss_init_1();
        ai_boss_init_2();
        weaponbossInit();
    }
    gamesfx_init();
    music_queue_reset();
    obj_spawn_level_objects(gLevelHeaders[gGameSetup.level].objects);
    obj_initialise(obj_new(25), 4);
    gCamera->class = 3;
    obj_initialise(gCamera, 5);
    if (gGameSetup.mode != 3)
        obj_initialise(obj_new(39), 6);
    else
        obj_initialise(obj_new(54), 6);
    if (gGameSetup.mode == 6)
        obj = obj_new(40);
    else if (gGameSetup.mode == 3)
        obj = obj_new(51);
    else if (gGameSetup.mode == 7)
        obj = obj_new(47);
    else
        obj = obj_new(6);
    obj_initialise(obj, 7);
    fade_to_normal();
}

void race_vblank_common(void)
{
    if (gLinkMode) {
#ifdef VERSION_PROTO
        gLinkVblankResult = link_vblank_wrapper();
#else
        s32 failed = 0;

        if (link_vblank_wrapper())
            failed = 1;
        gLinkVblankResult = failed;
#endif
    }
    gRaceVblankCount++;
    sound_vblank();
    vblank_signal();
}

void race_vblank(void)
{
    race_vblank_common();
    if (race_flag_get(RACE_RENDERER_B))
        race_regs_commit_b();
    else
        race_regs_commit_a();
    if (race_flag_get(RACE_FRAME_READY)) {
        race_flag_clear(RACE_FRAME_READY);
        if (race_flag_get(RACE_REDRAW)) {
            race_flag_clear(RACE_REDRAW);
            if (((struct CameraData *)gCamera->data)->mode == 4)
                camera_follow_vblank();
            rspr_upload_frames();
#ifndef VERSION_PROTO
            if (race_flag_get(RACE_FADING))
                pal_commit();
            else
#endif
                pal_flush();
        }
    }
}

void race_vblank_plain(void)
{
    race_vblank_common();
}

void rng_a_seed(u32 seed)
{
    rng_seed(&gRngA, seed);
}

void rng_b_seed(u32 seed)
{
    rng_seed(&gRngB, seed);
}

void rng_c_seed(u32 seed)
{
    rng_seed(&gRngC, seed);
}

u32 rng_a_state_get(void)
{
    return rng_get(&gRngA);
}

u32 rng_b_state_get(void)
{
    return rng_get(&gRngB);
}

u32 rng_c_state_get(void)
{
    return rng_get(&gRngC);
}

u32 rng_a_u16(void)
{
    return (u16)rng_below(0xFFFF, &gRngA);
}

u32 rng_b_u16(void)
{
    return (u16)rng_below(0xFFFF, &gRngB);
}

u32 rng_c_u16(void)
{
    return (u16)rng_below(0xFFFF, &gRngC);
}

u16 rng_a_range(s32 lo, s32 hi)
{
    return rng_range(lo, hi, &gRngA);
}

u16 rng_b_range(s32 lo, s32 hi)
{
    return rng_range(lo, hi, &gRngB);
}

u16 rng_c_range(s32 lo, s32 hi)
{
    return rng_range(lo, hi, &gRngC);
}

/* renderer A: the H-blank DMAs and the background registers */
void race_regs_commit_a(void)
{
    hdma_vblank();
    REG16(0x04000008) = gRaceRegs.bg0cnt;
    REG16(0x0400000A) = gRaceRegs.bg1cnt;
}
