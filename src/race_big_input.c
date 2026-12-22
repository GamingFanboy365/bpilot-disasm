/* The keys of all players, from the console or through the link cable */
#include "object.h"
#include "main.h"
#include "link.h"

/* What the players send each other */
struct InputPacket {
    /* 00 */ u16 held;
    /* 02 */ u16 pressed;
    /* 04 */ s32 phase;
#ifndef VERSION_PROTO
    /* 08 */ u32 ticks;
#endif
};

#ifdef VERSION_PROTO
extern u8 gLinkVblankResult;
void link_record_skip(s32 skip);
void link_record_keys(s32 player, u16 held, u16 pressed);
#else
extern volatile s8 gLinkVblankResult;
#endif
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
#ifdef VERSION_PROTO
    s32 i;
#else
    s32 i, mask, phases;
#endif
    u32 frame;

    vblank_wait();
    if (gLinkMode) {
        if (link_playback_active_stub()) {
            gLinkVblankResult = link_playback_skip_stub();
        } else {
#ifdef VERSION_PROTO
            link_record_skip(gLinkVblankResult);
#else
            link_record_skip_stub(gLinkVblankResult != 0);
#endif
        }
        frame = gFrameCount & ~0x8000;
        if (gLinkVblankResult) {
            gFrameCount = frame | 0x8000;
#ifndef VERSION_PROTO
            gLinkVblankResult--;
#endif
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
#ifndef VERSION_PROTO
        packet.ticks = gRaceTicks;
#endif
        gRaceKeysHeld = 0;
        gRaceKeysPressed = 0;
        if (!frame_flag_get(15)) {
            if (link_playback_active_stub()) {
#ifndef VERSION_PROTO
                phases = link_playback_mask_stub();
#endif
                for (i = 0; i < gRacePlayerCount; i++) {
                    link_playback_keys_stub(i, &gPlayerKeysHeld[i], &gPlayerKeysPressed[i]);
#ifndef VERSION_PROTO
                    gPlayerRacePhase[i] = phases;
#endif
                    gRaceKeysHeld |= gPlayerKeysHeld[i];
                    gRaceKeysPressed |= gPlayerKeysPressed[i];
                }
            } else {
                link_send(&packet);
#ifndef VERSION_PROTO
                mask = 0;
#endif
                for (i = 0; i < gRacePlayerCount; i++) {
                    link_recv(&packet, sizeof(packet), i);
                    gPlayerKeysHeld[i] = packet.held;
                    gPlayerKeysPressed[i] = packet.pressed;
                    gPlayerRacePhase[i] = packet.phase;
#ifdef VERSION_PROTO
                    link_record_keys(i, gPlayerKeysHeld[i], gPlayerKeysPressed[i]);
#else
                    gPlayerRaceTicks[i] = packet.ticks;
                    if (i == 0)
                        mask = packet.phase;
                    else
                        mask &= packet.phase;
                    link_record_keys_stub(i, gPlayerKeysHeld[i], gPlayerKeysPressed[i]);
#endif
                    gRaceKeysHeld |= packet.held;
                    gRaceKeysPressed |= packet.pressed;
                }
#ifndef VERSION_PROTO
                link_record_mask_stub(mask);
#endif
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
#ifndef VERSION_PROTO
                gPlayerRaceTicks[i] = 0;
#endif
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
