#ifndef VOXEL_PALETTE_H
#define VOXEL_PALETTE_H

#include "types.h"

#define TEST_BIT(x, n) ((x) & 1 << (n))

/* gPalObjFlags */
#define PAL_OBJ_RESCALE 1       /* brightness must be applied */
#define PAL_OBJ_NOFADE 2        /* always full brightness */
#define PAL_OBJ_DIRTY 4         /* to be copied to palette RAM */

struct PalFade {
    u16 rowMask;            /* BG palettes that fade */
    s16 to;                 /* palette resources */
    s16 from;
    u8 reversed;
    u8 stepCount;           /* 0: blend every frame, else use the steps */
    u8 step;
    s32 progress;           /* up to 0x10000 */
    s32 applied;            /* progress / 256 of the palette on screen */
    u16 *steps;
    u16 source[0x100];
    u16 target[0x100];
};

struct PalObjBlend {
    s16 slot;
    s16 from;               /* palette resources */
    s16 to;
    s32 progress;
    s32 applied;
    u16 source[16];
    u16 target[16];
};

struct Brightness {
    u8 flags;
    s16 unk2;
    s16 level;
    s16 levelShown;
    s32 unk8;
    s16 red;
    s16 green;
    s16 blue;
    u16 bgMask;             /* BG palettes that stay as they are */
};

/* bits of Brightness.flags */
#define BRIGHT_PER_COLOR 0      /* multiply with red, green, blue */
#define BRIGHT_CHANGED 2
#define BRIGHT_OBJ_ONLY 4

extern u16 *gPalBgBuffer;       /* as loaded */
extern u16 *gPalBgSource;       /* what the brightness is applied to */
extern u16 *gPalBgShadow;       /* copied to palette RAM */
extern u16 *gPalObjBuffer;
extern u16 *gPalObjShadow;
extern u16 gPalBgDirty;
extern s16 gPalObjIds[16];
extern s8 gPalObjRefs[16];
extern u8 gPalObjFlags[16];
extern struct PalFade *gPalFade;
extern u8 gPalBgChanged;
extern u8 gPalNoFade[27];

extern void palette_scale_rgb(const u16 *src, u16 *dst, s32 count, s32 r, s32 g, s32 b);
extern s32 pal_sprite_nofade_test(s32 id);
extern void pal_blend(const u16 *a, const u16 *b, u16 *dst, s32 t, u32 count);
extern s32 palfade_set(s32 progress);
extern void pal_rotate(u16 *a, u16 *b, s32 first, s32 last, s32 dir);
extern s32 pal_obj_find(s32 id);
extern void palobj_blend_finish(struct PalObjBlend *p);
extern s32 palobj_blend_set(struct PalObjBlend *p, s32 progress);
extern void pal_obj_scale(s32 r, s32 g, s32 b, s32 slot);
extern void pal_obj_mark_dirty(void);
extern void pal_obj_set_rgb(s32 r, s32 g, s32 b);
extern void pal_bg_scale(s32 r, s32 g, s32 b, u16 mask);
extern void pal_bg_set_rgb(s32 r, s32 g, s32 b, u16 mask);
extern void pal_to_grey(const u16 *src, u16 *dst, u32 count);
extern void pal_obj_load(s32 slot, s32 id);
extern void pal_obj_unref(s32 slot);
extern void pal_res_unpack(s32 id, u16 *dst);
extern void pal_blend_steps(const u16 *from, const u16 *to, u16 *dst, s32 steps, s32 all);

#endif
