/* The display of the race: place, laps, times, weapon, map; the title screen and the course preview */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_hud.h"
#include "voxel_frontend.h"
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_camera.h"
#include "voxel_link.h"

extern s16 gRaceLevel;
extern s16 gSelectedLevel;
extern const s32 gHudSprites[HUD_ELEMENTS];
extern const struct HudPos gHudPos[HUD_ELEMENTS];
extern const s32 gHudGfxGroups[HUD_ELEMENTS];
extern const u32 gHudElementBits[HUD_ELEMENTS];
extern const u32 gHudModeMasks[5];
extern const s32 gHudWeaponSprites[9];
extern const struct HudPos gMinimapOrigins[16];

extern void vcount_intr_4phase(void);
extern void race_positions_update(void);
extern void race_set_state(s32 state);
extern s32 char_icon_sprite_get(s32 character);
extern struct Sprite *sprite_ptr(s32 id);
extern u32 menu_read_input(s32 player, s32 repeat);

extern void fe_footer_create(s32 text, s32 textFrom, s32 panelFrom, s32 delay);

void hud_wrong_way_update(void);
void title_screen_update(void);
void hud_digits_set_item(struct HudTime *item, s32 element);

/* m:ss:cc; time in 1/4 frames */
void hud_time_draw(struct HudTime *item, s32 time, s32 x, s32 y, u32 flags, s32 phase)
{
    s32 minutes, seconds, hundredths, tens, tile;
    struct SpriteRes *res;
    struct SpriteAnim *anim;

    minutes = 0;
    while (time > 3599) {
        time -= 3600;
        minutes++;
    }
    seconds = 0;
    while (time > 599) {
        time -= 600;
        seconds += 10;
    }
    while (time > 59) {
        time -= 60;
        seconds++;
    }
    hundredths = time * 430 >> 8;
    res = sprite_res_get(item->res);
    tile = item->sprite->tile;
    anim = SPR_ANIM(res, 0);
    hud_tile_queue_add((u8 *)anim + anim->frames[minutes].tiles, tile, 0x40, phase);
    hud_tile_queue_add((u8 *)anim + anim->frames[10].tiles, tile + 2, 0x20, phase);
    tens = 0;
    while (seconds > 9) {
        seconds -= 10;
        tens++;
    }
    hud_tile_queue_add((u8 *)anim + anim->frames[tens].tiles, tile + 3, 0x40, phase);
    hud_tile_queue_add((u8 *)anim + anim->frames[seconds].tiles, tile + 5, 0x40, phase);
    hud_tile_queue_add((u8 *)anim + anim->frames[10].tiles, tile + 7, 0x20, phase);
    tens = 0;
    while (hundredths > 9) {
        hundredths -= 10;
        tens++;
    }
    hud_tile_queue_add((u8 *)anim + anim->frames[tens].tiles, tile + 8, 0x40, phase);
    hud_tile_queue_add((u8 *)anim + anim->frames[hundredths].tiles, tile + 10, 0x40, phase);
    sprite_set_pos_flags_p(item->sprite, x, y, flags);
}

void hud_init(void)
{
    gHud = heap_alloc(sizeof(struct Hud), 8);
    irq_set_handler(2, vcount_intr_4phase);
    hud_gfx_alloc();
    switch (gGameMode.mode) {
    case 0x10:
        gHud->elements = 0xC1B;
        break;
    case 0x20:
        gHud->elements = 0x80;
        break;
    case 0x40:
        gHud->elements = 0x100;
        break;
    case 2:
        gHud->elements = 0x200;
        break;
    case 0x80:
        gHud->elements = 0;
        break;
    default:
        gHud->elements = gHudModeMasks[gGameMode.gameType];
        break;
    }
    gHud->spriteFlags = 0;
    hud_tile_queue_clear();
    gHud->queueBuffer = 0;
    gHud->splitTimer = 0;
    gHud->split = 0;
    gHud->unk724 = 0;
    gHud->introTimer = 600;
    gHud->wrongWay = 0;
    gHud->wrongWayTimer = 20;
    hud_sprites_create();
}

void hud_update(void)
{
    hud_tile_queue_clear();
    if (!hud_is_hidden()) {
        if (gHud->elements & 1) {
            struct Object *target = gCamera.target;
            s32 i;

            race_positions_update();
            for (i = 0; i < gGameMode.racerCount; i++) {
                if (gPlayerObjects[i] == target)
                    break;
            }
            sprite_set_frame_p(gHud->sprites[HUD_PLACE], gGameMode.racers[i].rank << 8);
        }
        if (gHud->elements & 0x10) {
            struct Player *player = gCamera.target->u.player;
            s32 lap = player->lap + 1;

            if (lap > gGameMode.lapCount)
                lap = player->lap;
            sprite_set_frame_p(gHud->sprites[HUD_LAP], lap << 8);
        }
    }
    if (gHud->elements & 0x40)
        sprite_set_frame_p(gHud->sprites[HUD_JIGGIES], gGameMode.jiggyPages << 8);
    if (gHud->elements & 0x80) {
        if (gHud->introTimer == 0) {
            gHud->introTimer = 600;
            gRaceState->nextMode = 1;
            race_set_state(5);
            if (gGameMode.startPage == 29)
                gGameMode.startPage = 14;
            else
                gGameMode.startPage++;
            gSelectedLevel = gGameMode.startPage;
        } else {
            gHud->introTimer--;
        }
    }
    hud_draw();
}

/* Puts graphics into the list of the phase of the screen in which they are copied */
void hud_tile_queue_add(const void *src, s32 tile, s32 size, s32 phase)
{
    struct HudTile *entry = &gHud->queue[gHud->queued][1 - gHud->queueBuffer];

    entry->src = src;
    entry->tile = tile;
    entry->size = size;
    entry->phase = phase;
    entry->next = gHud->lists[phase][1 - gHud->queueBuffer];
    gHud->lists[phase][1 - gHud->queueBuffer] = entry;
    gHud->queued++;
}

void hud_tile_queue_swap(void)
{
    gHud->queuedShown = gHud->queued;
    gHud->queueBuffer = 1 - gHud->queueBuffer;
}

s32 vcount_line_phase(s32 line)
{
    if (line <= 29)
        return 0;
    if (line <= 79)
        return 1;
    if (line <= 126)
        return 2;
    return 3;
}

void hud_tile_queue_flush(s32 phase)
{
    struct HudTile *entry;

    for (entry = gHud->lists[phase][gHud->queueBuffer]; entry; entry = entry->next)
        gMemCopyFunc(entry->src, (void *)(0x06010000 + entry->tile * 0x20), entry->size);
}

void hud_tile_queue_clear(void)
{
    s32 i;

    gHud->queued = 0;
    for (i = 0; i < 4; i++)
        gHud->lists[i][1 - gHud->queueBuffer] = NULL;
}

s32 hud_exists(void)
{
    return gHud != NULL;
}

/* kind: -1 no icon, 0 behind, 1 before the other one */
void hud_split_time_show(s32 time, s32 character, s32 ahead, s32 frames)
{
    gHud->split = time;
    gHud->splitTimer = frames;
    if (gHud->elements & 0x20) {
        sprite_free_p(gHud->sprites[HUD_SPLIT_ICON]);
        gHud->sprites[HUD_SPLIT_ICON] = sprite_create_no_tiles_p(char_icon_sprite_get(character), gHud->tiles[HUD_SPLIT_ICON]);
        sprite_set_layer_p(gHud->sprites[HUD_SPLIT_ICON], 1, 0);
        if (ahead)
            sprite_set_frame_p(gHud->sprites[HUD_SPLIT_SIGN], 0x200);
        else
            sprite_set_frame_p(gHud->sprites[HUD_SPLIT_SIGN], 0x100);
    }
}

void hud_hide(void)
{
    gHud->spriteFlags |= 0x40;
}

void hud_show(void)
{
    gHud->spriteFlags &= ~0x40;
}

s32 hud_is_hidden(void)
{
    if (gHud->spriteFlags & 0x40)
        return 1;
    return 0;
}

/* Elements of different groups are never on the screen together and share their tiles */
void hud_gfx_alloc(void)
{
    s32 group, most, count, n;
    u32 i;

    most = 0;
    for (group = 0; group < 4; group++) {
        count = 0;
        for (i = 0; i < HUD_ELEMENTS; i++) {
            if (gHudGfxGroups[i] == group) {
                s32 res = gHudSprites[i];

                switch (i) {
                case 2:
                    gHud->tiles[2] = 0;
                    break;
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                    gHud->tiles[i] = count;
                    break;
                default:
                    gHud->tiles[i] = count;
                    count += sprite_res_get(res)->tileCount;
                    break;
                }
            }
        }
        if (count > most)
            most = count;
    }
    gHud->tileBase = objtile_alloc(most);
    for (i = 0; i < HUD_ELEMENTS; i++)
        gHud->tiles[i] += gHud->tileBase;
    for (i = 0; i < 40; i++) {
        gHud->queue[i][0].phase |= 0xFF;
        gHud->queue[i][1].phase |= 0xFF;
    }
    n = 0;
    for (i = 0; i < HUD_ELEMENTS; i++) {
        if (gHudGfxGroups[i] == n) {
            gHud->groupStarts[n] = i;
            n++;
        }
    }
    gHud->groupStarts[n] = HUD_ELEMENTS;
}

/* course counts from 13 */
static inline s32 map_sprite_get(s16 course)
{
    switch (course) {
    case 0:
    case 1:
    case 17:
        return 0x2C;
    case 2:
    case 18:
        return 0x2D;
    case 3:
    case 19:
        return 0x2E;
    case 4:
    case 20:
        return 0x2F;
    case 5:
    case 21:
        return 0x30;
    case 6:
    case 22:
        return 0x31;
    case 7:
    case 23:
        return 0x32;
    case 8:
    case 24:
        return 0x33;
    case 9:
    case 25:
        return 0x34;
    case 10:
    case 26:
        return 0x35;
    case 11:
    case 27:
        return 0x36;
    case 12:
    case 28:
        return 0x37;
    case 13:
    case 29:
        return 0x38;
    case 14:
    case 30:
        return 0x39;
    case 15:
    case 31:
        return 0x3A;
    case 16:
    case 32:
        return 0x3B;
    default:
        return -1;
    }
}

static inline s32 map_icon_sprite_get(s32 player)
{
    if (player == gGameMode.myLinkId)
        return 0x3C;
    return 0x3D;
}

void hud_sprites_create(void)
{
    u32 i;

    if (gHud->elements & 0x80) {
        if (sprite_gfx_is_compressed(0x107) && !sprite_gfx_is_loaded(0x107))
            sprite_gfx_load(0x107);
        if (sprite_gfx_is_compressed(0x106) && !sprite_gfx_is_loaded(0x106))
            sprite_gfx_load(0x106);
        if (sprite_gfx_is_compressed(0x44) && !sprite_gfx_is_loaded(0x44))
            sprite_gfx_load(0x44);
    }
    if (gHud->elements & 0x200)
        sprite_res_set_shared(0x103);
    for (i = 0; i < HUD_ELEMENTS; i++) {
        if (gHud->elements & gHudElementBits[i]) {
            if (gHudGfxGroups[i] == -1) {
                switch (i) {
                case HUD_PRESS_START:
                    gHud->sprites[HUD_PRESS_START] = sprite_ptr(text_create_by_id(18, 0x1004));
                    break;
                case HUD_LOGO:
                    switch (gGameMode.titleStep) {
                    case 0:
                        gHud->sprites[HUD_LOGO] = sprite_create_ptr(0x107);
                        gHud->logoTimer = 60;
                        break;
                    case 10:
                        gHud->sprites[HUD_LOGO] = sprite_create_ptr(gHudSprites[HUD_LOGO]);
                        break;
                    }
                    break;
                default:
                    gHud->sprites[i] = sprite_create_ptr(gHudSprites[i]);
                    break;
                }
                if (gHudElementBits[i] == 0x200)
                    sprite_set_layer_p(gHud->sprites[i], 2, 0);
                else
                    sprite_set_layer_p(gHud->sprites[i], 1, 0);
            } else {
                switch (i) {
                case HUD_WEAPON:
                    gHud->sprites[HUD_WEAPON] = NULL;
                    break;
                case HUD_MAP:
                    gHud->sprites[i] = sprite_create_no_tiles_p(map_sprite_get(gRaceLevel - 13), gHud->tiles[i]);
                    sprite_set_layer_p(gHud->sprites[i], 2, 0);
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    gHud->sprites[i] = sprite_create_no_tiles_p(map_icon_sprite_get(i - HUD_MAP_ICONS), gHud->tiles[i]);
                    sprite_set_layer_p(gHud->sprites[i], 1, 0);
                    break;
                default: {
                    s32 res = gHudSprites[i];

                    gHud->sprites[i] = sprite_create_no_tiles_p(res, gHud->tiles[i]);
                    sprite_set_layer_p(gHud->sprites[i], 1, 0);
                    if (res == 0x25)
                        gHud->sprites[i]->flags &= ~0x10000;
                    break;
                }
                }
            }
            if (i == HUD_LOGO) {
                switch (gGameMode.titleStep) {
                case 0:
                    gHud->pos[HUD_LOGO].x = -80;
                    gHud->pos[HUD_LOGO].y = 60;
                    break;
                case 10:
                    gHud->pos[HUD_LOGO].x = gHudPos[HUD_LOGO].x;
                    gHud->pos[HUD_LOGO].y = gHudPos[HUD_LOGO].y;
                    break;
                }
                gHud->logoX = gHud->pos[i].x << 8;
                gHud->logoY = gHud->pos[i].y << 8;
            } else {
                gHud->pos[i].x = gHudPos[i].x;
                gHud->pos[i].y = gHudPos[i].y;
            }
            if (i == HUD_LAP_COUNT) {
                switch (gGameMode.lapCount) {
                case 1:
                    break;
                case 3:
                    sprite_set_frame_p(gHud->sprites[HUD_LAP_COUNT], 0);
                    break;
                case 5:
                    sprite_set_frame_p(gHud->sprites[HUD_LAP_COUNT], 0x100);
                    break;
                }
            }
        } else {
            gHud->sprites[i] = NULL;
        }
    }
    if (gHud->elements & 2)
        hud_digits_set_item(&gHud->lapTime, HUD_LAP_TIME);
    if (gHud->elements & 4)
        hud_digits_set_item(&gHud->splitTime, HUD_SPLIT_TIME);
    if (gHud->elements & 0x100) {
        gMenuState = heap_alloc(sizeof(struct Fe), 8);
        gMenuState->footerShown = 0;
        if (gGameMode.gpClass == 2) {
            menu_draw_title(course_text_id_get(), 3, 4, 0);
            fe_footer_create(1, 3, 4, 0);
        } else if (gRaceLevel >= 30) {
            menu_draw_title(0x4F, 3, 4, 0);
            fe_footer_create(0, 3, 4, 0);
        } else {
            menu_draw_title(course_text_id_get(), 3, 4, 0);
        }
        sprite_set_layer(gMenuState->title.text.sprite, 25, 0);
        sprite_set_layer(gMenuState->title.panel.sprite, 25, 0);
        gMenuState->slideTimer = 0;
    }
    if (gHud->elements & 0x200) {
        blend_set_mode(0);
        blend_set_first(0, 16);
        blend_set_second(0x3F, 16);
    }
    hud_draw();
}

void fe_item_draw_raw(struct FeItem *item)
{
    sprite_draw_at(item->sprite, item->x, item->y, item->flags);
}

#define HUD_DRAW(n, extra) \
    sprite_set_pos_flags_p(gHud->sprites[n], gHud->pos[n].x, gHud->pos[n].y, gHud->spriteFlags | (extra))

void hud_laps_draw(void)
{
    HUD_DRAW(HUD_LAPS, 0x8000);
    HUD_DRAW(HUD_LAP, 0x8000);
    HUD_DRAW(HUD_LAP_COUNT, 0x8000);
}

void hud_jiggies_draw(void)
{
    sprite_anim_pingpong(sprite_index(gHud->sprites[HUD_JIGGY]), 0xC0);
    HUD_DRAW(HUD_JIGGY, 0x8000);
    HUD_DRAW(HUD_JIGGIES, 0x8000);
}

void hud_position_draw(void)
{
    u32 flags;

    if (gHud->wrongWay)
        flags = 0x40;
    else
        flags = gHud->spriteFlags | 0x8000;
    sprite_set_pos_flags_p(gHud->sprites[HUD_PLACE], gHud->pos[HUD_PLACE].x, gHud->pos[HUD_PLACE].y, flags);
}

void hud_lap_time_draw(void)
{
    if (!gHud->wrongWay)
        hud_time_draw(&gHud->lapTime, gGameMode.lapTime, gHud->pos[HUD_LAP_TIME].x, gHud->pos[HUD_LAP_TIME].y, gHud->spriteFlags, 0);
    else
        sprite_set_pos_flags_p(gHud->lapTime.sprite, gHud->pos[HUD_LAP_TIME].x, gHud->pos[HUD_LAP_TIME].y, 0x40);
}

void hud_wrong_way_draw(void)
{
    u32 flags;

    if (gHud->wrongWay && gFrameCount & 4)
        flags = gHud->spriteFlags | 0x8000;
    else
        flags = 0x40;
    sprite_set_pos_flags_p(gHud->sprites[HUD_WRONG_WAY], gHud->pos[HUD_WRONG_WAY].x, gHud->pos[HUD_WRONG_WAY].y, flags);
}

void hud_split_time_draw(void)
{
    u32 flags;

    HUD_DRAW(HUD_SPLIT_ICON, 0x8000);
    HUD_DRAW(HUD_SPLIT_SIGN, 0x8000);
    if (gHud->splitTimer)
        gHud->splitTimer--;
    flags = 0;
    if (!gHud->splitTimer || gHud->splitTimer & 4)
        flags = 0x40;
    flags |= gHud->spriteFlags;
    hud_time_draw(&gHud->splitTime, gHud->split, gHud->pos[HUD_SPLIT_TIME].x, gHud->pos[HUD_SPLIT_TIME].y, flags, 1);
    gHud->sprites[HUD_SPLIT_ICON]->flags |= flags;
    gHud->sprites[HUD_SPLIT_SIGN]->flags |= flags;
}

void hud_weapon_draw(void)
{
    u32 flags = gHud->spriteFlags;
    struct Object *obj = gCamera.target;

    if (obj->type == 2) {
        struct Player *player = obj->u.player;

        gHud->sprites[HUD_WEAPON]->flags |= 0x8000;
        if (player->weaponState == 0) {
            if (gHud->sprites[HUD_WEAPON]) {
                sprite_free_p(gHud->sprites[HUD_WEAPON]);
                gHud->sprites[HUD_WEAPON] = NULL;
            }
        } else {
            if (gHudWeaponSprites[player->weapon] != gHud->sprites[HUD_WEAPON]->res) {
                if (gHud->sprites[HUD_WEAPON]) {
                    sprite_free_p(gHud->sprites[HUD_WEAPON]);
                    gHud->sprites[HUD_WEAPON] = NULL;
                }
                gHud->sprites[HUD_WEAPON] = sprite_create_no_tiles_p(gHudWeaponSprites[player->weapon], gHud->tiles[HUD_WEAPON]);
                sprite_set_layer_p(gHud->sprites[HUD_WEAPON], 1, 0);
            }
            if (player->weaponState == 2) {
                switch (player->weapon) {
                case 5:
                case 7:
                    sprite_set_frame_p(gHud->sprites[HUD_WEAPON], 3 - player->ammo << 8);
                    break;
                }
            }
        }
    }
    sprite_set_pos_flags_p(gHud->sprites[HUD_WEAPON], gHud->pos[HUD_WEAPON].x, gHud->pos[HUD_WEAPON].y, flags);
}

/* Before a race the course is shown from the air, with its name */
void course_preview_draw(void)
{
    u32 i;

    fe_item_draw_raw(&gMenuState->title.text);
    fe_item_draw_raw(&gMenuState->title.panel);
    if (gMenuState->footerShown) {
        fe_item_draw_raw(&gMenuState->footer.text);
        fe_item_draw_raw(&gMenuState->footer.panel);
    }
    if ((s32)gFrameCount > 40 && gFrameCount & 8)
        gHud->sprites[HUD_PREVIEW_TEXT]->flags &= ~0x40;
    else
        gHud->sprites[HUD_PREVIEW_TEXT]->flags |= 0x40;
    if (gLinkActive) {
        for (i = 0; i < link_player_count(); i++)
            menu_read_input(i, 1);
    } else {
        menu_read_input(0, 0);
    }
}

void hud_boss_draw(void)
{
    s32 i;

    for (i = HUD_BOSS; i < HUD_BOSS + 4; i++)
        HUD_DRAW(i, 4);
}

void hud_minimap_draw(void)
{
    s32 i, level, course, x, y;

    HUD_DRAW(HUD_MAP, 0x8000);
    level = gRaceLevel;
    course = level - 14;
    if (course > 15)
        course -= 16;
    for (i = 0; i < gGameMode.racerCount; i++) {
        x = gMinimapOrigins[course].x;
        gHud->pos[HUD_MAP_ICONS + i].x = (gPlayerObjects[i]->x * 11 >> 16) + gMinimapOrigins[course].x;
        gHud->pos[HUD_MAP_ICONS + i].y = (gPlayerObjects[i]->z * 11 >> 16) + gMinimapOrigins[course].y;
        HUD_DRAW(HUD_MAP_ICONS + i, 0x8000);
    }
}

void hud_draw(void)
{
    switch (gGameMode.mode) {
    case 1:
        hud_wrong_way_update();
        hud_laps_draw();
        hud_position_draw();
        hud_lap_time_draw();
        hud_wrong_way_draw();
        hud_split_time_draw();
        hud_weapon_draw();
        hud_minimap_draw();
        break;
    case 4:
        hud_wrong_way_update();
        hud_laps_draw();
        hud_lap_time_draw();
        hud_wrong_way_draw();
        hud_split_time_draw();
        hud_minimap_draw();
        break;
    case 8:
        hud_wrong_way_update();
        hud_laps_draw();
        hud_jiggies_draw();
        hud_position_draw();
        hud_lap_time_draw();
        hud_wrong_way_draw();
        hud_split_time_draw();
        hud_weapon_draw();
        hud_minimap_draw();
        break;
    case 0x40:
        course_preview_draw();
        break;
    case 0x20:
        title_screen_update();
        break;
    case 2:
        hud_boss_draw();
        break;
    case 0x10:
        hud_wrong_way_update();
        hud_laps_draw();
        hud_position_draw();
        hud_lap_time_draw();
        hud_wrong_way_draw();
        hud_weapon_draw();
        hud_minimap_draw();
        break;
    case 0x80:
        break;
    }
}

void hud_digits_set_item(struct HudTime *item, s32 element)
{
    item->res = 0x24;
    item->sprite = gHud->sprites[element];
}

/* WRONG WAY after 20 frames at more than a right angle to the course */
void hud_wrong_way_update(void)
{
    struct Object *obj = gCamera.target;
    struct Player *player = obj->u.player;

    if (player->id == gGameMode.myLinkId) {
        struct Gate *gate = &gRaceState->gates[player->gate];
        s32 angle = gAtan2Func(-(gate->dx << 8), -(gate->dz << 8)) - obj->yaw & 0xFFFF;

        if (angle > 0x8000)
            angle = -angle & 0xFFFF;
        if (angle > 0x3FFF) {
            if (gHud->wrongWayTimer == 0)
                gHud->wrongWay = 1;
            else
                gHud->wrongWayTimer--;
        } else {
            gHud->wrongWayTimer = 20;
            gHud->wrongWay = 0;
        }
    }
}

/* The logo comes from the left, turns twice and stops; then the text appears */
void title_screen_update(void)
{
    switch (gGameMode.titleStep) {
    case 0:
        if (gHud->logoTimer == 0) {
            gHud->logoSpeed = 0x1C00;
            gGameMode.titleStep++;
        } else {
            gHud->logoTimer--;
        }
        break;
    case 1:
        gHud->logoSpeed -= 460;
        gHud->logoX += gHud->logoSpeed;
        if (gHud->logoX > gHudPos[HUD_LOGO].x << 8) {
            gHud->logoX = gHudPos[HUD_LOGO].x << 8;
            gHud->logoTimer = 60;
            gGameMode.titleStep++;
        }
        gHud->pos[HUD_LOGO].x = gHud->logoX >> 8;
        gHud->pos[HUD_LOGO].y = gHud->logoY >> 8;
        break;
    case 2:
        if (gHud->logoTimer == 0)
            gGameMode.titleStep++;
        else
            gHud->logoTimer--;
        break;
    case 3:
        gHud->logoSpeed += 460;
        gHud->logoX += gHud->logoSpeed;
        if (gHud->logoX > 0x14000) {
            sprite_free_p(gHud->sprites[HUD_LOGO]);
            gHud->sprites[HUD_LOGO] = sprite_create_ptr(0x106);
            sprite_set_layer_p(gHud->sprites[HUD_LOGO], 1, 0);
            sprite_set_pos_flags_p(gHud->sprites[HUD_LOGO], 0, 0, 0x40);
            gHud->logoSpeed = -0x1C00;
            gHud->logoX = 0x14000;
            gHud->logoY = 0x3C00;
            gHud->logoTimer = 30;
            gGameMode.titleStep++;
        }
        gHud->pos[HUD_LOGO].x = gHud->logoX >> 8;
        gHud->pos[HUD_LOGO].y = gHud->logoY >> 8;
        break;
    case 4:
        if (gHud->logoTimer == 0)
            gGameMode.titleStep++;
        else
            gHud->logoTimer--;
        break;
    case 5:
        gHud->logoSpeed += 460;
        gHud->logoX += gHud->logoSpeed;
        if (gHud->logoX < gHudPos[HUD_LOGO].x << 8) {
            gHud->logoX = gHudPos[HUD_LOGO].x << 8;
            gHud->logoTimer = 60;
            gGameMode.titleStep++;
        }
        gHud->pos[HUD_LOGO].x = gHud->logoX >> 8;
        gHud->pos[HUD_LOGO].y = gHud->logoY >> 8;
        break;
    case 6:
        if (gHud->logoTimer == 0)
            gGameMode.titleStep++;
        else
            gHud->logoTimer--;
        break;
    case 7:
        gHud->logoSpeed -= 460;
        gHud->logoX += gHud->logoSpeed;
        if (gHud->logoX < -0x5000) {
            sprite_free_p(gHud->sprites[HUD_LOGO]);
            gHud->sprites[HUD_LOGO] = sprite_create_ptr(0x44);
            sprite_set_layer_p(gHud->sprites[HUD_LOGO], 1, 0);
            sprite_set_pos_flags_p(gHud->sprites[HUD_LOGO], 0, 0, 0x40);
            gHud->logoX = gHudPos[HUD_LOGO].x << 8;
            gHud->logoY = -0x3200;
            gHud->logoSpeed = 0x1300;
            gHud->logoTimer = 30;
            gGameMode.titleStep++;
        }
        gHud->pos[HUD_LOGO].x = gHud->logoX >> 8;
        gHud->pos[HUD_LOGO].y = gHud->logoY >> 8;
        break;
    case 8:
        if (gHud->logoTimer == 0)
            gGameMode.titleStep++;
        else
            gHud->logoTimer--;
        break;
    case 9:
        gHud->logoSpeed -= 460;
        gHud->logoY += gHud->logoSpeed;
        if (gHud->logoY > gHudPos[HUD_LOGO].y << 8) {
            gHud->logoY = gHudPos[HUD_LOGO].y << 8;
            gHud->sprites[HUD_PRESS_START]->flags &= ~0x40;
            gGameMode.titleStep++;
        }
        gHud->pos[HUD_LOGO].x = gHud->logoX >> 8;
        gHud->pos[HUD_LOGO].y = gHud->logoY >> 8;
        break;
    case 10:
        text_sprite_wave_on(sprite_index(gHud->sprites[HUD_PRESS_START]));
        break;
    }
    HUD_DRAW(HUD_LOGO, 0x8000);
    HUD_DRAW(HUD_PRESS_START, 0x8000);
    if (gGameMode.titleStep < 10)
        gHud->sprites[HUD_PRESS_START]->flags |= 0x40;
}

#endif
