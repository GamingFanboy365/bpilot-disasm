/* The race: its main loop, the wipes around it, the keys of all players; the credits */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_frontend.h"
#include "voxel_race.h"
#include "voxel_debug.h"
#include "voxel_link.h"

struct LensFlare {
    s32 x[3];
    s32 y[3];
    s32 size[3];
};

struct CreditsEntry {           /* 20 bytes */
    u16 kind;                   /* 1 wait, 2 move BG2, 3 text, 4 next course, 5 end */
    s32 a;                      /* frames, text id or level */
    s32 b;
    s32 c;
    s32 time;
};

extern s16 gRaceLevel;
extern s16 gSelectedLevel;
extern s32 gNextMainMode;
extern u8 gPauseAllowed;
extern u8 gLinkVblankResult;
extern u16 gVblanksSinceFrame;
extern u16 gTextWavePhase;
extern s16 gTextHeight;
extern struct { s32 x, z, height, pitch; s16 yaw[2]; } gView;
extern const u8 gLinkNameRace[];
extern const s32 gRaceEndWipeShapes[9];
extern const struct CreditsEntry gCreditsScript[];

extern void music_play(s32 tune);
extern void music_play_if_new(s32 tune);
extern void music_set_volume(s32 volume);
extern s32 music_volume_calc(void);
extern void audio_halt_tune(void);
extern void sfx3d_init(void), sfx3d_update(void);
extern void blend_regs_clear(void);
extern void sprite_system_reset(void), sprite_system_init(s32 count), sprite_draw_all(void);
extern void sprite_flicker_update(void);
extern void objtile_bitmap_mode_on(void);
extern void oam_shadow_flush(void), oam_commit_cpu(void), oam_dma_commit(void);
extern s32 level_get_collision(s32 level);
extern s32 level_get_waypoints(s32 level);
extern s32 level_get_object_list_id(s32 level);
extern void track_bsp_load(s32 id), course_points_load(s32 id), obj_layout_load(s32 id);
extern void course_points_free_data(void);
extern void race_gates_init(void), race_times_clear(void), race_finish_all(void);
extern void camera_path_build(void), camera_spots_init(void), camera_update(void), camera_start(s32 mode);
extern void voxel_level_init(s32 level), voxel_render(void), voxel_sky_hdma_update(void);
extern void voxel_set_view_distance(s32 distance);
extern s32 voxel_pixel_is_sky(s32 x, s32 y);
extern void racers_setup(void), players_create(void);
extern void obj_system_init(void), obj_update_all(void), obj_draw_all(void), obj_destroy_all(void);
extern void colliders_init(s32 level), colliders_sort_x(s32 class);
extern void duel_notes_link_centre(void);
extern void hud_init(void), hud_update(void), hud_tile_queue_swap(void);
extern void joypad_buffer_enable(void);
extern void wipe_init(void);
extern s32 wipe_pulse_update(void), wipe_hold_update(void), wipe_lines_update(s32 request);
extern void lens_flare_draw(struct LensFlare *flare);
extern void frame_wait(void), race_frame_begin(void);
extern void pause_update(void), pause_quit_state_set(void);
extern void target_cursors_update(void);
extern void stub_0800F644(void);
extern void brightness_update(struct RaceState *state);
extern void pal_bg_upload(void), pal_obj_upload(void), obj_palettes_pulse(void);
extern void pal_nofade_set_all(void), pal_nofade_clear(s32 id);
extern void text_block_load(s32 id, s32 memflags);
extern void text_icons_init(void);
extern void hdma_lock(s32 idx), hdma_unlock(s32 idx), hdma_stop(s32 idx), hdma_vblank(void);
extern void vblank_handler(void);
extern void rand_seed(u32 seed);
extern void credits_bg2_toggle(void);

void race_vblank_intr(void);
void race_frame_commit(void);
void race_set_state(s32 state);
void race_change_state(s32 state);
void race_state_update(void);
void race_read_input(void);
s32 level_is_boss(s32 level);
void credits_init(void);
void credits_update(void);
void race_flyby_key_skip(void);

void race_state_init(void)
{
    struct RaceState *state;
    s32 i, j;

    gRaceState = state = heap_alloc(sizeof(struct RaceState), 8);
    state->wipe = 0;
    gGameMode.feReturn = 0;
    if (gLinkActive)
        state->linkWait = 10;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 10; j++) {
            gRaceState->keysPressed[i][j] |= 0xFFFF;
            gRaceState->keysHeld[i][j] |= 0xFFFF;
        }
        gRaceState->inputCount[i] = 1;
    }
    gRaceState->player = 0;
    race_set_state(1);
}

void race_main(void)
{
    struct GameMode *mode;
    s32 id;

    race_state_init();
    gRaceLevel = gSelectedLevel;
    gSelectedLevel = -1;
    if (level_is_boss(gRaceLevel)) {
        gGameMode.mode = 2;
        gGameMode.notesLeft[0] = 0;
        gGameMode.notesLeft[1] = 0;
        gRaceState->phase = 2;
    }
    if (gGameMode.mode == 0x20) {
        music_play(7);
        music_set_volume(127);
    } else {
        audio_halt_tune();
    }
    blend_regs_clear();
    blend_set_mode(0);
    blend_set_first(0, 16);
    blend_set_second(0x3F, 16);
    blend_lerp(0, 16, 16, 0, 0x80);
    sprite_system_reset();
    sprite_system_init(40);
    objtile_bitmap_mode_on();
    gDebugText->off = 1;
    debug_text_init();
    sprite_res_set_shared(0x1D);
    sprite_res_set_shared(0x20);
    sprite_res_set_shared(0xE2);
    sprite_res_set_shared(0xF2);
    sprite_res_set_shared(0xE6);
    sprite_res_set_shared(0x15);
    sprite_res_set_shared(0x16);
    sprite_res_set_shared(0x17);
    sprite_res_set_shared(0xA5);
    sprite_res_set_shared(0x9F);
    sprite_res_set_shared(0x9E);
    sprite_res_set_shared(0xA0);
    sprite_res_set_shared(0x11);
    id = level_get_collision(gRaceLevel);
    if (id != -1)
        track_bsp_load(id);
    id = level_get_waypoints(gRaceLevel);
    if (id != -1)
        course_points_load(id);
    race_gates_init();
    switch (gGameMode.mode) {
    case 1:
    case 2:
    case 4:
    case 8:
    case 0x10:
        break;
    case 0x20:
    case 0x40:
    case 0x80:
        camera_path_build();
        break;
    }
    course_points_free_data();
    voxel_level_init(gRaceLevel);
    mode = &gGameMode;
    racers_setup();
    obj_system_init();
    race_times_clear();
    colliders_init(gRaceLevel);
    mode->jiggyPages = 0;
    gRaceState->brightness = 0x100;
    gRaceState->brightnessShown = 0xFFFF;
    obj_layout_load(level_get_object_list_id(gRaceLevel));
    camera_spots_init();
    switch (mode->mode) {
    case 0x20:
    case 0x40:
        camera_set_mode2(4);
        camera_start(4);
        break;
    case 0x80:
        camera_set_mode2(4);
        camera_start(4);
        credits_init();
        break;
    case 1:
    case 2:
    case 4:
    case 8:
    case 0x10:
        players_create();
        break;
    }
    if (gGameMode.mode == 2)
        duel_notes_link_centre();
    hud_init();
    colliders_sort_x(3);
    sfx3d_init();
    vblank_wait();
    joypad_buffer_enable();
    irq_set_handler(0, race_vblank_intr);
    wipe_init();
    gVblanksSinceFrame = 0;
    if (gLinkActive) {
        if (link_sync_name_strict(gLinkNameRace)) {
            gNextMainMode = 0;
            gGameMode.state = 0x36;
        } else {
            link_frame_hold_on();
            rand_seed(0x3407C7A5);
        }
        gFrameCount = 0;
    }
    while (gNextMainMode == -1) {
        gRaceState->frameDone = 1;
        frame_wait();
        race_frame_commit();
        race_read_input();
        if (gLinkActive && link_get_errors()) {
            race_change_state(5);
            gGameMode.state = 0x36;
            gRaceState->nextMode = 0;
        }
        pause_update();
        if (!gWorldPaused) {
            race_frame_begin();
            obj_update_all();
            target_cursors_update();
            camera_update();
            voxel_render();
        } else {
            voxel_render();
        }
        sfx3d_update();
        hud_update();
        race_state_update();
        obj_draw_all();
        stub_0800F644();
        debug_text_draw();
        sprite_draw_all();
        oam_shadow_flush();
        brightness_update(gRaceState);
        if (gLinkActive)
            link_ack_frame();
    }
    if (gGameMode.mode == 1 && gGameMode.feReturn != 3)
        race_finish_all();
    if (gLinkActive)
        link_frame_hold_off();
    joypad_buffer_reset();
    pal_obj_mark_dirty();
    hdma_lock(0);
    frame_wait();
    race_frame_commit();
    frame_wait();
    irq_set_handler(0, vblank_handler);
    irq_set_handler(2, vcount_intr);
    hdma_stop(0);
    hdma_stop(1);
    hdma_unlock(0);
    REG16(0x04000000) &= 0x9FFF;
    obj_destroy_all();
    gWorldPaused = 0;
}

/* After frame_wait: what the last frame prepared goes to the hardware */
void race_frame_commit(void)
{
    gTextWavePhase = gVblanksSinceFrame;
    gVblanksSinceFrame = 0;
    pal_bg_upload();
    pal_obj_upload();
    if (gLinkSafeCopy)
        oam_commit_cpu();
    else
        oam_dma_commit();
    sprite_flicker_update();
    obj_palettes_pulse();
    hud_tile_queue_swap();
}

void race_vblank_intr(void)
{
    struct LensFlare flare;

    vblank_handler();
    if (gRaceState->frameDone) {
        gRaceState->frameDone = 0;
    } else {
        sprite_flicker_update();
        obj_palettes_pulse();
    }
    switch (gRaceState->wipe) {
    case 0:
        break;
    case 1:
        if (wipe_update())
            gRaceState->wipe = 0;
        break;
    case 2:
        if (wipe_pulse_update())
            gRaceState->wipe = 0;
        break;
    case 3:
        if (wipe_hold_update())
            gRaceState->wipe = 0;
        break;
    case 4:
        if (wipe_lines_update(gRaceState->wipeLines))
            gRaceState->wipe = 0;
        break;
    case 5: {
        /* the sun; three discs on the line through the middle of the screen */
        s32 x = gView.yaw[1] + 0x78 & 0xFF;
        s32 dx = 0x78 - x;
        s32 y = 80;

        if (voxel_pixel_is_sky(x >> 1, 20)) {
            flare.x[0] = 0x78 + (dx >> 4);
            flare.y[0] = 0x53;
            flare.size[0] = 0x10;
            flare.x[1] = 0x78 + (dx >> 2);
            flare.y[1] = 0x5F;
            flare.size[1] = 0x40;
            flare.x[2] = 0x78 + (dx * 3 >> 2);
            flare.y[2] = 0x7D;
            flare.size[2] = 0xC0;
        } else {
            flare.x[0] = 10;
            flare.y[0] = y;
            flare.size[0] = 0x10;
            flare.x[1] = 10;
            flare.y[1] = y;
            flare.size[1] = 0x10;
            flare.x[2] = 10;
            flare.y[2] = y;
            flare.size[2] = 0x10;
        }
        lens_flare_draw(&flare);
        break;
    }
    }
    voxel_sky_hdma_update();
    hdma_vblank();
}

void race_set_state(s32 state)
{
    gRaceState->oldState = gRaceState->state;
    gRaceState->state = state;
    gRaceState->stateStep = 0;
}

void race_change_state(s32 state)
{
    if (gRaceState->state != state) {
        gRaceState->oldState = gRaceState->state;
        gRaceState->state = state;
        gRaceState->stateStep = 0;
    }
}

void race_leave_to_mode(void)
{
    gNextMainMode = gRaceState->nextMode;
}

void race_state_update(void)
{
    s32 shape;

    switch (gRaceState->state) {
    case 1:
        gPauseAllowed = 0;
        if (gRaceState->stateStep == 0) {
            gRaceState->brightness = 0x100;
            if (gGameMode.mode == 0x20) {
                if (gRaceLevel == 14)
                    shape = 2;
                else
                    shape = gRaceEndWipeShapes[rand(9)];
            } else if (gGameMode.mode == 0x80) {
                shape = 14;
            } else {
                shape = gRaceEndWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]];
            }
            wipe_start(shape, 1);
            gRaceState->wipe = 1;
            gRaceState->stateStep = 1;
        }
        if (gRaceState->wipe == 0) {
            gJoyHeld.noReset = 0;
            switch (gGameMode.mode) {
            case 1:
            case 2:
            case 4:
            case 8:
            case 0x10:
                race_set_state(2);
                break;
            case 0x20:
            case 0x40:
                race_set_state(4);
                break;
            case 0x80:
                race_set_state(3);
                break;
            }
        }
        break;
    case 2:
        break;
    case 3:
        gPauseAllowed = 0;
        credits_update();
        break;
    case 4:
        gPauseAllowed = 0;
        race_flyby_key_skip();
        break;
    case 5:
        gPauseAllowed = 0;
        if (gRaceState->stateStep == 0) {
            if (gGameMode.mode == 0x20)
                shape = gRaceEndWipeShapes[rand(9)];
            else if (gGameMode.mode == 0x80)
                shape = 14;
            else
                shape = gRaceEndWipeShapes[gGameMode.chosenChars[gGameMode.myLinkId]];
            wipe_start(shape, 0);
            gRaceState->wipe = 1;
            gRaceState->stateStep = 1;
        }
        if (gRaceState->wipe == 0) {
            gRaceState->brightness = 0;
            if (gGameMode.mode == 0x40)
                gGameMode.mode = 1;
            race_leave_to_mode();
        }
        break;
    }
}

s32 level_is_playable_thunk(s32 level)
{
    return level_is_playable(level);
}

/* Levels 46-53: the champion stages */
s32 level_is_boss(s32 level)
{
    switch (level) {
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
        return 1;
    default:
        return 0;
    }
}

/* The tune of a page of the front end or of a course */
void page_music_play(s32 page)
{
    s32 tune = -1;

    switch (page) {
    case 1:
    case 2:
    case 3:
    case 9:
    case 11:
    case 13:
        tune = 7;
        break;
    case 14:
    case 17:
    case 29:
    case 30:
    case 33:
    case 45:
        tune = 0;
        break;
    case 15:
    case 21:
    case 24:
    case 31:
    case 37:
    case 40:
        tune = 2;
        break;
    case 16:
    case 20:
    case 32:
    case 36:
        tune = 4;
        break;
    case 10:
        tune = 6;
        break;
    case 5:
        tune = 8;
        break;
    case 53:
        break;
    }
    music_play_if_new(tune);
    music_set_volume(music_volume_calc());
}

void race_exit(void)
{
    gRaceState->nextMode = 0;
    gRaceState->flags &= ~0x10;
    gRaceState->brightness = 0x100;
    pause_quit_state_set();
    race_set_state(5);
}

/* Returns the first level of the credits */
s32 credits_reset(void)
{
    gGameMode.creditsTimer = 0;
    gGameMode.creditsEntry = 0;
    gGameMode.creditsBg2Off = 0;
    gGameMode.creditsBg2Change = 0;
    return 18;
}

void credits_init(void)
{
    REG16(0x04000020) = 0x200;
    text_block_load(10000, 0);
    text_icons_init();
    pal_nofade_set_all();
    pal_nofade_clear(12);
    gGameMode.creditsText = -1;
    gGameMode.creditsFade = 0;
    gGameMode.creditsTimer = 0;
    if (gGameMode.creditsBg2Change) {
        gGameMode.creditsBg2Off ^= 1;
        gGameMode.creditsBg2Change = 0;
        credits_bg2_toggle();
    }
    voxel_set_view_distance(420);
}

void credits_update(void)
{
    const struct CreditsEntry *entry;
    s32 next;

    credits_bg2_toggle();
    next = 0;
    if (gJoyHeld.held & 9) {
        race_exit();
        return;
    }
    switch (gGameMode.creditsFade) {
    case 0:
        if (gGameMode.creditsTimer)
            gGameMode.creditsTimer--;
        else
            next = 1;
        break;
    case 1:
        gRaceState->brightness += 8;
        if (gRaceState->brightness > 0xFF) {
            gRaceState->brightness = 0x100;
            gGameMode.creditsFade = 2;
        }
        sprite_draw_at(gGameMode.creditsText, gGameMode.creditsX, gGameMode.creditsY, 0);
        break;
    case 2:
        if (gGameMode.creditsTimer)
            gGameMode.creditsTimer--;
        else
            gGameMode.creditsFade = 3;
        sprite_draw_at(gGameMode.creditsText, gGameMode.creditsX, gGameMode.creditsY, 0);
        break;
    case 3:
        gRaceState->brightness -= 8;
        if (gRaceState->brightness <= 0) {
            gRaceState->brightness = 0;
            gGameMode.creditsFade = 0;
        }
        sprite_draw_at(gGameMode.creditsText, gGameMode.creditsX, gGameMode.creditsY, 0);
        break;
    }
    if (!next)
        return;
    entry = &gCreditsScript[gGameMode.creditsEntry];
    switch (entry->kind) {
    case 3:
        gRaceState->brightness = 0;
        gGameMode.creditsFade = 1;
        gGameMode.creditsText = text_create_by_id(entry->a, 2);
        sprite_set_layer(gGameMode.creditsText, 0, 0);
        sprite_draw_at(gGameMode.creditsText, 0, 0, 0x40);
        gGameMode.creditsX = entry->b - gTextWidth / 2;
        gGameMode.creditsY = entry->c - gTextHeight / 2;
        gGameMode.creditsTimer = entry->time;
        gRaceState->flags |= 0x10;
        break;
    case 1:
        gGameMode.creditsFade = 0;
        gGameMode.creditsTimer = entry->a;
        break;
    case 2:
        gGameMode.creditsFade = 0;
        gGameMode.creditsTimer = 0;
        gGameMode.creditsBg2Off ^= 1;
        break;
    case 4:
        gRaceState->nextMode = 1;
        gSelectedLevel = entry->a;
        if (entry->b)
            gGameMode.creditsBg2Change = 1;
        gRaceState->flags &= ~0x10;
        gRaceState->brightness = 0x100;
        race_set_state(5);
        break;
    case 5:
        race_exit();
        break;
    }
    gGameMode.creditsEntry++;
}

void race_flyby_key_skip(void)
{
    s32 pressed = 0;
    s32 i;

    for (i = 0; i < gRaceState->inputCount[0]; i++) {
        if (gRaceState->keysPressed[0][i] & 9)
            pressed = 1;
    }
    if (pressed) {
        switch (gGameMode.mode) {
        case 0x20:
            if (gGameMode.titleStep == 10) {
                gRaceState->nextMode = 0;
                race_set_state(5);
            }
            break;
        case 0x40:
            gSelectedLevel = gRaceLevel;
            gRaceState->nextMode = 1;
            race_set_state(5);
            break;
        }
    }
}

/* The keys of every frame since the last call; with a link those of all players, which arrive
   together so that every console works out the same race */
void race_read_input(void)
{
    s32 i, n;
    s32 prev;
    s32 held;
    s32 pressed;
    u16 now;

    if (!gLinkActive) {
        n = 0;
        prev = gRaceState->keysHeld[0][gRaceState->inputCount[0] - 1];
        while (gJoyHeld.readPos != gJoyHeld.writePos) {
            held = gJoyHeld.buffer[gJoyHeld.readPos];
            pressed = held & ~prev;
            if (pressed & 8)
                gRaceState->pauseRequest ^= 1;
            gRaceState->keysPressed[0][n] = pressed;
            gRaceState->keysHeld[0][n] = held;
            n++;
            prev = held;
            gJoyHeld.readPos++;
            if (gJoyHeld.readPos == 10)
                gJoyHeld.readPos = 0;
        }
        gRaceState->inputCount[0] = n;
    } else {
        struct RacePacket packet;
        u16 keys[10];
        s32 j, count;

        n = 0;
        while (gJoyHeld.readPos != gJoyHeld.writePos) {
            keys[n] = gJoyHeld.buffer[gJoyHeld.readPos];
            n++;
            gJoyHeld.readPos++;
            if (gJoyHeld.readPos == 10)
                gJoyHeld.readPos = 0;
        }
        count = link_player_count();
        if (!gLinkVblankResult) {
            if (n > 7) {
                gRaceState->packet.keys[0] = keys[n - 1];
                gRaceState->packet.count = 1;
            } else {
                for (i = 0; i < n; i++)
                    gRaceState->packet.keys[i] = keys[i];
                gRaceState->packet.count = n;
            }
            link_send(&gRaceState->packet);
            for (i = 0; i < count; i++) {
                link_recv(&packet, sizeof(packet), i);
                if (packet.count > 7)
                    packet.count = 7;
                prev = gRaceState->keysHeld[i][gRaceState->inputCount[i] - 1];
                for (j = 0; j < packet.count; j++) {
                    held = packet.keys[j];
                    pressed = held & ~prev;
                    now = held;
                    if (!gRaceState->paused && pressed & 8) {
                        gRaceState->pauseRequest ^= 1;
                        gRaceState->player = i;
                        pressed ^= 8;
                    }
                    gRaceState->keysPressed[i][j] = pressed;
                    gRaceState->keysHeld[i][j] = now;
                    prev = held;
                }
                gRaceState->inputCount[i] = packet.count;
            }
        }
        if (gRaceState->linkWait) {
            for (i = 0; i < count; i++) {
                gRaceState->keysHeld[i][0] |= 0xFFFF;
                gRaceState->inputCount[i] = 1;
            }
            gRaceState->player = 0;
            gRaceState->pauseRequest = 0;
            gRaceState->linkWait--;
        }
    }
}

#endif
