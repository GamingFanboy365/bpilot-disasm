/* Front end: the page that gathers the linked players and makes their data equal */
#include "fe_big.h"

/* Steps of the page */
enum {
#ifdef VERSION_PROTO
    LINK_LOBBY = 13,
    LINK_SEND_FLAGS,
    LINK_SEND_SEED,
    LINK_SEND_COURSES,
    LINK_READY_STEP
#else
    LINK_LOBBY = 14,
    LINK_SEND_FLAGS,
    LINK_SEND_SEED,
    LINK_SEND_COURSES,
    LINK_READY_STEP = 19
#endif
};

#ifdef VERSION_PROTO
#define LINK_READY link_record_reset
#else
#define LINK_READY link_ready_null
#endif

#define XFER ((struct LinkXfer *)gFe->linkXfer)

struct LinkXfer;

extern const u8 gLinkLobbyName[];
extern const u8 gLinkXferUnlocksName[];
extern const u8 gLinkXferCoursesName[];
extern const u8 gLinkXferSeedName[];

extern s32 link_lobby_update(void);
extern void link_lobby_open(s32 minPlayers, s32 maxPlayers, const u8 *name, s32 unk0);
extern void link_lobby_close(void);
extern void LINK_READY(void);
extern void link_start_wrapper(void);
extern void link_stop_wrapper(void);
extern void link_player_reset_wrapper(s32 player);
extern s32 link_player_count_wrapper(void);
extern s32 link_playback_active_stub(void);
extern void link_flags_or(u8 *flags);
extern void link_flags_pack(void);
extern u32 rand_sync_next(void);
extern void link_xfer_init(struct LinkXfer *xfer, s32 size, void *src, void *dst0, void *dst1, void *dst2, void *dst3,
    const u8 *name);
extern s32 link_xfer_update(struct LinkXfer *xfer);

s32 state_62_link_setup(void)
{
    s32 i;

    switch (gFe->step) {
    case 0:
        fe_open_page(3);
#ifdef VERSION_PROTO
        REG16(0x04000000) &= ~0x100;
#endif
        fe_bg_request(3, 3);
        link_start_wrapper();
        gLinkMode = 1;
        gLinkSafeDma = 1;
        if (link_playback_active_stub()) {
#ifndef VERSION_PROTO
            gSave.highestCourse = 31;
            gSave.linkHighestCourse[0] = 31;
            link_flags_pack();
#endif
            gFe->nextState = 1;
            gSave.randSeed = rand_sync_next();
            LINK_READY();
            return 1;
        }
        link_lobby_open(2, 4, gLinkLobbyName, 0);
        gFe->step = LINK_LOBBY;
        gFe->stepNew = 1;
#ifndef VERSION_PROTO
        gFe->linkBusy = 0;
#endif
    case LINK_LOBBY:
        fe_bg_scroll_update();
        if (link_lobby_update()) {
            link_lobby_close();
            gFe->step = LINK_SEND_FLAGS;
            gFe->stepNew = 1;
#ifndef VERSION_PROTO
            gFe->linkBusy = 1;
#endif
        } else if (gFe->action[gGameMode.myLinkId] == 7) {
#ifndef VERSION_PROTO
            gFe->soundCue = CUE_BACK;
#endif
            link_lobby_close();
            link_stop_wrapper();
#ifndef VERSION_PROTO
            link_player_reset_wrapper(gGameMode.myLinkId & 3);
            link_player_reset_wrapper((gGameMode.myLinkId + 1) & 3);
            link_player_reset_wrapper((gGameMode.myLinkId + 2) & 3);
            link_player_reset_wrapper((gGameMode.myLinkId + 3) & 3);
#endif
            gLinkMode = 0;
            gLinkSafeDma = 0;
            fe_windows_close();
            gFe->nextState = gFeStates[gGameMode.state].backState;
            LINK_READY();
            return 1;
        }
        break;
    case LINK_SEND_FLAGS:
        fe_bg_scroll_update();
        if (gFe->stepNew) {
            link_flags_pack();
            link_xfer_init(XFER, 9, gGameMode.linkUnlockFlags,
                gFe->linkFlags[0], gFe->linkFlags[1], gFe->linkFlags[2], gFe->linkFlags[3], gLinkXferUnlocksName);
            gFe->stepNew = 0;
        }
        if (link_xfer_update(XFER)) {
            for (i = 0; i < link_player_count_wrapper(); i++)
                link_flags_or(gFe->linkFlags[i]);
            gFe->step = LINK_SEND_SEED;
            gFe->stepNew = 1;
        }
        break;
    case LINK_SEND_SEED:
        fe_bg_scroll_update();
        if (gFe->stepNew) {
            gSave.randSeed = rand_sync_next();
            link_xfer_init(XFER, 4, &gSave.randSeed, &gSave.randSeed, 0, 0, 0,
                gLinkXferSeedName);
            gFe->stepNew = 0;
        }
        if (link_xfer_update(XFER)) {
            gFe->step = LINK_SEND_COURSES;
            gFe->stepNew = 1;
        }
        break;
    case LINK_SEND_COURSES:
        fe_bg_scroll_update();
        if (gFe->stepNew) {
            link_xfer_init(XFER, 4, &gSave.highestCourse, &gSave.linkHighestCourse[0],
                &gSave.linkHighestCourse[1], &gSave.linkHighestCourse[2], &gSave.linkHighestCourse[3],
                gLinkXferCoursesName);
            gFe->stepNew = 0;
        }
        if (link_xfer_update(XFER)) {
            s32 highest = 0;
            s32 i;

            for (i = 0; i < 4; i++) {
                s32 course = gSave.linkHighestCourse[i];

                if (course > highest)
                    highest = course;
            }
            gSave.linkHighestCourse[0] = highest;
            gFe->step = LINK_READY_STEP;
            gFe->stepNew = 1;
#ifndef VERSION_PROTO
            gFe->linkBusy = 0;
#endif
        }
        break;
    case LINK_READY_STEP:
#ifdef VERSION_PROTO
        if (gFe->stepNew) {
            gFe->stepNew = 0;
            gFe->linkWait = 0;
        }
        if (++gFe->linkWait < 10)
            break;
#endif
        gFe->nextState = 1;
        LINK_READY();
        return 1;
    }
    return 0;
}
