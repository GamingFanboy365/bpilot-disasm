/* Panel sprites of the front end by width in pixels */
#ifdef VERSION_VOXEL
#include "types.h"

extern const s32 gTitlePanelSprites[14];
extern const s32 gPanelSprites[14];

extern s32 sprite_gfx_is_compressed(s32 resource);
extern s32 sprite_gfx_is_loaded(s32 resource);
extern void sprite_gfx_load(s32 resource);
extern void sprite_res_set_shared(s32 resource);

s32 title_panel_sprite_by_width(s32 width)
{
    s32 res;

    width >>= 4;
    if (width > 13)
        res = gTitlePanelSprites[13];
    else
        res = gTitlePanelSprites[width];
    if (sprite_gfx_is_compressed(res) && !sprite_gfx_is_loaded(res))
        sprite_gfx_load(res);
    sprite_res_set_shared(res);
    return res;
}

s32 panel_sprite_by_width(s32 width)
{
    s32 n = width >> 4;
    s32 res;

    if (n > 0 && (width & 15) <= 6)
        n--;
    if (n > 13)
        res = gPanelSprites[13];
    else
        res = gPanelSprites[n];
    if (sprite_gfx_is_compressed(res) && !sprite_gfx_is_loaded(res))
        sprite_gfx_load(res);
    sprite_res_set_shared(res);
    return res;
}

s32 panel_sprite_width(s32 res)
{
    switch (res) {
    case 0x53 ... 0x60:
        return (res - 0x53) * 16 + 0x20;
    }
    return 0;
}
#endif
