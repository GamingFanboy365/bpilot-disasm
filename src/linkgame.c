/* The game's side of the link: thin wrappers and the keys of the players */
#include "gba.h"
#include "link.h"
#include "rle.h"

#define KEY_SELECT 4
#define KEY_START 8

extern s32 gLinkGameUnk;

void link_start_wrapper(void)
{
#ifdef VERSION_PROTO
    s32 i;

    rle8_init(&gLinkRecordSkips, gLinkRecordSkipData, 2);
    for (i = 0; i < LINK_PLAYERS; i++) {
        rle16_init(&gLinkRecordKeys1[i], gLinkRecordKeys1Data[i], 2);
        rle16_init(&gLinkRecordKeys2[i], gLinkRecordKeys2Data[i], 2);
    }
#endif
    link_start();
    gLinkGameUnk = 0;
}

void link_ready_null(void)
{
}

s32 link_vblank_wrapper(void)
{
#ifdef VERSION_PROTO
    s32 result = link_vblank();

    rle8_put(&gLinkRecordSkips, result);
    return result;
#else
    return link_vblank();
#endif
}

u32 link_player_count_wrapper(void)
{
    return link_player_count();
}

void link_frame_hold_on_wrapper(void)
{
    link_frame_hold_on();
}

void link_frame_hold_off_wrapper(void)
{
    link_frame_hold_off();
}

s32 link_sync_name_wrapper(const u8 *name)
{
    return link_sync_name(name);
}

void link_ack_frame_wrapper(void)
{
    link_ack_frame();
}

u32 link_get_errors_wrapper(void)
{
    return link_get_errors();
}

u32 link_my_id_wrapper(void)
{
    return link_my_id();
}

void link_reset_sync_wrapper(void)
{
    link_reset_sync();
}

void link_player_reset_wrapper(s32 player)
{
    link_player_reset(player);
}

void link_reset_wrapper(void)
{
    link_reset();
}

void link_stop_wrapper(void)
{
    link_stop();
}

/* Recording and playing back of keys is left out of the game; the prototype still records */
#ifdef VERSION_PROTO
void link_record_keys(s32 player, s32 held, s32 pressed)
{
    rle16_put(&gLinkRecordKeys1[player], held);
    rle16_put(&gLinkRecordKeys2[player], pressed);
}

void link_record_skip(s32 skip)
{
    rle8_put(&gLinkRecordSkips, skip);
}
#endif

s32 link_playback_active_stub(void)
{
    return 0;
}

void link_record_keys_stub(void)
{
}

void link_playback_keys_stub(void)
{
}

void link_record_skip_stub(void)
{
}

s32 link_playback_skip_stub(void)
{
    return 0;
}

void link_record_mask_stub(void)
{
}

s32 link_playback_mask_stub(void)
{
    return 0;
}

/* START by any player (who: 0, the player is stored) or by one player (who: 1) */
s32 link_start_pressed(s32 *player, s32 who)
{
    s32 i;

    if (gKeysHeld.anyHeld & KEY_START) {
        if (who == 1) {
            if ((gKeysHeld.playerPressed[*player] >> 3) & 1)
                return 1;
        } else {
            *player = -1;
            for (i = 0; i < LINK_PLAYERS; i++) {
                if ((gKeysHeld.playerPressed[i] >> 3) & 1) {
                    *player = i;
                    break;
                }
            }
            if (*player != -1)
                return 1;
        }
    }
    return 0;
}

s32 link_select_pressed_by(const s32 *player)
{
    s32 i;

    if (gKeysHeld.anyHeld & KEY_SELECT) {
        for (i = 0; i < LINK_PLAYERS; i++) {
            if ((gKeysHeld.playerPressed[i] >> 2) & 1 && *player == i)
                return 1;
        }
    }
    return 0;
}

s32 link_is_my_id(const s32 *player)
{
    s32 mine = 0;

    if (*player == link_my_id())
        mine = 1;
    return mine;
}

u16 link_player_keys_pressed(const s32 *player)
{
    return gKeysHeld.playerPressed[*player];
}

u16 link_player_keys_held(const s32 *player)
{
    return gKeysHeld.playerHeld[*player];
}
