/* Debug menu: level select, sprite viewer and page viewer */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_sprite.h"
#include "voxel_debug.h"
#include "voxel_camera.h"

struct DebugMenu {
    /* 00 */ s32 row;           /* 0 level, 1 sprite viewer */
    /* 04 */ s16 sprite;        /* -1: none */
    /* 06 */ s16 scale;
    /* 08 */ s16 flip;
    /* 0A */ s16 x;
    /* 0C */ s16 y;
    /* 0E */ s16 angle;
    /* 10 */ s16 res;
    /* 12 */ s16 anim;
    /* 14 */ s16 speed;
    /* 16 */ s16 viewer;        /* the sprite viewer is open */
    /* 18 */ s16 labels[9];
    /* 2C */ char *buf;
    /* 30 */ s16 scanlines;     /* time for the tiles of the sprite */
};

#define DMA_COPY32 0x84000000

#define KEY_A 1
#define KEY_B 2
#define KEY_SELECT 4
#define KEY_START 8
#define KEY_RIGHT 0x10
#define KEY_LEFT 0x20
#define KEY_UP 0x40
#define KEY_DOWN 0x80
#define KEY_R 0x100
#define KEY_L 0x200

#define HELD(k) (gJoyHeld.held & (k))
#define PRESSED(k) (gJoyHeld.pressed & (k))

extern struct DebugMenu *gDebugMenu;
extern s16 gSelectedLevel;
extern s32 gNextMainMode;
extern struct { s32 mode; u8 unk4[0x28]; s8 chosenChars[4]; u8 unk30[0xB4]; u8 myLinkId; u8 unkE5; s16 racerCount; } gGameMode;
extern s32 gScanlinesUsed;
extern u16 *gPalBgShadow;
extern u16 gPalBgDirty;
extern u16 *gPalObjBuffer;
extern const s32 gFirstLevel;
extern const s32 gLevelCount;
extern const char gStrLevel[], gStrSpriteViewer[], gFmtLevel[];
extern const char gStrSprNum[], gStrAnim[], gStrFrame[], gStrSpd[], gStrBanks[];
extern const char gStrScale[], gStrDma[], gStrXoff[], gStrYoff[];

extern void sprite_system_reset(void);
extern void obj_system_init(void), obj_update_all(void), obj_draw_all(void);
extern void camera_set_xy(s32 x, s32 y);
extern void camera_set_mode2(s32 mode);
extern void camera2d_start(s32 mode);
extern void stub_08002D20(void), stub_0800189C(void), stub_joypad_update(void);
extern void frame_wait(void), pal_bg_upload(void), pal_obj_upload(void), bg_update(void);
extern void oam_dma_commit(void), sprite_draw_all(void);
extern void pal_bg_set_brightness(s32 brightness, u16 mask);
extern void pal_obj_set_brightness(s32 brightness);
extern void pal_obj_mark_dirty(void);
extern void bg_free(void), page_open(s32 page);
extern s32 level_is_playable(s32 level);
extern s32 credits_reset(void);
extern const char *level_get_name(s32 level);
extern void str_format(u8 *dst, const u8 *format, ...);
extern s16 text_create(const char *text, s32 flags);
extern void audio_halt_tune(void), snd_stop_all(void);
extern s32 sprite_gfx_is_loaded(s32 id);
extern void sprite_gfx_unload(s32 id);
extern s32 sprite_get_frame_count(s32 id);
extern void sprite_set_scale(s32 id, s32 sx, s32 sy, s32 angle);
extern void LZ77UnCompVram(const void *src, void *dst);
extern void RLUnCompVram(const void *src, void *dst);
extern void CpuFastSet(const void *src, void *dst, u32 control);
void debug_viewer_upload_gfx(void);
void debug_viewer_upload_one(s32 i);
void debug_menu_update(void);
void debug_menu_draw(void);

#define OBJ_VRAM_TILE(n) ((void *)(0x06010000 + (n) * 32))

void debug_text_alloc(void)
{
    gDebugText = heap_alloc(sizeof(struct DebugText), MEM_CLEAR | MEM_LOCKED);
    gDebugText->unused = heap_alloc(0x40, MEM_CLEAR | MEM_LOCKED);
}

void stub_0800F644(void)
{
}

/* Main mode 3 */
void debug_menu_main(void)
{
    gDebugMenu = heap_alloc(sizeof(struct DebugMenu), MEM_CLEAR);
    gDebugMenu->buf = heap_alloc(100, MEM_CLEAR);
    *(vu16 *)0x04000000 &= ~0x4000;
    sprite_system_reset();
    sprite_system_init(18);
    debug_text_init();
    gDebugMenu->row = 0;
    gDebugMenu->res = 0;
    gDebugMenu->speed = 0x30;
    gSelectedLevel = 0;
    obj_system_init();
    camera_set_xy(0, 0);
    camera_set_mode2(4);
    camera2d_start(1);
    while (gNextMainMode == -1) {
        stub_08002D20();
        stub_0800189C();
        frame_wait();
        pal_bg_upload();
        pal_obj_upload();
        bg_update();
        if (gDebugMenu->viewer == 0)
            oam_dma_commit();
        else
            debug_viewer_upload_gfx();
        stub_joypad_update();
        if (gDebugMenu->viewer == 0) {
            gDebugMenu->labels[0] = -1;
            gDebugMenu->sprite = -1;
        }
        debug_menu_update();
        obj_update_all();
        camera2d_update();
        obj_draw_all();
        sprite_draw_all();
        debug_text_draw();
        oam_shadow_flush();
        if (gDebugMenu->viewer == 0) {
            pal_bg_set_brightness(0x80, 0);
            pal_obj_mark_dirty();
        }
        pal_obj_set_brightness(0x100);
    }
    frame_wait();
    pal_bg_upload();
    pal_obj_upload();
    heap_free(gDebugMenu);
    gGameMode.racerCount = 8;
}

/* The tiles of the viewed sprite go last, so that their time can be shown */
void debug_viewer_upload_gfx(void)
{
    s32 tile, i, found;

    CpuFastSet(gOamShadow, (void *)0x07000000, 0x100);
    tile = sprite_get_tile_p(&gSprites[gDebugMenu->sprite]);
    found = -1;
    for (i = 0; i < gTileDmaCount; i++) {
        if (tile == gTileDmaList[i].tile)
            found = i;
        else
            debug_viewer_upload_one(i);
    }
    if (found != -1) {
        debug_viewer_upload_one(found);
        gDebugMenu->scanlines = gScanlinesUsed;
    }
    gTileDmaCount = 0;
}

void debug_viewer_upload_one(s32 i)
{
    const u8 *src = gTileDmaList[i].src;
    s32 tile = gTileDmaList[i].tile;
    s32 size = gTileDmaList[i].size;

    if (gTileDmaList[i].flags & 1) {
        switch ((u32)*src >> 4) {
        case 0:
            REG_DMA3->src = src + 4;
            REG_DMA3->dst = OBJ_VRAM_TILE(tile);
            REG_DMA3->cnt = DMA_COPY32 | size / 4;
            REG_DMA3->cnt;
            break;
        case 1:
            LZ77UnCompVram(src, OBJ_VRAM_TILE(tile));
            break;
        case 3:
            RLUnCompVram(src, OBJ_VRAM_TILE(tile));
            break;
        }
    } else {
        REG_DMA3->src = src;
        REG_DMA3->dst = OBJ_VRAM_TILE(tile);
        REG_DMA3->cnt = DMA_COPY32 | size / 4;
        REG_DMA3->cnt;
    }
}

/* Races start, pages are only shown */
void debug_level_start(s32 level)
{
    if (level_is_playable(level)) {
        gNextMainMode = 1;
        if (level == 0x36) {
            gGameMode.mode = 0x80;
            level = credits_reset();
        } else {
            gGameMode.mode = 0x10;
        }
    } else {
        gNextMainMode = 4;
    }
    gSelectedLevel = level;
    gGameMode.chosenChars[gGameMode.myLinkId] = 0;
}

/* Level select and sprite viewer.
 * Viewer: R with the D-pad chooses the sprite, SELECT with it changes scale and flip, else animation and speed */
void debug_menu_update(void)
{
    struct Sprite *spr, *cursor;
    struct SpriteAnim *anim;
    s32 i, j, count, frames, type, size, used, most, usedTiles, mostTiles;
    u16 *pal;
    u16 *colors;
    s32 n;

    switch (gDebugMenu->row) {
    case 0:
        debug_menu_draw();
        if (HELD(KEY_R)) {
            if (PRESSED(KEY_RIGHT) || HELD(KEY_DOWN)) {
                if (++gSelectedLevel >= gFirstLevel + gLevelCount)
                    gSelectedLevel -= gFirstLevel + gLevelCount;
            } else if (PRESSED(KEY_LEFT) || HELD(KEY_UP)) {
                if (--gSelectedLevel < 0)
                    gSelectedLevel += gFirstLevel + gLevelCount;
            }
        } else if (PRESSED(KEY_DOWN) || PRESSED(KEY_UP)) {
            gDebugMenu->row = 1;
        }
        if (HELD(KEY_A))
            debug_level_start(gSelectedLevel);
        break;
    case 1:
        if (gDebugMenu->viewer != 0) {
            audio_halt_tune();
            snd_stop_all();
            if (gDebugMenu->labels[0] == -1) {
                gDebugMenu->labels[0] = text_create(gStrSprNum, 0);
                gDebugMenu->labels[1] = text_create(gStrAnim, 0);
                gDebugMenu->labels[2] = text_create(gStrFrame, 0);
                gDebugMenu->labels[3] = text_create(gStrSpd, 0);
                gDebugMenu->labels[4] = text_create(gStrBanks, 0);
                gDebugMenu->labels[5] = text_create(gStrScale, 0);
                gDebugMenu->labels[6] = text_create(gStrDma, 0);
                gDebugMenu->labels[7] = text_create(gStrXoff, 0);
                gDebugMenu->labels[8] = text_create(gStrYoff, 0);
            }
            sprite_draw_at(gDebugMenu->labels[0], 0, -4, 0);
            sprite_draw_at(gDebugMenu->labels[1], 0, 6, 0);
            sprite_draw_at(gDebugMenu->labels[2], 0, 16, 0);
            sprite_draw_at(gDebugMenu->labels[3], 0, 26, 0);
            sprite_draw_at(gDebugMenu->labels[4], 0, 36, 0);
            sprite_draw_at(gDebugMenu->labels[5], 140, -4, 0);
            sprite_draw_at(gDebugMenu->labels[6], 140, 6, 0);
            sprite_draw_at(gDebugMenu->labels[7], 0, 46, 0);
            sprite_draw_at(gDebugMenu->labels[8], 0, 56, 0);
            if (HELD(KEY_R)) {
                if (PRESSED(KEY_RIGHT) || HELD(KEY_DOWN)) {
                    if (sprite_gfx_is_loaded(gDebugMenu->res))
                        sprite_gfx_unload(gDebugMenu->res);
                    if (++gDebugMenu->res >= SPRITE_RES_TOTAL)
                        gDebugMenu->res -= SPRITE_RES_TOTAL;
                    if (gDebugMenu->sprite != -1) {
                        sprite_destroy(gDebugMenu->sprite);
                        gDebugMenu->sprite = -1;
                    }
                }
                if (PRESSED(KEY_LEFT) || HELD(KEY_UP)) {
                    if (sprite_gfx_is_loaded(gDebugMenu->res))
                        sprite_gfx_unload(gDebugMenu->res);
                    if (--gDebugMenu->res < 0)
                        gDebugMenu->res += SPRITE_RES_TOTAL;
                    if (gDebugMenu->sprite != -1) {
                        sprite_destroy(gDebugMenu->sprite);
                        gDebugMenu->sprite = -1;
                    }
                }
            }
            if (gDebugMenu->sprite == -1) {
                if (sprite_gfx_is_compressed(gDebugMenu->res))
                    sprite_gfx_load(gDebugMenu->res);
                gDebugMenu->sprite = sprite_create(gDebugMenu->res);
                gDebugMenu->scale = 0x100;
                gDebugMenu->x = 120;
                gDebugMenu->y = 104;
                gDebugMenu->angle = 0;
                gDebugMenu->flip = 0;
                sprite_set_layer(gDebugMenu->sprite, 1, gObjPriority);
                if (gDebugMenu->sprite != -1) {
                    gDebugMenu->scale = 0x100;
                    gDebugMenu->angle = 0;
                    sprite_set_layer(gDebugMenu->sprite, 1, gObjPriority);
                }
            }
            if (gDebugMenu->sprite != -1) {
                spr = &gSprites[gDebugMenu->sprite];
                if (!HELD(KEY_R)) {
                    if (HELD(KEY_SELECT)) {
                        if (HELD(KEY_UP)) {
                            gDebugMenu->scale += 2;
                            if (gDebugMenu->scale > 0x200)
                                gDebugMenu->scale = 0x200;
                        } else if (HELD(KEY_DOWN)) {
                            gDebugMenu->scale -= 2;
                            if (gDebugMenu->scale < 0)
                                gDebugMenu->scale = 0;
                        }
                        if (PRESSED(KEY_LEFT))
                            gDebugMenu->flip ^= 1;
                        if (PRESSED(KEY_RIGHT))
                            gDebugMenu->flip ^= 2;
                    } else {
                        if (PRESSED(KEY_UP)) {
                            if (--gDebugMenu->anim < 0)
                                gDebugMenu->anim += spr->data->animCount;
                            if (gDebugMenu->anim >= spr->data->animCount - 1)
                                gDebugMenu->anim = spr->data->animCount - 1;
                        }
                        if (PRESSED(KEY_DOWN)) {
                            if (++gDebugMenu->anim >= spr->data->animCount)
                                gDebugMenu->anim -= spr->data->animCount;
                            if (gDebugMenu->anim >= spr->data->animCount - 1)
                                gDebugMenu->anim = spr->data->animCount - 1;
                        }
                        if (HELD(KEY_RIGHT)) {
                            if (++gDebugMenu->speed > 0xFF)
                                gDebugMenu->speed = 0xFF;
                        }
                        if (HELD(KEY_LEFT)) {
                            if (--gDebugMenu->speed < -0xFF)
                                gDebugMenu->speed = -0xFF;
                        }
                    }
                }
                if (HELD(KEY_R)) {
                    if (PRESSED(KEY_A)) {
                        gDebugMenu->speed = 0;
                        sprite_step_anim(gDebugMenu->sprite, -0x100);
                    }
                } else if (PRESSED(KEY_A)) {
                    gDebugMenu->speed = 0;
                    sprite_step_anim(gDebugMenu->sprite, 0x100);
                }
                sprite_set_anim(gDebugMenu->sprite, gDebugMenu->anim, spr->frame);
                if (gDebugMenu->anim >= spr->data->animCount)
                    sprite_set_anim(gDebugMenu->sprite, spr->data->animCount - 1, spr->frame);
                sprite_step_anim(gDebugMenu->sprite, gDebugMenu->speed);
                sprite_set_scale(gDebugMenu->sprite, gDebugMenu->scale, gDebugMenu->scale, gDebugMenu->angle);
                sprite_draw_at(gDebugMenu->sprite, 120, 104, gDebugMenu->flip);

                /* background red: a frame has more tiles than the resource says; blue: less */
                used = 0;
                most = 0;
                count = spr->data->animCount;
                pal = gPalBgShadow;
                pal[0] = 0;
                gPalBgDirty = 0xFFFF;
                type = *(u8 *)asset_get_ptr(ASSET_SPRITE, gDebugMenu->res) >> 4;
                for (i = 0; i < count; i++) {
                    anim = SPR_ANIM(spr->data, i);
                    frames = anim->frameCount;
                    for (j = 0; j < frames; j++) {
                        if (type == 4)
                            size = *(u32 *)((u8 *)anim + anim->frames[j].tiles) >> 8;
                        else {
                            size = anim->frames[j].tiles;
                            size = anim->frames[j + 1].tiles - size;
                        }
                        if (spr->anim == i && spr->frame >> 8 == j)
                            used = size;
                        if (size > most)
                            most = size;
                        if (size > spr->data->tileCount * 32) {
                            pal[0] = 0x1F;
                            gPalBgDirty = 0xFFFF;
                        }
                    }
                }
                if (used & 0x1F)
                    usedTiles = (used >> 5) + 1;
                else
                    usedTiles = used >> 5;
                if (most & 0x1F)
                    mostTiles = (most >> 5) + 1;
                else
                    mostTiles = most >> 5;
                if (spr->data->tileCount > mostTiles) {
                    pal[0] = 0x7C00;
                    gPalBgDirty = 0xFFFF;
                }
                debug_print_num(gDebugMenu->res, 80, 0);
                debug_print_num(spr->anim, 80, 10);
                debug_print_num(spr->data->animCount, 110, 10);
                debug_print_num(spr->frame >> 8, 80, 20);
                debug_print_num(sprite_get_frame_count(gDebugMenu->sprite), 110, 20);
                debug_print_hex16(gDebugMenu->speed, 80, 30);
                debug_print_num(mostTiles, 110, 40);
                debug_print_num(usedTiles, 80, 40);
                debug_print_num(spr->data->tileCount, 140, 40);
                debug_print_hex16(gDebugMenu->scale, 200, 0);
                debug_print_num(gDebugMenu->scanlines, 200, 10);
                debug_print_num(gDebugMenu->x - 120, 80, 50);
                debug_print_num(gDebugMenu->y - 104, 80, 60);
                if (HELD(KEY_SELECT)) {
                    s16 cross = sprite_create(0xDF);

                    sprite_set_layer(cross, 0, 0);
                    sprite_draw_at(cross, gDebugMenu->x, gDebugMenu->y, 0);
                    cursor = &gSprites[cross];
                    colors = &gPalObjBuffer[cursor->palSlot * 16];
                    gPalObjFlags[cursor->palSlot] |= 1;
                    for (n = 0; n < 16; n++)
                        *colors++ += 0x421;
                }
            }
            if (PRESSED(KEY_B)) {
                gDebugMenu->viewer = 0;
                gDebugMenu->sprite = -1;
                gDebugMenu->row = 0;
            }
        } else {
            debug_menu_draw();
            if (PRESSED(KEY_A)) {
                gDebugMenu->viewer = 1;
                bg_free();
                page_open(0);
                pal_bg_set_brightness(0x100, 0);
            }
            if (PRESSED(KEY_UP))
                gDebugMenu->row = 0;
            if (PRESSED(KEY_DOWN))
                gDebugMenu->row = 0;
        }
        break;
    }
    if (PRESSED(KEY_L))
        gNextMainMode = 0;
}

void debug_menu_draw(void)
{
    s32 sprites[2];
    struct Sprite *spr;

    sprites[0] = text_create(gStrLevel, 0);
    sprite_draw_at(sprites[0], 40, 36, 0);
    sprites[1] = text_create(gStrSpriteViewer, 0);
    sprite_draw_at(sprites[1], 40, 46, 0);
    str_format(gDebugMenu->buf, gFmtLevel, gSelectedLevel, level_get_name(gSelectedLevel));
    sprite_draw_at(text_create(gDebugMenu->buf, 0), 90, 36, 0);
    spr = &gSprites[sprites[gDebugMenu->row]];
    spr->newPalette = 6;
}

/* Main mode 4 */
void debug_page_view_main(void)
{
    bg_free();
    page_open(gSelectedLevel);
    sprite_system_reset();
    sprite_system_init(64);
    debug_text_init();
    obj_system_init();
    camera_set_xy(120 << 8, 72 << 8);
    camera_set_mode2(4);
    camera2d_start(1);
    pal_bg_set_brightness(0x100, 0);
    pal_obj_mark_dirty();
    pal_obj_set_brightness(0x100);
    while (gNextMainMode == -1) {
        stub_08002D20();
        stub_0800189C();
        frame_wait();
        pal_bg_upload();
        pal_obj_upload();
        bg_update();
        oam_dma_commit();
        stub_joypad_update();
        if (gJoyHeld.held & (KEY_A | KEY_START))
            gNextMainMode = 0;
        if (gJoyHeld.held & KEY_RIGHT)
            gCamera.centreX += 0x200;
        if (gJoyHeld.held & KEY_LEFT)
            gCamera.centreX -= 0x200;
        if (gJoyHeld.held & KEY_DOWN)
            gCamera.centreY += 0x200;
        if (gJoyHeld.held & KEY_UP)
            gCamera.centreY -= 0x200;
        obj_update_all();
        camera2d_update();
        obj_draw_all();
        sprite_draw_all();
        debug_text_draw();
        oam_shadow_flush();
    }
}

#endif
