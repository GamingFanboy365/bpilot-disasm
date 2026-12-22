/* A plane that comes nearer again and again */
#include "object.h"

extern s32 gIntroPlaneZoom;

void introplane_zoom(struct Object *obj)
{
    if (gIntroPlaneZoom > 256)
        gIntroPlaneZoom -= 256;
    gSprites[obj->sprite].scale = gIntroPlaneZoom + 128;
    gSprites[obj->sprite].scaleY = 384 - gIntroPlaneZoom;
    gIntroPlaneZoom += 4;
}
