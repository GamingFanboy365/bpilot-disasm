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
extern const u8 gPlayerLabelGfx[];
extern const u16 gPlayerLabelPalette[16];
#ifdef VERSION_EUR
extern s8 gLanguage;
/* J1 to J4 (French, Spanish), S1 to S4 (German), G1 to G4 (Italian) */
extern const u8 gPlayerLabelGfxFrench[], gPlayerLabelGfxGerman[], gPlayerLabelGfxItalian[];
extern const u16 gPlayerLabelPaletteFrench[16], gPlayerLabelPaletteGerman[16], gPlayerLabelPaletteItalian[16];
#endif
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
    portrait->y = 0;
    portrait->unk4 = 0;
    portrait->scale = 0x100;
#ifdef VERSION_PROTO
    if (player == 0)
#else
    if (player == gLocalPlayerIndex)
#endif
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
#ifdef VERSION_EUR
        switch (gLanguage) {
        case 0:
            gSprites[sprite].gfx = gPlayerLabelGfx;
            gSprites[sprite].palette = gPlayerLabelPalette;
            break;
        case 4:
            gSprites[sprite].gfx = gPlayerLabelGfxItalian;
            gSprites[sprite].palette = gPlayerLabelPaletteItalian;
            break;
        case 1:
        case 3:
            gSprites[sprite].gfx = gPlayerLabelGfxFrench;
            gSprites[sprite].palette = gPlayerLabelPaletteFrench;
            break;
        case 2:
            gSprites[sprite].gfx = gPlayerLabelGfxGerman;
            gSprites[sprite].palette = gPlayerLabelPaletteGerman;
            break;
        }
#else
        gSprites[sprite].gfx = gPlayerLabelGfx;
        gSprites[sprite].palette = gPlayerLabelPalette;
#endif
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

void act_life_meter(struct Object *obj)
{
    s32 player, target, sprite;
    struct LifeMeterColor *color;
    u16 *palette;
    struct Sprite *portrait;
    struct Object *racer;
    s32 glow, health, n, k, r, g, b;

    switch (LIFE_METER(obj)->state) {
    case 0:
        if (gGameSetup.phase == 5)
            LIFE_METER(obj)->state = 1;
        break;
    case 1:
        obj->y += LIFE_METER(obj)->speed;
        if ((LIFE_METER(obj)->speed > 0 && obj->y >= LIFE_METER(obj)->y)
                || (LIFE_METER(obj)->speed < 0 && obj->y <= LIFE_METER(obj)->y)) {
            obj->y = LIFE_METER(obj)->y;
            LIFE_METER(obj)->state = 2;
        }
        break;
    case 2:
        target = LIFE_METER(obj)->player;
        racer = gRacerObjects[target];
        if (LIFE_METER(obj)->health > 0 && BOSS_HEALTH(racer) != LIFE_METER(obj)->health) {
            s32 health, blocks, part, i;

            sprite = obj->sprite;
            gSprites[sprite].palette = gPortraitFlashPalettes[gGameSetup.character[target]];
            LIFE_METER(obj)->flashTimer = 10;
            health = BOSS_HEALTH(racer);
            blocks = health * 48 >> 19;
            part = (health * 48 >> 16) - blocks * 8;
            if (health != 0 && health * 48 >> 16 == 0)
                part = 1;
            for (i = 0; i < 6; i++) {
                sprite = gSpriteNext[sprite];
                if (i < blocks)
                    gSprites[sprite].anim = 8;
                else if (i == blocks)
                    gSprites[sprite].anim = part;
                else
                    gSprites[sprite].anim = 0;
            }
            LIFE_METER(obj)->health = BOSS_HEALTH(racer);
        }
        if (LIFE_METER(obj)->flashTimer > 0) {
            LIFE_METER(obj)->flashTimer -= 2;
            if (LIFE_METER(obj)->flashTimer <= 0) {
                s32 character;

                LIFE_METER(obj)->flashTimer = 0;
                sprite = obj->sprite;
                portrait = &gSprites[sprite];
                character = gGameSetup.character[LIFE_METER(obj)->player];
                portrait->palette = gSpriteTable[gPortraitSprites[character]].palette;
            }
        }
        player = LIFE_METER(obj)->player;
        glow = (s16)sin_fx((u32)(gLifeMeters[player].angle << 6) >> 17);
        glow = glow * glow >> 12;
        color = gLifeMeters[player].colors;
        palette = gLifeMeters[player].palette;
        for (n = 0; n < 16; n++) {
            r = color[n].r;
            g = color[n].g;
            b = color[n].b;
            r += glow * color[n].dr >> 12;
            g += glow * color[n].dg >> 12;
            b += glow * color[n].db >> 12;
            r >>= 10;
            g >>= 10;
            b >>= 10;
            palette[n] = b << 10 | g << 5 | r;
        }
        health = LIFE_METER(obj)->health;
        if (health < 0x8000)
            gLifeMeters[player].speed = (0xB00 - ((health << 11) >> 15)) << 10;
        r = gLifeMeters[player].speed;
        gLifeMeters[player].angle = (gLifeMeters[player].angle + r * 2) & 0x3FFFFFF;
        sprite = obj->sprite;
        for (k = 0; k < 6; k++) {
            sprite = gSpriteNext[sprite];
            gSprites[sprite].palette = palette;
        }
        break;
    }
}
