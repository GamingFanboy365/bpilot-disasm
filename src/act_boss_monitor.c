/* The course of a boss race: start, finish, result */
#include "boss.h"

/* Object.data of a marker, see act_boss_marker.c */
struct BossMarker {
    s32 sprite;
    s32 unk4[2];
    s32 visible;            /* init_boss_marker makes it 1 after all */
};

void init_boss_monitor(struct Object *obj)
{
    struct Object *marker;
    s32 *data;

    obj->flags = 5;
    marker = obj_new(0x37);
    ((struct BossMarker *)marker->data)->sprite = 0;
    marker->y = 0xAE00;
    marker->x = 0x6000;
    ((struct BossMarker *)marker->data)->visible = 0x8400;
    obj_initialise(marker, 8);
    marker = obj_new(0x37);
    ((struct BossMarker *)marker->data)->sprite = 1;
    marker->y = 0xC000;
    marker->x = 0x6000;
    ((struct BossMarker *)marker->data)->visible = 0x9600;
    obj_initialise(marker, 8);
    obj_initialise(obj_new(5), 8);
    gGameSetup.phase = 0;
    data = obj->data;
    data[1] = 0;
    data[0] = 0xA0;
    gFrameCount = (gFrameCount & ~1) | 4;
}
