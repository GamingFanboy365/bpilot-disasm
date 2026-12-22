/* Front end: the pages of the link cable, and the time sheet's drawing */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_frontend.h"

extern u8 gLinkSafeCopy;
extern u8 gLinkUnlockFlags[8];
extern const u8 gLinkNamePlane[];
extern const u8 gLinkNameFlags[];
extern const u8 gLinkNameInvertY[];

extern void link_start(void);
extern void link_stop(void);
extern u32 link_player_count(void);
extern void link_flags_pack(void);
extern void link_flags_or(u8 *flags);
extern void link_lobby_open(s32 minPlayers, s32 maxPlayers, const u8 *name, s32 unk0);
extern s32 link_lobby_update(void);
extern void link_lobby_close(void);
extern void link_error_box_open(void);
extern s32 link_error_box_update(void);
extern void link_error_box_close(void);
extern void link_xfer_init(struct LinkXfer *xfer, s32 size, void *src, void *dst0, void *dst1, void *dst2, void *dst3, const u8 *name);
extern s32 link_xfer_update(struct LinkXfer *xfer);

s32 state_54_link_error(void)
{
    s32 done = 0;

    switch (gMenuState->step) {
    case 0:
        fe_open_page(3);
        REG16(0x04000000) &= ~0x100;
        menu_set_background(3, 3);
        link_stop();
        gLinkActive = 0;
        gLinkSafeCopy = 0;
        link_error_box_open();
        gMenuState->step = 5;
        /* fall through */
    case 5:
        fe_bg_scroll_update();
        if (link_error_box_update()) {
            link_error_box_close();
            gMenuState->nextState = 0;
            done = 1;
        }
        break;
    }
    if (done)
        return 1;
    return 0;
}

/* A new record and its lap blink */
void timesheet_draw(void)
{
    s32 i;

    sprite_step_anim(gMenuState->resultsPanel.sprite, 0x40);
    fe_item_draw(&gMenuState->resultsPanel);
    for (i = 0; i < gGameMode.lapCount; i++) {
        fe_item_draw(&gMenuState->lapNames[i]);
        fe_item_draw(&gMenuState->lapTimes[i]);
    }
    fe_item_draw(&gMenuState->totalName);
    fe_item_draw(&gMenuState->totalTime);
    gMenuState->blink += 6;
    if (gMenuState->blink >= 0) {
        if (gMenuState->newRaceRecord) {
            gMenuState->courseRecords[0].flags &= ~0x40;
            gMenuState->courseRecords[2].flags &= ~0x40;
            gMenuState->courseRecords[4].flags &= ~0x40;
            gMenuState->totalName.flags &= ~0x40;
            gMenuState->totalTime.flags &= ~0x40;
        }
        if (gMenuState->newLapRecord) {
            gMenuState->courseRecords[1].flags &= ~0x40;
            gMenuState->courseRecords[3].flags &= ~0x40;
            gMenuState->courseRecords[5].flags &= ~0x40;
            gMenuState->lapNames[gMenuState->bestLap].flags &= ~0x40;
            gMenuState->lapTimes[gMenuState->bestLap].flags &= ~0x40;
        }
    } else {
        if (gMenuState->newRaceRecord) {
            gMenuState->courseRecords[0].flags |= 0x40;
            gMenuState->courseRecords[2].flags |= 0x40;
            gMenuState->courseRecords[4].flags |= 0x40;
            gMenuState->totalName.flags |= 0x40;
            gMenuState->totalTime.flags |= 0x40;
        }
        if (gMenuState->newLapRecord) {
            gMenuState->courseRecords[1].flags |= 0x40;
            gMenuState->courseRecords[3].flags |= 0x40;
            gMenuState->courseRecords[5].flags |= 0x40;
            gMenuState->lapNames[gMenuState->bestLap].flags |= 0x40;
            gMenuState->lapTimes[gMenuState->bestLap].flags |= 0x40;
        }
    }
    course_records_draw(1);
}

#endif
