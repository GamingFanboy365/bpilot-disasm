/* The engine sounds of all planes: one looping sample each, started again when the state changes */
#include "racer.h"
/* Starts the sound of the local player's engine that belongs to its state */
void player_engine_sound_local(struct Object *obj, struct Racer *racer)
{
    s32 sample, volume, pitch;

    if (racer->engineState == 1) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        racer->enginePitch = 0x4000;
        racer->engineVolume = 0x40;
        player_engine_vol(obj);
        player_sfx_local_vol_cb2(obj);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_local_vol_cb2, player_engine_vol, obj, racer->engineSample,
                                                     racer->engineVolume, racer->enginePitch, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 2;
    } else if (racer->engineState == 3) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        volume = (racer->speed * racer->maxVolume2) >> 16;
        if (racer->maxVolume2 < volume)
            volume = racer->maxVolume2;
        RACER_INFO(obj)->engineSfx = gamesfx_play(racer->rollSample, volume, 0x10000, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 4;
    } else if (racer->engineState == 5) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        volume = (racer->speed * racer->maxVolume2) >> 16;
        if (racer->maxVolume2 < volume)
            volume = racer->maxVolume2;
        RACER_INFO(obj)->engineSfx = gamesfx_play(racer->rollSample, volume, 0x20000, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 6;
    } else if (racer->engineState == 7) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        sample = rng_a_range(0, 9) + 0x9C;
        pitch = player_engine_vol(obj);
        volume = player_sfx_local_vol_cb2(obj);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb_endcb(player_sfx_local_vol_cb2, player_engine_vol, player_engine_sample_end, obj,
                                                           sample, volume, pitch, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 9;
    } else if (racer->engineState == 8) {
        sample = rng_a_range(0, 9) + 0x9C;
        pitch = player_engine_vol(obj);
        volume = player_sfx_local_vol_cb2(obj);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb_endcb(player_sfx_local_vol_cb2, player_engine_vol, player_engine_sample_end, obj,
                                                           sample, volume, pitch, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 9;
    } else if (racer->engineState == 10) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_local_vol_cb2, NULL, obj, 0xCF, racer->engineVolume, 0x10000, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 11;
    } else if (racer->engineState == 14) {
        gamesfx_stop(&RACER_INFO(obj)->engineSfx);
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(NULL, NULL, obj, 4, 0x7F, 0x10000, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 15;
    } else if (racer->engineState == 16) {
        gamesfx_release(&RACER_INFO(obj)->engineSfx);
        racer->enginePitch = 0x4000;
        racer->engineVolume = 0x40;
        RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_local_vol_cb1, player_sfx_local_pitch_cb, obj, racer->engineSample,
                                                     racer->engineVolume, racer->enginePitch, 1, -1, 0);
        if (RACER_INFO(obj)->engineSfx != -1)
            racer->engineState = 17;
    }
}

/* The same for the plane of another player */
void player_engine_sound_remote(struct Object *obj, struct Racer *racer)
{
    s32 pitch, volume, sample;

    if (RACER_INFO(obj)->isAudible) {
        if (racer->engineState == 1) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->enginePitch = 0x4000;
            racer->engineVolume = 0x40;
            player_engine_vol(obj);
            player_sfx_local_vol_cb2(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_remote_vol_cb1, player_engine_pitch_remote, obj, racer->engineSample,
                                                         racer->engineVolume, racer->enginePitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                racer->engineState = 2;
        } else if (racer->engineState == 3) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            volume = player_sfx_remote_vol_cb2(obj);
            pitch = player_sfx_remote_pitch_cb1(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_remote_vol_cb2, player_sfx_remote_pitch_cb1, obj, racer->rollSample,
                                                         volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                racer->engineState = 4;
        } else if (racer->engineState == 5) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            volume = player_sfx_remote_vol_cb2(obj);
            pitch = player_sfx_remote_pitch_cb2(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_remote_vol_cb2, player_sfx_remote_pitch_cb2, obj, racer->rollSample,
                                                         volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                racer->engineState = 6;
        } else if (racer->engineState == 7) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            sample = rng_a_range(0, 9) + 0x9C;
            pitch = player_engine_vol(obj);
            volume = player_sfx_local_vol_cb2(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb_endcb(player_sfx_remote_vol_cb1, player_engine_pitch_remote, player_engine_sample_end, obj,
                                                               sample, volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                racer->engineState = 9;
        } else if (racer->engineState == 8) {
            sample = rng_a_range(0, 9) + 0x9C;
            pitch = player_engine_vol(obj);
            volume = player_sfx_local_vol_cb2(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb_endcb(player_sfx_remote_vol_cb1, player_engine_pitch_remote, player_engine_sample_end, obj,
                                                               sample, volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                racer->engineState = 9;
        } else if (racer->engineState == 10) {
            racer->engineState = 2;
        } else if (racer->engineState == 12) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            volume = player_sfx_local_vol_cb2(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(player_sfx_remote_vol_cb1, NULL, obj, 0xCD, volume, 0x10000, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                racer->engineState = 13;
        }
    } else {
        if (racer->engineState == 2) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 1;
        } else if (racer->engineState == 4) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 1;
        } else if (racer->engineState == 6) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 1;
        } else if (racer->engineState == 9) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 7;
        } else if (racer->engineState == 8) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 7;
        } else if (racer->engineState == 11) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 10;
        } else if (racer->engineState == 13) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            racer->engineState = 12;
        }
    }
}

/* Starts the engine sound that belongs to the state of a computer racer */
void comp_engine_sound(struct Object *obj, struct AiRacer *ai)
{
    s32 sample, volume, pitch;

    if (RACER_INFO(obj)->isAudible) {
        if (ai->engineState == 1) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->enginePitch = 0x4000;
            ai->engineVolume = 0;
            pitch = comp_sfx_pitch_cb1(obj);
            volume = comp_sfx_vol_cb1(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(comp_sfx_vol_cb1, comp_sfx_pitch_cb1, obj, ai->engineSample,
                                                         volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 2;
        } else if (ai->engineState == 3) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            sample = rng_a_range(0, 9) + 0x9C;
            pitch = comp_sfx_pitch_cb1(obj);
            volume = comp_sfx_vol_cb1(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb_endcb(comp_sfx_vol_cb1, comp_sfx_pitch_cb1, comp_engine_sample_end, obj,
                                                               sample, volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 5;
        } else if (ai->engineState == 4) {
            sample = rng_a_range(0, 9) + 0x9C;
            pitch = comp_sfx_pitch_cb1(obj);
            volume = comp_sfx_vol_cb1(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb_endcb(comp_sfx_vol_cb1, comp_sfx_pitch_cb1, comp_engine_sample_end, obj,
                                                               sample, volume, pitch, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 5;
        } else if (ai->engineState == 6) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            volume = comp_sfx_vol_cb1(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(comp_sfx_vol_cb1, NULL, obj, 0xCD, volume, 0x10000, 2, 30, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 7;
        } else if (ai->engineState == 8) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(NULL, NULL, obj, 4, 0x7F, 0x10000, 1, -1, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 9;
        } else if (ai->engineState == 10) {
            gamesfx_release(&RACER_INFO(obj)->engineSfx);
            ai->enginePitch = 0x4000;
            ai->engineVolume = 0x40;
            pitch = comp_sfx_pitch_cb2(obj);
            volume = comp_sfx_vol_cb2(obj);
            RACER_INFO(obj)->engineSfx = gamesfx_play_cb(comp_sfx_vol_cb2, comp_sfx_pitch_cb2, obj, ai->engineSample,
                                                         volume, pitch, 1, -1, 0);
            if (RACER_INFO(obj)->engineSfx != -1)
                ai->engineState = 11;
        }
    } else {
        if (ai->engineState == 2) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 1;
        } else if (ai->engineState == 5) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 3;
        } else if (ai->engineState == 4) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 3;
        } else if (ai->engineState == 7) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 6;
        } else if (ai->engineState == 9) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 8;
        } else if (ai->engineState == 11) {
            gamesfx_stop(&RACER_INFO(obj)->engineSfx);
            ai->engineState = 10;
        }
    }
}
