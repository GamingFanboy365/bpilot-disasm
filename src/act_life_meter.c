/* The life meters of a boss fight: a portrait and five blocks that glow faster with less health */
#include "boss.h"

struct LifeMeterColor {
    s16 r, g, b;        /* 6.10 */
    s16 dr, dg, db;     /* to the other end of the glow */
};

struct LifeMeter {
    /* 00 */ s32 angle;
    /* 04 */ s32 speed;
    /* 08 */ struct LifeMeterColor colors[16];
    /* C8 */ u16 palette[16];
};

/* Object.data */
struct LifeMeterData {
    /* 00 */ s32 player;
    /* 04 */ s32 state;         /* 0 waits, 1 slides in, 2 in place */
    /* 08 */ s32 speed;
    /* 0C */ s32 y;             /* where it stops */
    /* 10 */ s32 health;        /* as shown */
    /* 14 */ s32 flashTimer;
};

#define LIFE_METER(obj) ((struct LifeMeterData *)(obj)->data)

extern struct LifeMeter gLifeMeters[2];
extern const u16 gLifeMeterPalette[16];
extern const u16 gLifeMeterGlowPalette[16];
extern const u16 gLifeMeterPaletteLocal[16];
extern const u8 gLifeMeterGfx[];
extern const u8 gBossFaceGfx[];
extern const u16 gBossFacePalette[16];
extern const s32 gPortraitSprites[9];
extern const s32 gPortraitOffsetX[9];
extern const u16 *const gPortraitFlashPalettes[9];

void init_life_meter(struct Object *obj)
{
    s32 r, g, b, r2, g2, b2;
    s32 i;
    s32 character;
    s32 image;
    const u16 *glow;
    struct LifeMeterColor *colors;
    const u16 *palette;
    const struct SpriteInfo *info;
    s32 sprite;
    struct Sprite *portrait;
    s32 player;

    obj->flags = 0x1001;
    LIFE_METER(obj)->state = 0;
    LIFE_METER(obj)->health = 0x10000;
    if (LIFE_METER(obj)->y > obj->y)
        LIFE_METER(obj)->speed = 0x700;
    else
        LIFE_METER(obj)->speed = -0x700;
    player = LIFE_METER(obj)->player;
    character = gGameSetup.character[player];
    if (player != 0 && gGameSetup.mode != 6)
        obj->sprite = spr_get_info(7);
    else
        obj->sprite = spr_get_info(8);
    sprite = obj->sprite;
    image = gPortraitSprites[character];
    portrait = gSprites;
    portrait += sprite;
    info = &gSpriteTable[image];
    portrait->gfx = info->gfx;
    portrait->flags = info->type;
    portrait->palette = info->palette;
    portrait->anim = 0;
    portrait->x = gPortraitOffsetX[character];
    portrait->scale = 0x100;
    portrait->y = 0;
    portrait->unk4 = 0;
    if (player == gLocalPlayerIndex)
        palette = gLifeMeterPaletteLocal;
    else
        palette = gLifeMeterPalette;
    for (i = 0; i < 6; i++) {
        sprite = gSpriteNext[sprite];
        gSprites[sprite].gfx = gLifeMeterGfx;
        gSprites[sprite].flags = 0;
        gSprites[sprite].anim = 8;
        gSprites[sprite].y = -4;
        gSprites[sprite].unk4 = 0;
        gSprites[sprite].palette = palette;
        gSprites[sprite].x = i * 8 + 8;
        gSprites[sprite].scale = 0x100;
    }
    if (player == 0 || gGameSetup.mode == 6) {
        sprite = gSpriteNext[sprite];
        gSprites[sprite].x = -20;
        gSprites[sprite].y = 0;
        gSprites[sprite].unk4 = 0;
        gSprites[sprite].scale = 0x100;
        gSprites[sprite].flags = 0;
        gSprites[sprite].gfx = gBossFaceGfx;
        gSprites[sprite].palette = gBossFacePalette;
        gSprites[sprite].anim = player;
    }
    obj_add_draw(obj);
    glow = gLifeMeterGlowPalette;
    colors = gLifeMeters[player].colors;
    for (i = 0; i < 16; i++) {
        r = palette[i] & 31;
        g = palette[i] >> 5 & 31;
        b = palette[i] >> 10 & 31;
        r2 = glow[i] & 31;
        g2 = glow[i] >> 5 & 31;
        b2 = glow[i] >> 10 & 31;
        colors[i].r = r << 10;
        colors[i].g = g << 10;
        colors[i].b = b << 10;
        colors[i].dr = (r2 - r) << 10;
        colors[i].dg = (g2 - g) << 10;
        colors[i].db = (b2 - b) << 10;
    }
    gLifeMeters[player].speed = 0;
    gLifeMeters[player].angle = 0;
}
