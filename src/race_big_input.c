/* The keys of all players, from the console or through the link cable */
#include "object.h"
#include "main.h"
#include "link.h"

/* What the players send each other */
struct InputPacket {
    /* 00 */ u16 held;
    /* 02 */ u16 pressed;
    /* 04 */ s32 phase;
    /* 08 */ u32 ticks;
};

extern volatile s8 gLinkVblankResult;
extern s32 gRaceInputDelay;
extern s32 gPausePlayer;
extern u16 gInputPressed;
extern u16 gInputHeld;
extern vu32 gPlayerRaceTicks[4];

void vblank_wait(void);
void keys_read(void);
s32 link_playback_active_stub(void);
s32 link_playback_mask_stub(void);
s32 link_playback_skip_stub(void);
void link_playback_keys_stub(s32 player, u16 *held, u16 *pressed);
void link_record_skip_stub(s32 skip);
void link_record_keys_stub(s32 player, u16 held, u16 pressed);
void link_record_mask_stub(s32 mask);

void race_input_update(void)
{
    struct InputPacket packet;
    s32 i, mask, phases;
    u32 frame;

    vblank_wait();
    if (gLinkMode) {
        if (link_playback_active_stub()) {
            gLinkVblankResult = link_playback_skip_stub();
        } else {
            link_record_skip_stub(gLinkVblankResult != 0);
        }
        frame = gFrameCount & ~0x8000;
        if (gLinkVblankResult) {
            gFrameCount = frame | 0x8000;
            gLinkVblankResult--;
        } else {
            gFrameCount = frame;
        }
    }
    keys_read();
    gInputPressed = gKeysHeld.pressed;
    gInputHeld = gKeysHeld.held;
    if (gLinkMode) {
        packet.held = gInputHeld;
        packet.pressed = gInputPressed;
        packet.phase = gGameSetup.phase;
        packet.ticks = gRaceTicks;
        gRaceKeysHeld = 0;
        gRaceKeysPressed = 0;
        if (!frame_flag_get(15)) {
            if (link_playback_active_stub()) {
                phases = link_playback_mask_stub();
                for (i = 0; i < gRacePlayerCount; i++) {
                    link_playback_keys_stub(i, &gPlayerKeysHeld[i], &gPlayerKeysPressed[i]);
                    gPlayerRacePhase[i] = phases;
                    gRaceKeysHeld |= gPlayerKeysHeld[i];
                    gRaceKeysPressed |= gPlayerKeysPressed[i];
                }
            } else {
                link_send(&packet);
                mask = 0;
                for (i = 0; i < gRacePlayerCount; i++) {
                    link_recv(&packet, 12, i);
                    gPlayerKeysHeld[i] = packet.held;
                    gPlayerKeysPressed[i] = packet.pressed;
                    gPlayerRacePhase[i] = packet.phase;
                    gPlayerRaceTicks[i] = packet.ticks;
                    if (i == 0)
                        mask = packet.phase;
                    else
                        mask &= packet.phase;
                    link_record_keys_stub(i, gPlayerKeysHeld[i], gPlayerKeysPressed[i]);
                    gRaceKeysHeld |= packet.held;
                    gRaceKeysPressed |= packet.pressed;
                }
                link_record_mask_stub(mask);
            }
            if (frame_flag_get(1)) {
                gRaceKeysHeld = gPlayerKeysHeld[gPausePlayer];
                gRaceKeysPressed = gPlayerKeysPressed[gPausePlayer];
            }
        }
        if (gRaceInputDelay != 0) {
            for (i = 0; i < gRacePlayerCount; i++) {
                gPlayerKeysHeld[i] = 0;
                gPlayerKeysPressed[i] = 0;
                gPlayerRacePhase[i] = 0xFFFF;
                gPlayerRaceTicks[i] = 0;
            }
            gRaceKeysHeld = 0;
            gRaceKeysPressed = 0;
            gRaceInputDelay--;
        }
    } else {
        gPlayerKeysHeld[0] = gInputHeld;
        gPlayerKeysPressed[0] = gInputPressed;
        gPlayerRacePhase[0] = gGameSetup.phase;
        gRaceKeysHeld = gInputHeld;
        gRaceKeysPressed = gInputPressed;
    }
}
