#ifndef ACT_RACE_MONITOR_H
#define ACT_RACE_MONITOR_H

/* Object.data of the race monitor and the line along the track */
#include "types.h"

struct MonitorData {
    /* 00 */ s32 state;
    /* 04 */ s32 timer;
    /* 08 */ u32 clock;
};

struct TrackNode {
    /* 00 */ s16 x;
    /* 02 */ s16 z;
    /* 04 */ s16 next;
    /* 06 */ s16 prev;
    /* 08 */ s16 normalX;       /* of the line across the track, 8.8 */
    /* 0A */ s16 normalZ;
    /* 0C */ s32 distance;
};

extern const struct TrackNode *gTrackNodes;
extern s32 gTrackNodeCount;

#endif
