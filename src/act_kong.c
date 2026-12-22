/* The four KONG letters, their display, and the limits of the play area */
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"
#include "gamesfx.h"
#include "act_hud.h"

#define LETTER_SPRITE 10        /* K, O, N, G in gSpriteTable */

/* LevelObject.info */
struct KongInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 letter;
    /* 04 */ s32 present;       /* in sky 0 */
    /* 08 */ s32 present2;      /* in sky 1 */
};

struct KongData {
    /* 00 */ s32 state;         /* 1 flies to its place on the screen, 2 there */
    /* 04 */ s32 timer;
    /* 08 */ s32 unk8[2];
    /* 10 */ struct Object *racer;
};

struct HudKongData {
    u32 state;
    s32 timer;
};

extern s32 gAreaMinX;           /* 24.8 */
extern s32 gAreaMaxX;
extern s32 gAreaSizeX;
extern s32 gAreaMinZ;
extern s32 gAreaMaxZ;
extern s32 gAreaSizeZ;

void init_kong(struct Object *obj)
{
    s32 sprite;

    if (race_flag_get(RACE_FADING) || gGameSetup.mode != 0)
        goto unused;
    if (gGameSetup.variant == 0) {
        if (((const struct KongInfo *)obj->level->info)->present != 1)
            goto unused;
    } else if (gGameSetup.variant == 1) {
        if (((const struct KongInfo *)obj->level->info)->present2 != 1)
            goto unused;
    } else {
    unused:
        obj_free(obj);
        return;
 }
    obj->flags = 1;
    switch (((const struct KongInfo *)obj->level->info)->letter) {
    case 0:
        sprite = LETTER_SPRITE;
        break;
    case 1:
        sprite = LETTER_SPRITE + 1;
        break;
    case 2:
        sprite = LETTER_SPRITE + 2;
        break;
    default:
        sprite = LETTER_SPRITE + 3;
        break;
    }
    obj_setup_sprite(obj, sprite, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
    gSprites[obj->sprite].scale = 32;
    spr_set_shadow_size(obj->sprite);
    ((struct KongData *)obj->data)->state = 0;
    obj_set_hitbox(obj, 5 << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
    obj_add_static_hit(obj);
}

void act_kong(struct Object *obj)
{
    struct KongData *data = obj->data;

    switch (data->state) {
    case 1:
        if (data->timer > 0) {
            data->timer -= 2;
        } else {
            data->state = 2;
            ((struct RacerData *)data->racer->data)->letters |= 1 << 5;
            obj->x = (((const struct KongInfo *)obj->level->info)->letter * 32 + 72) << 8;
            obj->y = 16 << 8;
        }
        break;
    case 2:
        if (!bit_get(((struct RacerData *)data->racer->data)->letters, 5))
            obj_free(obj);
        break;
    }
}

void react_kong(struct Object *obj, struct Object *other)
{
    if (other->class == CLASS_PLAYER) {
        struct KongData *data;
        u16 sprite;

        obj_remove_static_hit(obj);
        obj_remove_draw(obj);
        obj_project_to_screen(obj);
        obj_add_draw(obj);
        sprite = obj->sprite;
        data = obj->data;
        data->timer = 32;
        obj->speedX = (((((const struct KongInfo *)obj->level->info)->letter * 32 + 72) << 8) - obj->x) / 32;
        obj->speedY = ((16 << 8) - obj->y) / 32;
        data->state = 1;
        data->racer = other;
        ((struct RacerData *)other->data)->letters |= 1 << ((const struct KongInfo *)obj->level->info)->letter | 1 << 4;
        spr_hide_shadow(sprite);
        switch (((const struct KongInfo *)obj->level->info)->letter) {
        case 0:
            gamesfx_play(0xF0, 127, 0x10000, 1, 10, 0);
            break;
        case 1:
            gamesfx_play(0xF0, 127, 0x10000, 1, 10, 0);
            break;
        case 2:
            gamesfx_play(0xF0, 127, 0x10000, 1, 10, 0);
            break;
        case 3:
            gamesfx_play(0xF0, 127, 0x10000, 1, 10, 0);
            break;
        }
    }
}

void init_hud_kong(struct Object *obj)
{
    struct HudKongData *data;
    const u8 *anim;
    s32 i, n, sprite;

    obj->flags = HUD_FLAGS;
    data = obj->data;
    data->state = 0;
    data->timer = 0;
    obj->x = 120 << 8;
    obj->y = -(16 << 8);
    n = obj->sprite = spr_get_info(4);
    for (i = 0; i < 4; i++) {
        gSprites[n].x = i * 32 - 48;
        gSprites[n].y = 0;
        gSprites[n].gfx = 0;
        gSprites[n].palette = 0;
        gSprites[n].scale = 128;
        gSprites[n].scaleY = 128;
        n = gSpriteNext[n];
    }
    anim = gSpriteTable[LETTER_SPRITE].anim;
    sprite = obj->sprite;
    if (anim)
        anim_get(sprite, (s32)anim, anim);
    anim = gSpriteTable[LETTER_SPRITE + 1].anim;
    sprite = gSpriteNext[sprite];
    if (anim)
        anim_get(sprite, (s32)anim, anim);
    anim = gSpriteTable[LETTER_SPRITE + 2].anim;
    sprite = gSpriteNext[sprite];
    if (anim)
        anim_get(sprite, (s32)anim, anim);
    anim = gSpriteTable[LETTER_SPRITE + 3].anim;
    sprite = gSpriteNext[sprite];
    if (anim)
        anim_get(sprite, (s32)anim, anim);
    obj_add_draw(obj);
}

void hits_find_play_area(void)
{
    const struct LevelArea *area = gLevelHeaders[gGameSetup.level].area;

    gAreaMinX = area->minX << 8;
    gAreaMaxX = area->maxX << 8;
    gAreaSizeX = gAreaMaxX - gAreaMinX;
    gAreaMinZ = area->minZ << 8;
    gAreaMaxZ = area->maxZ << 8;
    gAreaSizeZ = gAreaMaxZ - gAreaMinZ;
}

void init_hits(struct Object *obj)
{
    obj->flags = 1;
    obj->class = 25;
}

void act_hud_kong(struct Object *obj)
{
    struct Object *racer = gRacerObjects[gLocalPlayerIndex];
    s32 i, sprite, n;

    switch (((struct HudKongData *)obj->data)->state) {
    case 0:
        if (((struct RacerData *)racer->data)->letters & 1 << 4) {
            ((struct RacerData *)racer->data)->letters &= ~(1 << 4);
            ((struct HudKongData *)obj->data)->state = 1;
            obj->x = 120 << 8;
            obj->y = -(16 << 8);
        }
        break;
    case 1:
        if (obj->y < 16 << 8) {
            obj->y += 0x700;
            if (obj->y > 16 << 8)
                obj->y = 16 << 8;
            break;
        }
        ((struct HudKongData *)obj->data)->timer = 60;
        ((struct HudKongData *)obj->data)->state = 2;
        break;
    case 2:
        if (((struct RacerData *)racer->data)->letters & 1 << 4) {
            ((struct RacerData *)racer->data)->letters &= ~(1 << 4);
            ((struct HudKongData *)obj->data)->timer = 60;
        }
        if (bit_get(((struct RacerData *)racer->data)->letters, 5)) {
            ((struct RacerData *)racer->data)->letters &= ~(1 << 5);
            sprite = obj->sprite;
            for (i = 0; i < 4; i++) {
                if (((struct RacerData *)racer->data)->letters >> i & 1) {
                    switch (i) {
                    case 0:
                        n = LETTER_SPRITE;
                        break;
                    case 1:
                        n = LETTER_SPRITE + 1;
                        break;
                    case 2:
                        n = LETTER_SPRITE + 2;
                        break;
                    default:
                        n = LETTER_SPRITE + 3;
                        break;
                    }
                    gSprites[sprite].gfx = gSpriteTable[n].gfx;
                    gSprites[sprite].palette = gSpriteTable[n].palette;
                } else {
                    gSprites[sprite].gfx = NULL;
                    gSprites[sprite].palette = NULL;
                }
                gSprites[sprite].scale = 128;
                sprite = gSpriteNext[sprite];
            }
        }
        if (((struct HudKongData *)obj->data)->timer > 0) {
            ((struct HudKongData *)obj->data)->timer -= 2;
        } else {
            gGameSetup.letters = ((struct RacerData *)racer->data)->letters & 0xF;
            if (((struct RacerData *)racer->data)->letters == 0xF)
                ((struct HudKongData *)obj->data)->state = 4;
            else
                ((struct HudKongData *)obj->data)->state = 3;
        }
        break;
    case 3:
        if (obj->y > -(64 << 8)) {
            obj->y -= 0x700;
            if (obj->y < -(64 << 8))
                obj->y = -(64 << 8);
            break;
        }
        ((struct HudKongData *)obj->data)->state = 0;
        break;
    case 4:
        if ((((struct RacerData *)racer->data)->letters & 0xF) == 0) {
            ((struct HudKongData *)obj->data)->state = 0;
        } else {
            ((struct HudKongData *)obj->data)->timer = 25;
            ((struct HudKongData *)obj->data)->state = 5;
        }
        break;
    case 5:
    {
        s32 letters = ((struct RacerData *)racer->data)->letters & 0xF;

        if (((struct HudKongData *)obj->data)->timer > 0) {
            s32 last, bits = letters;

            ((struct HudKongData *)obj->data)->timer--;
            last = obj->sprite;
            while (bits > 1) {
                bits >>= 1;
                last = gSpriteNext[last];
            }
            gSprites[last].x += 8;
        } else {
            ((struct RacerData *)racer->data)->letters = letters >> 1;
            ((struct HudKongData *)obj->data)->state = 4;
        }
        break;
    }
    }
    obj->x += obj->speedX;
    obj->y += obj->speedY;
    obj->z += obj->speedZ;
}
