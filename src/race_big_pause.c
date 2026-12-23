/* The pause: START stops the race, the menu goes on, restarts or quits */
#include "object.h"
#include "main.h"
#include "gamesfx.h"
#include "animation.h"
#include "act_pause.h"

struct PauseData {
    /* 00 */ u8 frames;         /* gFrameCount at the pause */
    /* 01 */ u8 choice;         /* 0 go on, 1 restart, 2 quit */
    /* 02 */ u8 unk2;
    /* 03 */ u8 flash;          /* a lightning flash was on */
};
#define PAUSE(o) ((struct PauseData *)(o)->data)

extern vu32 gPalDirty;
void hud_messages_hide(void);
void hud_messages_show(void);
void pause_quit_state_set(void);
void fade_update(void);

#ifdef VERSION_PROTO
#define SFX_PAUSE 0xA8
#define PHASE_IN_RACE(phase) ((phase) == 6 || (phase) == 7)
#else
#define SFX_PAUSE 0xC5
#define PHASE_IN_RACE(phase) ((u32)(phase) > 5)
#endif

#ifdef VERSION_EUR
extern s8 gLanguage;

static inline s32 pause_sprite(void)
{
    s32 sprite = -1;

    switch (gLanguage) {
    case 0:
        sprite = 40;
        break;
    case 1:
        sprite = 184;
        break;
    case 2:
        sprite = 185;
        break;
    case 3:
        sprite = 186;
        break;
    case 4:
        sprite = 187;
        break;
    }
    return sprite;
}
#else
#define pause_sprite() 40
#endif

void act_pause(struct Object *obj)
{
    s32 changed, i;
#ifndef VERSION_PROTO
    s32 player;
    struct Object *racer;
#endif

    if (frame_flag_get(1)) {
        changed = 0;
        if (gPauseState.state != gPauseState.prevState) {
            gPauseState.prevState = gPauseState.state;
            changed = 1;
        }
        switch (gPauseState.state) {
        case 0:
            if (changed) {
                obj_setup_sprite(obj, pause_sprite(), SETUP_ANIM | SETUP_PALETTE);
            } else {
                gSprites[obj->sprite].anim = PAUSE(obj)->choice + 1;
                if ((gRaceTicks & 0xF) > 10)
                    gSprites[obj->sprite].anim = 0;
                if (bit_get(gRaceKeysPressed, 6) && PAUSE(obj)->choice != 0) {
                    PAUSE(obj)->choice--;
                    gamesfx_play(0xAE, 127, 0x10000, 0, 10, 0);
                } else if (bit_get(gRaceKeysPressed, 7) && PAUSE(obj)->choice < 2) {
                    PAUSE(obj)->choice++;
                    gamesfx_play(0xAE, 127, 0x10000, 0, 10, 0);
                }
                if (gRaceKeysPressed & 9) {
                    switch (PAUSE(obj)->choice) {
                    case 1:
                        gamesfx_play(0xB9, 127, 0x10000, 0, 10, 0);
                        gPauseState.state = 1;
                        break;
                    case 2:
                        gamesfx_play(0xB9, 127, 0x10000, 0, 10, 0);
                        gPauseState.state = 2;
                        break;
                    default:
                        obj_destroy_sprite(obj);
                        hud_messages_show();
                        gFrameCount = PAUSE(obj)->frames;
                        audio_resume();
                        gamesfx_unmute_all();
                        gamesfx_play(SFX_PAUSE, 127, 0x10000, 0, 10, 0);
                        if (PAUSE(obj)->flash) {
                            race_flag_set(RACE_FLASH);
                            gPalDirty = -1;
                        }
                        break;
                    }
                }
            }
            break;
        case 1:
            if (changed) {
                obj_destroy_sprite(obj);
                obj_initialise(obj_new(60), 0);
            }
            break;
        case 2:
            if (changed) {
                obj_destroy_sprite(obj);
                obj_initialise(obj_new(61), 0);
            }
            break;
        case 3:
            if (changed)
                fade_to_black();
            if (race_flag_get(RACE_FADE_DONE)) {
                race_flag_set(RACE_RESTART);
                gFrameCount = PAUSE(obj)->frames;
                audio_resume();
            } else {
                fade_update();
            }
            break;
        case 4:
            if (changed)
                fade_to_black();
            if (race_flag_get(RACE_FADE_DONE)) {
                race_flag_set(RACE_QUIT);
                gFrameCount = PAUSE(obj)->frames;
                audio_resume();
                pause_quit_state_set();
            } else {
                fade_update();
            }
            break;
        }
    } else if (PHASE_IN_RACE(gGameSetup.phase) && (~(gRaceFlags >> 6) & 1) && bit_get(gRaceKeysPressed, 3)) {
#ifdef VERSION_PROTO
        for (i = 0; i < gRacePlayerCount; i++)
            if (((struct RacerData *)gRacerObjects[i]->data)->finished)
                return;
        for (i = 0; i < gRacePlayerCount; i++)
            if (bit_get(gPlayerKeysPressed[i], 3)) {
                pause_player_set(i);
                break;
            }
#else
        player = 0;
        for (i = 0; i < gRacePlayerCount; i++) {
            if (bit_get(gPlayerKeysPressed[i], 3)) {
                player = i;
                break;
            }
        }
        racer = gRacerObjects[player];
        if (((struct RacerData *)racer->data)->finished)
            return;
        pause_player_set(player);
#endif
        audio_pause();
        gamesfx_stop_voice();
        gamesfx_mute_all();
        gamesfx_play(SFX_PAUSE, 127, 0x10000, 0, 10, 0);
        PAUSE(obj)->frames = gFrameCount;
        PAUSE(obj)->choice = 0;
        gPauseState.state = 0;
        gPauseState.prevState = -1;
        gFrameCount = (gFrameCount & ~7) | 2;
        PAUSE(obj)->flash = 0;
        if (race_flag_get(RACE_FLASH)) {
            PAUSE(obj)->flash = 1;
            gRaceFlags ^= 1 << RACE_FLASH;
            gPalDirty = -1;
        }
#ifndef VERSION_PROTO
        if (gGameSetup.mode == 6 || gGameSetup.mode == 4 || gGameSetup.mode == 5)
            obj_initialise(obj_new(65), 0);
#endif
        hud_messages_hide();
    }
}
