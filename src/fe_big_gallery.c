/* The gallery: eleven pages of pictures, not in the prototype */
#include "gba.h"
#include "fe_big.h"

#ifndef VERSION_PROTO

#define GALLERY_PAGES 11
#define PAGE_BITMAP 28          /* a picture in mode 4 and not a page of tiles */

#define DISPLAY (*(vu16 *)0x4000000)
#define BG2_CONTROL (*(vu32 *)0x400000C)
#define BG2_SCROLL_X (*(vu16 *)0x4000018)
#define BG2_SCROLL_Y (*(vu16 *)0x400001A)
#define BG2_PA (*(vu16 *)0x4000020)
#define BG2_PB (*(vu16 *)0x4000022)
#define BG2_PC (*(vu16 *)0x4000024)
#define BG2_PD (*(vu16 *)0x4000026)
#define BG2_X (*(vu32 *)0x4000028)
#define BG2_Y (*(vu32 *)0x400002C)

struct GalleryPage {
    s32 page;
    s32 flag;                   /* what has to be unlocked for it */
};

extern const struct GalleryPage gGalleryPages[GALLERY_PAGES];
extern const char gFmtPageOf[];
extern u16 gPalBgDirty;

extern void wipe_start_full(s32 shape, s32 direction);
extern void spr_set_frame(s32 sprite, s32 frame);
extern s32 rand_range(s32 from, s32 to);
extern void bg_realloc(void);
extern void bg_system_free(void);
extern void objtile_bitmap_mode_on(void);
extern void objtile_bitmap_mode_off(void);
extern void objtile_compact(void);
extern void pal_bg_load(s32 palette);
extern void res_load_to(void *dst, s32 resource, s32 a2, s32 a3);

s32 state_72_gallery(void)
{
    struct FeItem *item;
    struct FeButton *number;
    char *text;
    s32 i;
    s32 done = 0;

    switch (gFe->step) {
    case 0:
        gFe->galleryPage = 0;
        gFe->galleryBitmap = 0;
        gFe->step = 7;
        /* fall through */
    case 7:
        if (gGalleryPages[gFe->galleryPage].page == PAGE_BITMAP) {
            gFe->galleryBitmap = 1;
            bg_realloc();
            objtile_bitmap_mode_on();
            objtile_compact();
            pal_bg_load(157);
            pal_bg_set_brightness(0x100, 0);
            gPalBgDirty = 0xFFFF;
            res_load_to((void *)0x6000000, 10, 0, 0);
            DISPLAY = 0x7444;
            BG2_PA = 0x100;
            BG2_PB = 0;
            BG2_PC = 0;
            BG2_PD = 0x100;
            BG2_SCROLL_X = 0;
            BG2_SCROLL_Y = 0;
            BG2_X = 0;
            BG2_Y = 0;
            BG2_CONTROL |= 1;
        } else {
            gFe->galleryBitmap = 0;
            fe_open_page(gGalleryPages[gFe->galleryPage].page);
        }
        item = &gFe->galleryLeft;
        item->sprite = spr_create(9);
        spr_set_layer(item->sprite, 25, 1);
        spr_set_anim(item->sprite, 5, 0);
        item->x = 10;
        item->y = 80;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;

        item = &gFe->galleryRight;
        item->sprite = spr_create(9);
        spr_set_layer(item->sprite, 25, 1);
        spr_set_anim(item->sprite, 6, 0);
        item->x = 220;
        item->y = 80;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;

        item = &gFe->galleryNumber.text;
        text = mem_alloc(0x100, 8);
        sprintf(text, gFmtPageOf, gFe->galleryPage + 1, GALLERY_PAGES);
        item->sprite = text_sprite_create_str(text, 1);
        mem_free(text);
        spr_set_layer(item->sprite, 25, 1);
        item->x = 205;
        item->y = 14;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;

        item = &gFe->galleryNumber.panel;
        item->sprite = spr_create(34);
        spr_set_layer(item->sprite, 30, 1);
        item->x = 225;
        item->y = 22;
        item->flags = 0;
        item->slideFrom = 0;
        item->slideDelay = 0;

        switch (gGalleryPages[gFe->galleryPage].page) {
        case 5:
            gFe->gallerySpriteCount = 1;
            item = &gFe->gallerySprites[0];
            item->sprite = spr_create(108);
            spr_set_layer(item->sprite, 40, 1);
            spr_set_frame(item->sprite, 0x200);
            item->x = 120;
            item->y = 80;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            break;
        case 6:
            gFe->gallerySpriteCount = 1;
            item = &gFe->gallerySprites[0];
            item->sprite = spr_create(107);
            spr_set_layer(item->sprite, 40, 1);
            spr_set_frame(item->sprite, 0x400);
            item->x = 120;
            item->y = 40;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            break;
        case 7:
            gFe->gallerySpriteCount = 2;
            item = &gFe->gallerySprites[0];
            item->sprite = spr_create(109);
            spr_set_layer(item->sprite, 40, 1);
            spr_set_frame(item->sprite, 0x400);
            item->x = 135;
            item->y = 120;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            item = &gFe->gallerySprites[1];
            item->sprite = spr_create(111);
            spr_set_layer(item->sprite, 252, 1);
            item->x = 48;
            item->y = 85;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            break;
        case 8:
            gFe->gallerySpriteCount = 1;
            item = &gFe->gallerySprites[0];
            item->sprite = spr_create(112);
            spr_set_layer(item->sprite, 40, 1);
            spr_set_frame(item->sprite, 0x300);
            item->x = 140;
            item->y = 130;
            item->flags = 0;
            item->slideFrom = 0;
            item->slideDelay = 0;
            break;
        default:
            gFe->gallerySpriteCount = 0;
            break;
        }
        wipe_start_full(rand_range(1, 9), 1);
        gFe->step = 4;
        break;
    case 4:
        if (wipe_update())
            gFe->step = 5;
        break;
    case 5:
        switch (gFe->action[0]) {
        case 3:
            gFe->soundCue = 27;
            do {
                gFe->galleryPage = wrap_range(gFe->galleryPage - 1, 0, GALLERY_PAGES - 1);
            } while (!is_unlocked(gGalleryPages[gFe->galleryPage].flag));
            wipe_start_full(rand_range(1, 9), 0);
            gFe->step = 6;
            break;
        case 4:
            gFe->soundCue = 27;
            do {
                gFe->galleryPage = wrap_range(gFe->galleryPage + 1, 0, GALLERY_PAGES - 1);
            } while (!is_unlocked(gGalleryPages[gFe->galleryPage].flag));
            wipe_start_full(rand_range(1, 9), 0);
            gFe->step = 6;
            break;
        case 5:
        case 6:
        case 7:
            gFe->soundCue = CUE_BACK;
            wipe_start_full(0, 0);
            gFe->step = STEP_LEAVE;
            break;
        }
        break;
    case 6:
        if (wipe_update()) {
            if (gFe->galleryBitmap) {
                bg_system_free();
                objtile_bitmap_mode_off();
            }
            gFe->step = 7;
        }
        break;
    case STEP_LEAVE:
        if (wipe_update()) {
            if (gFe->galleryBitmap) {
                bg_system_free();
                objtile_bitmap_mode_off();
            }
            fe_goto_state(1);
            gGameMode.feReturn = RETURN_QUIT;
            done = 1;
        }
        break;
    }
    if (done)
        return 1;
    if (gFrameCounter & 0x20) {
        gFe->galleryLeft.flags |= 0x40;
        gFe->galleryRight.flags |= 0x40;
    } else {
        gFe->galleryLeft.flags &= ~0x40;
        gFe->galleryRight.flags &= ~0x40;
    }
    fe_item_draw(&gFe->galleryLeft);
    fe_item_draw(&gFe->galleryRight);
    fe_item_draw2(&gFe->galleryNumber);
    for (i = 0; i < gFe->gallerySpriteCount; i++)
        fe_item_draw(&gFe->gallerySprites[i]);
    return 0;
}

#endif
