#include "textbox.h"
static inline struct TextIcon *text_icon_find_free(void)
{
    struct TextIcon *icon = gTextIcons;
    s32 i, n;

    for (i = 0; i < TEXT_ICONS; icon++) {
        if (icon->def == NULL)
            return icon;
        i = i++;
    }
    return NULL;
}
s32 text_icon_place(u8 code, s16 x, s16 y, struct Sprite *text, struct Font *font)
{
    const struct TextIconDef *def = gTextIconTable;
    struct TextIcon *icon;
    u32 i;

    for (i = 0; i < 9; def++, i++) {
        if (def->code == code) {
            icon = text_icon_find_free();
            if (icon) {
                icon->unk2 = 0;
                icon->text = text;
                icon->textRes = text->res;
                icon->def = def;
                icon->x = x;
                icon->y = y + font->lineHeight;
                icon->sprite = -1;
                return def->width;
            }
            break;
        }
    }
    return 0;
}
