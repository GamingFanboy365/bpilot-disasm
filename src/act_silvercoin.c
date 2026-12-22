/* Silver coins and their counter */
#include "object.h"
#include "main.h"
#include "animation.h"
#include "gamesfx.h"
#include "act_hud.h"

#define COINS_CHANGED 0x20      /* in gGameSetup.coins, above the number */

struct CoinData {
    /* 00 */ s32 state;         /* 0 there, 1 flying to the counter, 2 taken, -1 touched by another racer */
    /* 04 */ s32 timer;
    /* 08 */ s32 scaleSpeed;
    /* 0C */ s32 scale;         /* 16.16 */
    /* 10 */ struct Object *racer;
};

struct HudCoins {
    u32 state;
    u32 prevState;
    s32 timer;
};

/* LevelObject.info */
struct LauncherInfo {
    /* 00 */ u8 class;
    /* 01 */ u8 unk1[6];
    /* 07 */ u8 yaw;
    /* 08 */ u8 racer;
};

struct LauncherData {
    /* 00 */ s32 racer;
    /* 04 */ s32 yaw;
    /* 08 */ s32 fired;
};

extern struct HudCoins gHudCoins;
extern const u8 gCoinDigitsGfx[];
extern const u8 gCoinIconGfx[];
extern const u16 gCoinDigitsPalette[16];
extern const u16 gCoinIconPalette[16];

void init_silvercoin(struct Object *obj)
{
    s32 sprite;

    if (gGameSetup.mode != 2) {
        obj_free(obj);
        return;
    }
    obj->flags = 1;
    obj_setup_sprite(obj, 45, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
    sprite = obj->sprite;
    gSprites[sprite].scale = 64;
    do {
        if (bit_get(gSprites[sprite].flags, SPRITE_SHADOW))
            gSprites[sprite].scale = 32;
        sprite = gSpriteNext[sprite];
    } while (sprite != NO_SPRITE);
    ((struct CoinData *)obj->data)->state = 0;
    obj_set_hitbox(obj, 0x800, 0, 0, 1 << OBJ_HIT_SPHERE);
    obj_add_static_hit(obj);
}

void act_silvercoin(struct Object *obj)
{
    struct CoinData *data = obj->data;
    struct Sprite *sprite;

    switch (data->state) {
    case -1:
        if (((struct CoinData *)obj->data)->timer > 0) {
            if (((struct CoinData *)obj->data)->timer - 2 > 0)
                ((struct CoinData *)obj->data)->timer -= 2;
            else
                ((struct CoinData *)obj->data)->timer = 0;
        } else {
            ((struct CoinData *)obj->data)->state = 0;
            obj_add_static_hit(obj);
        }
        break;
    case 1:
        if (data->timer > 0) {
            if (data->timer - 2 > 0)
                data->timer -= 2;
            else
                data->timer = 0;
            data->scale += data->scaleSpeed;
            obj->x += obj->speedX;
            obj->y += obj->speedY;
            obj->z += obj->speedZ;
            data->scale += data->scaleSpeed;
            obj->x += obj->speedX;
            obj->y += obj->speedY;
            obj->z += obj->speedZ;
            sprite = &gSprites[obj->sprite];
            sprite->scale = sprite->scaleY = (u32)data->scale >> 16;
            sprite->anim = (sprite->anim + 2) & 7;
        } else {
            data->state = 2;
            gGameSetup.coins |= COINS_CHANGED;
        }
        break;
    case 2:
        if (!(gGameSetup.coins & COINS_CHANGED))
            obj_free(obj);
        break;
    }
}

#ifdef VERSION_PROTO
#define COIN_VOLUME 127
#else
#define COIN_VOLUME 200
#endif

void react_silvercoin(struct Object *obj, struct Object *other)
{
    struct CoinData *data;
    s32 sprite;

    if (other->class != CLASS_PLAYER) {
        obj_remove_static_hit(obj);
        ((struct CoinData *)obj->data)->state = -1;
        ((struct CoinData *)obj->data)->timer = 8;
        return;
    }
    obj_remove_static_hit(obj);
    obj_remove_draw(obj);
    obj_project_to_screen(obj);
    obj_add_draw(obj);
    sprite = obj->sprite;
    data = obj->data;
    data->scale = gSprites[sprite].scale << 16;
    data->timer = 32;
    data->scaleSpeed = (192 - gSprites[sprite].scale) << 11;
    obj->speedX = ((16 << 8) - obj->x) / 32;
    obj->speedY = (((gGameSetup.coins & 0xF) * 7 + 60 << 8) - obj->y) / 32;
    data->state = 1;
    gGameSetup.coins++;
    data->racer = other;
    spr_hide_shadow(sprite);
    if (gGameSetup.coins == 6)
        gamesfx_play(233, COIN_VOLUME, 0x10000, 1, 10, 0);
    else
        gamesfx_play(239, COIN_VOLUME, 0x10000, 1, 10, 0);
}

void init_hud_silvercoin(struct Object *obj)
{
    s32 sprite;
    const u8 *script;

    obj->flags = HUD_FLAGS;
    obj->x = -(16 << 8);
    obj->y = 96 << 8;
    sprite = spr_get_info(2);
    obj->sprite = sprite;
    gSprites[sprite].gfx = gCoinDigitsGfx;
    gSprites[sprite].palette = gCoinDigitsPalette;
    gSprites[sprite].x = 0;
    gSprites[sprite].y = 0;
    gSprites[sprite].unk4 = 0;
    gSprites[sprite].scale = 0x100;
    gSprites[sprite].flags = 0;
    gSprites[sprite].anim = 0;
    sprite = gSpriteNext[sprite];
    gSprites[sprite].gfx = gCoinIconGfx;
    gSprites[sprite].palette = gCoinIconPalette;
    gSprites[sprite].flags = 2;
    gSprites[sprite].x = 0;
    gSprites[sprite].y = 0;
    gSprites[sprite].unk4 = 0;
    gSprites[sprite].scale = 0x100;
    gSprites[sprite].anim = 0;
    script = gSpriteTable[153].anim;
    if (script)
        anim_get(sprite, (s32)script, script);
    obj_add_draw(obj);
    gHudCoins.state = 0;
    gHudCoins.prevState = -1;
}

void init_tnt_launcher(struct Object *obj)
{
    struct LauncherData *data;
    const struct LauncherInfo *info;

    obj->flags = 1;
    data = obj->data;
    info = (const struct LauncherInfo *)obj->level->info;
    data->racer = info->racer;
    data->yaw = info->yaw << 8;
    data->fired = 0;
}

void act_hud_silvercoin(struct Object *obj)
{
    s32 changed;

    if (gGameSetup.coins & COINS_CHANGED) {
        gGameSetup.coins &= ~COINS_CHANGED;
        gSprites[obj->sprite].anim = gGameSetup.coins & 0xF;
    }
    changed = 0;
    if (gHudCoins.state != gHudCoins.prevState) {
        gHudCoins.prevState = gHudCoins.state;
        changed = 1;
    }
    switch (gHudCoins.state) {
    case 0:
        if (gGameSetup.phase == 6)
            gHudCoins.state = 1;
        break;
    case 1:
        if (obj->x < 20 << 8) {
            if (obj->x + 0x700 > 20 << 8)
                obj->x = 20 << 8;
            else
                obj->x += 0x700;
        } else {
            gHudCoins.state = 2;
        }
        break;
    case 2:
        if (gGameSetup.phase == 8)
            gHudCoins.state = 3;
        else if (gGameSetup.coins == 6)
            gHudCoins.state = 4;
        break;
    case 5:
        if ((gHudCoins.timer & 0xF) > 10) {
            if (obj->flags & 1 << OBJ_DRAW)
                obj_remove_draw(obj);
        } else {
            if (!(obj->flags & 1 << OBJ_DRAW))
                obj_add_draw(obj);
        }
        gHudCoins.timer--;
        /* fall through */
    case 3:
        if (obj->x > -(16 << 8))
            obj->x -= 0x100;
        else
            obj_free(obj);
        break;
    case 4:
        if (changed)
            gHudCoins.timer = 128;
        if ((gHudCoins.timer & 0xF) > 10) {
            if (obj->flags & 1 << OBJ_DRAW)
                obj_remove_draw(obj);
        } else {
            if (!(obj->flags & 1 << OBJ_DRAW))
                obj_add_draw(obj);
        }
        if (gHudCoins.timer == 0)
            gHudCoins.state = 5;
        else
            gHudCoins.timer--;
        break;
    }
}
