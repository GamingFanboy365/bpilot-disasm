/* Panel sprites of the front end by width in pixels */
#include "types.h"
#include "ids.h"

extern const s32 gPanelSpritesByWidth[14];
extern const s32 gPanelSpritesByWidthSmall[14];

extern s32 spr_res_is_compressed(s32 res);
extern s32 spr_res_is_loaded(s32 res);
extern void spr_res_load(s32 res);
extern void spr_res_set_shared(s32 res);

s32 panel_sprite_by_width(s32 width)
{
    s32 res;

    width >>= 4;
    if (width > 13)
        res = SPRITE_ID(0x1F);
    else
        res = gPanelSpritesByWidth[width];
    if (spr_res_is_compressed(res) && !spr_res_is_loaded(res))
        spr_res_load(res);
    spr_res_set_shared(res);
    return res;
}

s32 panel_sprite_by_width_2(s32 width)
{
    s32 n = width >> 4;
    s32 res;

    if (n > 0 && (width & 15) <= 6)
        n--;
    if (n > 13)
        res = SPRITE_ID(0x2D);
    else
        res = gPanelSpritesByWidthSmall[n];
    if (spr_res_is_compressed(res) && !spr_res_is_loaded(res))
        spr_res_load(res);
    spr_res_set_shared(res);
    return res;
}
