/* The map of the race: markers of the racers and of the silver coins */
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"

struct MapData {
    /* 00 */ u8 state;          /* 0 waits, 1 comes in, 2 there, 3 goes out */
};
#define MAP(obj) ((struct MapData *)(obj)->data)

extern s32 gMinimapX, gMinimapY, gMinimapScale;
s32 silvercoin_is_collected(struct Object *obj);

/* These come before the map in the original file, and GCC noticed that they only read memory */
#define PURE __attribute__((pure))
const u16 *minimap_marker_palette(s32 character) PURE;
const void *minimap_marker_gfx(s32 character) PURE;
const void *minimap_marker_gfx_2(s32 character) PURE;

static inline s32 map_x(const struct Object *obj)
{
    s32 x = ((obj->x >> 8) * gMinimapScale >> 16) + gMinimapX;

    if (x < -4)
        x = -4;
    else if (x > 0x44)
        x = 0x44;
    return x;
}

static inline s32 map_y(const struct Object *obj)
{
    s32 y = ((obj->z >> 8) * gMinimapScale >> 16) + gMinimapY;

    if (y < -4)
        y = -4;
    else if (y > 0x44)
        y = 0x44;
    return y;
}

/* Sprites for the racers, then six silver coins (not in the prototype), and the map itself last */
void init_hud_map(struct Object *obj)
{
    u16 map = gLevelHeaders[gGameSetup.level].minimap;
    s32 sprite, i;

    gMinimapX = gLevelHeaders[gGameSetup.level].minimapX;
    gMinimapY = gLevelHeaders[gGameSetup.level].minimapY;
    gMinimapScale = gLevelHeaders[gGameSetup.level].minimapScale;
    if (map != 0) {
        obj->flags = 0x1001;
        MAP(obj)->state = 0;
        obj->x = 0xFA00;
        obj->y = 0x5C00;
#ifndef VERSION_PROTO
        if (gGameSetup.mode == 2)
            obj->sprite = spr_get_info(gGameSetup.racerCount + 7);
        else
#endif
            obj->sprite = spr_get_info(gGameSetup.racerCount + 1);
        sprite = obj->sprite;
        for (i = 0; i < gGameSetup.racerCount; i++) {
            gSprites[sprite].x = gSprites[sprite].y = gSprites[sprite].unk4 = 0;
            gSprites[sprite].scale = 0x100;
            gSprites[sprite].flags = 0;
            if (i < gRacePlayerCount) {
                gSprites[sprite].gfx = minimap_marker_gfx(gRaceParams.character[i]);
                gSprites[sprite].palette = minimap_marker_palette(gRaceParams.character[i]);
                gSprites[sprite].anim = 11;
            } else {
                gSprites[sprite].gfx = minimap_marker_gfx_2(gRaceParams.character[i]);
                gSprites[sprite].palette = minimap_marker_palette(gRaceParams.character[i]);
                gSprites[sprite].anim = 0;
            }
            sprite = gSpriteNext[sprite];
        }
#ifndef VERSION_PROTO
        if (gGameSetup.mode == 2) {
            for (i = 0; i < 6; i++) {
                gSprites[sprite].x = 0;
                gSprites[sprite].y = 0;
                gSprites[sprite].unk4 = 0;
                gSprites[sprite].scale = 0x100;
                gSprites[sprite].flags = 0;
                gSprites[sprite].gfx = gSpriteTable[173].gfx;
                gSprites[sprite].palette = gSpriteTable[173].palette;
                gSprites[sprite].anim = 0;
                sprite = gSpriteNext[sprite];
            }
        }
#endif
        gSprites[sprite].x = gSprites[sprite].y = gSprites[sprite].unk4 = 0;
        gSprites[sprite].scale = 0x100;
        gSprites[sprite].flags = 0;
        gSprites[sprite].gfx = gSpriteTable[map].gfx;
        gSprites[sprite].palette = gSpriteTable[map].palette;
        gSprites[sprite].anim = 0;
        obj_add_draw(obj);
    } else {
        obj_free(obj);
    }
}

void act_hud_map(struct Object *obj)
{
    s32 i, x, y, sprite;
#ifndef VERSION_PROTO
    struct Object *racer, *coin;
#endif

    sprite = obj->sprite;
    for (i = 0; i < gGameSetup.racerCount; i++) {
#ifdef VERSION_PROTO
        x = map_x(gRacerObjects[i]);
        y = map_y(gRacerObjects[i]);
        if (i < gRacePlayerCount) {
            gSprites[sprite].flags = 0;
            gSprites[sprite].anim = (((u16)(0x8800 - gRacerObjects[i]->pitch) >> 12) - 5) & 0xF;
        }
        gSprites[sprite].x = x - 4;
        gSprites[sprite].y = y - 4;
#else
        racer = gRacerObjects[i];
        x = map_x(racer);
        y = map_y(racer);
        if (bit_get(((struct RacerData *)racer->data)->flags, 18)) {
            gSprites[sprite].gfx = NULL;
            gSprites[sprite].palette = NULL;
        } else {
            if (i < gRacePlayerCount) {
                gSprites[sprite].flags = 0;
                gSprites[sprite].anim = (((u16)(0x8800 - racer->pitch) >> 12) - 5) & 0xF;
            }
            gSprites[sprite].x = x - 4;
            gSprites[sprite].y = y - 4;
        }
#endif
        sprite = gSpriteNext[sprite];
    }
#ifndef VERSION_PROTO
    if (gGameSetup.mode == 2) {
        coin = obj_find_class(27);
        for (i = 0; i < 6; i++) {
            if (coin != NULL) {
                if (silvercoin_is_collected(coin)) {
                    gSprites[sprite].gfx = NULL;
                    gSprites[sprite].palette = NULL;
                    coin = obj_find_next_class(27, coin);
                } else {
                    x = map_x(coin);
                    y = map_y(coin);
                    gSprites[sprite].x = x;
                    gSprites[sprite].y = y;
                    gSprites[sprite].unk4 = 0;
                    gSprites[sprite].gfx = gSpriteTable[173].gfx;
                    gSprites[sprite].palette = gSpriteTable[173].palette;
                    coin = obj_find_next_class(27, coin);
                }
            } else {
                gSprites[sprite].gfx = NULL;
                gSprites[sprite].palette = NULL;
            }
            sprite = gSpriteNext[sprite];
        }
    }
#endif
    switch (MAP(obj)->state) {
    case 0:
        if (gGameSetup.phase == 5)
            MAP(obj)->state = 1;
        break;
    case 1:
        if (obj->x > 0xAC00) {
            obj->x -= 0x700;
            if (obj->x < 0xAC00)
                obj->x = 0xAC00;
        } else {
            MAP(obj)->state = 2;
        }
        break;
    case 2:
        if (gGameSetup.phase == 8)
            MAP(obj)->state = 3;
        break;
    case 3:
        if (obj->x < 0xFA00)
            obj->x += 0x700;
        else
            obj_free(obj);
        break;
    }
}
