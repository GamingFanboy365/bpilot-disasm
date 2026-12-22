/* The race monitor: creates the pieces of the display and finds the line along the track */
#include "racer.h"
#include "act_race_monitor.h"

extern s32 gRaceMonitorTimers[2];

static inline void track_nodes_start(void)
{
    s32 i;

    if (gTrackNodeCount) {
        for (i = 0; i < gGameSetup.racerCount; i++)
            RACER_INFO(gRacerObjects[i])->trackNode = gTrackNodes->prev;
    }
}

/* The number of nodes, then the nodes */
static inline void track_nodes_set(const s32 *list)
{
    if (list != NULL) {
        gTrackNodeCount = *list;
        gTrackNodes = (const struct TrackNode *)(list + 1);
        track_nodes_start();
    } else {
        gTrackNodeCount = 0;
        gTrackNodes = NULL;
    }
}

void init_race_monitor(struct Object *obj)
{
    struct MonitorData *data;
    const s32 *nodes;

    obj->flags = 5;
    obj_initialise(obj_new(9), 8);
    obj_initialise(obj_new(13), 8);
    if (gGameSetup.mode == 0)
        obj_initialise(obj_new(10), 8);
    if (gGameSetup.mode != 6) {
        if (gGameSetup.mode == 1)
            obj_initialise(obj_new(58), 8);
        else
            obj_initialise(obj_new(14), 8);
        obj_initialise(obj_new(12), 8);
    }
    if (gGameSetup.mode == 2)
        obj_initialise(obj_new(11), 8);
#ifdef VERSION_PROTO
    obj_initialise(obj_new(5), 8);
#else
    obj_initialise(obj_new(5), 9);
#endif
    gFrameCount = (gFrameCount & ~1) | 4;
    data = obj->data;
    data->state = 3;
    gGameSetup.phase = 0;
    data->timer = 160;
    data->clock = 0;
    if (gGameSetup.variant == 1)
        nodes = gLevelHeaders[gGameSetup.level].trackNodes2;
    else
        nodes = gLevelHeaders[gGameSetup.level].trackNodes;
    track_nodes_set(nodes);
    gRaceMonitorTimers[0] = 90;
    gRaceMonitorTimers[1] = 30;
}
