/* Link cable: who is the master and how many consoles answer (follows link.c) */
#include "gba.h"
#include "link.h"

#define REG_SIOCNT REG16(0x04000128)
#define REG_SIOCNT32 REG32(0x04000128)
#define REG_IE REG16(0x04000200)

#define IE_TIMER3 0x40
#define IE_SERIAL 0x80

struct SioMulti {
    u32 baud : 2;
    u32 slave : 1;
    u32 ready : 1;
    u32 id : 2;
    u32 error : 1;
    u32 busy : 1;
    u32 unk8 : 24;
};

#define REG_SIOMULTI (*(volatile struct SioMulti *)0x04000128)
#define SIO_SLAVE 4
#define SIO_ID(cnt) ((cnt) >> 4 & 3)

#ifdef VERSION_PROTO
#define LINK_RESET_PLAYERS()
#else
#define LINK_RESET_PLAYERS() \
            link_player_reset(0); \
            link_player_reset(1); \
            link_player_reset(2); \
            link_player_reset(3); \
            gLink->transfers = 0;
#endif

#define LINK_CHECK_ALL(count) \
        if (gLink->status & 0x11) { \
            gLink->present = 0; \
            gLink->steady[0] = 0; \
            gLink->steady[1] = 0; \
            gLink->steady[2] = 0; \
            gLink->steady[3] = 0; \
            gLink->status |= 0xE0; \
            LINK_RESET_PLAYERS() \
        } else { \
            gLink->present |= 0x10; \
            count = link_player_check(1) + 1; \
            count += link_player_check(2); \
            count += link_player_check(3); \
        }

/* -> number of players that answer */
s32 link_poll_players(void)
{
    s32 count;
    u32 cnt;

    if (!gLink->connected) {
        struct SioMulti sio = REG_SIOMULTI;

        if (sio.ready && !sio.busy) {
            gLink->connected = 1;
            if (!sio.slave) {
                gLink->isMaster = 1;
                link_master_timer_start();
            } else {
                gLink->isMaster = 0;
            }
            gLink->myId = sio.id;
        }
    }
    if (!gLink->connected)
        return 0;
    cnt = REG_SIOCNT32;
    gLink->myId = SIO_ID(cnt);
    if (!(cnt & SIO_SLAVE) && !gLink->isMaster && gLink->transfers == 0) {
        gLink->isMaster = 1;
        link_master_timer_start();
    } else if (gLink->isMaster && (cnt & 0x30)) {
        REG_IME = 0;
        REG_IE &= ~IE_TIMER3;
        REG_IE |= IE_SERIAL;
        REG_SIOCNT |= 0x4000;
        gLink->isMaster = 0;
        REG_IME = 1;
    }
#ifdef VERSION_PROTO
    if (gLink->isMaster) {
        count = 0;
        if (gLink->transfers != 0) {
            LINK_CHECK_ALL(count);
        }
        return count;
    }
#endif
    count = 0;
    if (gLink->transfers > 4) {
        LINK_CHECK_ALL(count);
    }
    return count;
}
