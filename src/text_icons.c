/* Button symbols in texts: every frame they follow the text sprite they belong to */
#include "textbox.h"

static inline void text_icon_free(struct TextIcon *icon)
{
    s32 sprite = icon->sprite;

    icon->def = NULL;
    if (sprite != -1) {
        spr_free(sprite);
        icon->sprite = -1;
    }
}

void text_icons_update(void)
{
    struct TextIcon *icon = gTextIcons;
    s32 i;
    s32 ended;                  /* not used */

    for (i = TEXT_ICONS - 1; i >= 0; icon++, i--) {
        if (icon->def) {
            if (icon->text->res != icon->textRes) {
                text_icon_free(icon);
            } else {
                if (icon->sprite == -1) {
                    icon->sprite = spr_create(icon->def->res);
                    if (icon->sprite != -1)
                        spr_set_anim(icon->sprite, icon->def->anim, 0);
                }
                if (icon->sprite != -1) {
                    switch (icon->def->mode) {
                    case 0:
                        ended = 0;
                        break;
                    case 1:
                        ended = spr_anim_once(icon->sprite, icon->def->speed);
                        break;
                    case 2:
                        spr_anim_loop(icon->sprite, icon->def->speed);
                        break;
                    case 3:
                        spr_anim_pingpong(icon->sprite, icon->def->speed);
                        break;
                    }
                    spr_set_layer(icon->sprite, icon->text->layer - 1, icon->text->priority);
                    spr_set_pos(icon->sprite, icon->text->x + icon->x, icon->text->y + icon->y, icon->text->flags);
                }
            }
        }
    }
}
