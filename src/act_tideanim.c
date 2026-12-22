/* Colours of the palette that move, such as the edge of the water */
#include "object.h"
#include "main.h"
#include "gba.h"

/* LevelObject.info */
struct TideAnimInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 palettes;       /* index into gTideAnimPalettes */
    /* 02 */ u8 delay;
    /* 03 */ u8 color;          /* first one */
    /* 04 */ u8 count;
    /* 05 */ u8 frames;
};

struct TideAnimData {
    u8 timer;
    u8 frame;
};

extern const u16 *const gTideAnimPalettes[8];
extern u16 gPalBuffer[512];
extern u32 gPalDirty;           /* a bit for each 16 colours */

void act_tideanim(struct Object *obj)
{
    if (((struct TideAnimData *)obj->data)->timer == 0) {
        const struct TideAnimInfo *info = (const struct TideAnimInfo *)obj->level->info;
        s32 palettes = info->palettes;
        s32 i;

        if (gGameSetup.course == 0x1D)
            palettes = 7;
        CpuSet(&gTideAnimPalettes[palettes][((struct TideAnimData *)obj->data)->frame * info->count],
               &gPalBuffer[info->color], info->count);
        for (i = ((const struct TideAnimInfo *)obj->level->info)->color >> 4; i < (((const struct TideAnimInfo *)obj->level->info)->color + 16) >> 4; i++)
            gPalDirty |= 1 << i;
        ((struct TideAnimData *)obj->data)->timer = ((const struct TideAnimInfo *)obj->level->info)->delay >> 1;
        ((struct TideAnimData *)obj->data)->frame++;
        if (((struct TideAnimData *)obj->data)->frame == ((const struct TideAnimInfo *)obj->level->info)->frames)
            ((struct TideAnimData *)obj->data)->frame = 0;
    } else {
        ((struct TideAnimData *)obj->data)->timer--;
    }
}
