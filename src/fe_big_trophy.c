/* The trophy page: trophies and rosettes won, a character walking up and down */
#include "fe_big.h"
#include "link.h"

#define TROPHIES 10
#ifdef VERSION_PROTO
#define SPRITE_WALKER 0x85
#define SPRITE_BALLOON 0x86
#define SPRITE_MARK 9
#define SPRITE_SPARKLE 0x9A
#define MOVING_LAYER 25
#define TEXT_SEMI 1
#define METAL_SPARKLING 20
#else
#define SPRITE_WALKER 0x8D
#define SPRITE_BALLOON 0x8E
#define SPRITE_MARK 0x8F
#define SPRITE_SPARKLE 0xA3
#define MOVING_LAYER 30
#define TEXT_SEMI 0
#define METAL_SPARKLING 19
#endif
#define SPRITE_CURSOR 0xA4
#define SPRITE_NAME 0x29

/* where the lists of the page stand and how they move */
struct FePicture {
    s32 sprite;
    s32 x;
    s32 y;
    s32 pingpong;
    s32 speed;
#ifndef VERSION_PROTO
    s32 text;
#endif
};

extern const struct FePicture gRosetteItems[ROSETTES];
extern const struct FePicture gTrophyItems[TROPHIES];
extern const char gStrSpace[];
extern u32 gFrameCounter;

extern void wipe_start_full(s32 shape, s32 direction);
extern void win_open(void);
extern void spr_free_all_and_res(void);
extern void spr_res_free(s32 resource);
extern void spr_set_anim(s32 sprite, s32 anim, s32 frame);
extern void spr_set_frame(s32 sprite, s32 frame);
extern void spr_anim_loop(s32 sprite, s32 speed);
extern void spr_anim_pingpong(s32 sprite, s32 speed);
extern s32 spr_anim_once(s32 sprite, s32 speed);
extern s32 rand(s32 range);
#ifdef VERSION_PROTO
extern s32 counter_anim_update(void);
extern s32 fe_cube_wipe_update(void);
#endif
extern void trophy_page_scatter_item(const struct FeItem *place, struct FeItem *item);

#define LOAD_SPRITE(res) \
    if (spr_res_is_compressed(res) && !spr_res_is_loaded(res)) \
        spr_res_load(res)

#define FREE_SPRITE(res) \
    if (spr_res_is_compressed(res) && spr_res_is_loaded(res)) \
        spr_res_free(res)

static inline void trophy_page_create(void)
{
    s32 i, j;
    struct FeItem *item;
#ifndef VERSION_PROTO
    struct FeButton *name;
#endif

    for (i = 0; i < ROSETTES; i++) {
        if (gFe->rosettesShown[i]) {
            item = &gFe->rosettes[i];
            LOAD_SPRITE(gRosetteItems[i].sprite);
            item->sprite = spr_create(gRosetteItems[i].sprite);
            spr_set_layer(item->sprite, 30, 1);
            item->x = gRosetteItems[gSave.rosettePlaces[i]].x;
            item->y = gRosetteItems[gSave.rosettePlaces[i]].y;
            item->slideFrom = 0;
            item->slideDelay = 0;
            if (is_unlocked(i + 0x8F))
                item->flags = 0;
            else
                item->flags = 0x40;
        }
    }
    for (i = 0; i < TROPHIES; i++) {
        if (gFe->trophiesShown[i]) {
            item = &gFe->trophies[i];
            LOAD_SPRITE(gTrophyItems[i].sprite);
            item->sprite = spr_create(gTrophyItems[i].sprite);
            spr_set_layer(item->sprite, 30, 1);
            item->x = gTrophyItems[gSave.trophyPlaces[i]].x;
            item->y = gTrophyItems[gSave.trophyPlaces[i]].y;
            item->slideFrom = 0;
            item->slideDelay = 0;
            if (is_unlocked(i + 0x85)) {
                s32 metal;

                item->flags = 0;
                metal = gSave.trophies[i];
                spr_set_palette(item->sprite, metal);
                for (j = 0; j < 2; j++) {
                    if (metal != METAL_SPARKLING)
                        gFe->sparkles[i][j].flags = 0x40;
                    else
                        gFe->sparkles[i][j].flags = 0;
                }
            } else {
                item->flags = 0x40;
                for (j = 0; j < 2; j++)
                    gFe->sparkles[i][j].flags = 0x40;
            }
            LOAD_SPRITE(SPRITE_SPARKLE);
            for (j = 0; j < 2; j++) {
                struct FeItem *sparkle = &gFe->sparkles[i][j];

                sparkle->sprite = spr_create(SPRITE_SPARKLE);
                spr_set_layer(sparkle->sprite, MOVING_LAYER, 1);
                trophy_page_scatter_item(item, sparkle);
                spr_set_frame(sparkle->sprite, rand(0x600));
                if (j & 1)
                    gFe->sparkleBack[i][j] = 1;
                else
                    gFe->sparkleBack[i][j] = 0;
                sparkle->slideFrom = 0;
                sparkle->slideDelay = 0;
            }
        }
    }

    gFe->walker.sprite = spr_create(SPRITE_WALKER);
    spr_set_layer(gFe->walker.sprite, MOVING_LAYER, 1);
    spr_set_anim(gFe->walker.sprite, 1, 0);
    gFe->walker.x = 0x1800;
    gFe->walker.y = 0x5300;
    gFe->walker.flags = 1;
    gFe->walkerStep = 1;
#ifdef VERSION_PROTO
    gFe->walks = 4;
#else
    gFe->walkerWait = 0;
#endif
    gFe->bubble.panel.sprite = spr_create(SPRITE_BALLOON);
    spr_set_layer(gFe->bubble.panel.sprite, 25, TEXT_SEMI);
    gFe->bubble.panel.x = 60;
    gFe->bubble.panel.y = 50;
    gFe->bubble.panel.flags = 0x41;
    gFe->bubble.panel.slideFrom = 0;
    gFe->bubble.panel.slideDelay = 0;
    gFe->bubble.name.sprite = spr_create(SPRITE_MARK);
    spr_set_layer(gFe->bubble.name.sprite, 22, TEXT_SEMI);
    spr_set_anim(gFe->bubble.name.sprite, 0, 0);
    gFe->bubble.name.x = gFe->bubble.panel.x - 6;
    gFe->bubble.name.y = gFe->bubble.panel.y + 12;
    gFe->bubble.name.flags = 0x40;
    gFe->bubble.name.slideFrom = 0;
    gFe->bubble.name.slideDelay = 0;
    gFe->bubble.icon.sprite = text_sprite_create(0x13F, 1);
    spr_set_layer(gFe->bubble.icon.sprite, 22, TEXT_SEMI);
    spr_set_anim(gFe->bubble.icon.sprite, 0, 0);
    gFe->bubble.icon.x = gFe->bubble.panel.x - (gTextWidth >> 1);
    gFe->bubble.icon.y = gFe->bubble.panel.y - 12;
    gFe->bubble.icon.flags = 0x40;
    gFe->bubble.icon.slideFrom = 0;
    gFe->bubble.icon.slideDelay = 0;
#ifndef VERSION_PROTO

    item = &gFe->trophyCursor;
    item->sprite = spr_create(SPRITE_CURSOR);
    spr_set_layer(item->sprite, 25, 1);
    item->x = 120 << 8;
    item->y = 80 << 8;
    item->flags = 0;
    item->slideFrom = 0;
    item->slideDelay = 0;
    gFe->cursorSpeedX = 0;
    gFe->cursorSpeedY = 0;
    name = &gFe->trophyText;
    name->panel.sprite = spr_create(SPRITE_NAME);
    spr_set_layer(name->panel.sprite, 25, 0);
    name->panel.x = 120;
    name->panel.y = 154;
    name->panel.flags = 0;
    name->panel.slideFrom = 4;
    name->panel.slideDelay = 0;
    name->text.y = 146;
    name->text.flags = 0;
    name->text.slideFrom = 3;
    name->text.slideDelay = 0;
#endif
}

#ifndef VERSION_PROTO
static inline void trophy_page_cursor_move(void)
{
    gFe->cursorSpeedY = gFe->cursorSpeedY * 0xE0 >> 8;
    if (gKeysHeld.held >> 6 & 1) {
        if (gFe->cursorSpeedY > -0x600)
            gFe->cursorSpeedY -= 0x40;
    } else if (gKeysHeld.held >> 7 & 1) {
        if (gFe->cursorSpeedY < 0x600)
            gFe->cursorSpeedY += 0x40;
    } else if (gFe->cursorSpeedY > -16 && gFe->cursorSpeedY < 16) {
        gFe->cursorSpeedY = 0;
    }
    gFe->trophyCursor.y += gFe->cursorSpeedY;
    gFe->cursorSpeedX = gFe->cursorSpeedX * 0xE0 >> 8;
    if (gKeysHeld.held >> 5 & 1) {
        if (gFe->cursorSpeedX > -0x600)
            gFe->cursorSpeedX -= 0x40;
    } else if (gKeysHeld.held >> 4 & 1) {
        if (gFe->cursorSpeedX < 0x600)
            gFe->cursorSpeedX += 0x40;
    } else if (gFe->cursorSpeedX > -16 && gFe->cursorSpeedX < 16) {
        gFe->cursorSpeedX = 0;
    }
    gFe->trophyCursor.x += gFe->cursorSpeedX;
    if (gFe->trophyCursor.x < 0)
        gFe->trophyCursor.x = 0;
    if (gFe->trophyCursor.x > 235 << 8)
        gFe->trophyCursor.x = 235 << 8;
    if (gFe->trophyCursor.y < 0)
        gFe->trophyCursor.y = 0;
    if (gFe->trophyCursor.y > 150 << 8)
        gFe->trophyCursor.y = 150 << 8;
}

#define NEAR(distance, limit) ((distance) >= -(limit) && (distance) <= (limit))

/* The name of the picture under the cursor */
static inline void trophy_page_name_update(void)
{
    s32 i, text, won;
    struct FeButton *name;

    gFe->trophyEgg = 0;
    text = -1;
    won = 0;
    for (i = 0; text == -1 && i < TROPHIES; i++) {
        if (NEAR((gFe->trophyCursor.x >> 8) - gFe->trophies[i].x, 10) && NEAR((gFe->trophyCursor.y >> 8) - gFe->trophies[i].y, 11)) {
            text = gTrophyItems[i].text;
            if (is_unlocked(i + 0x85))
                won = 1;
        }
    }
    for (i = 0; text == -1 && i < ROSETTES; i++) {
        if (NEAR((gFe->trophyCursor.x >> 8) - gFe->rosettes[i].x, 10) && NEAR((gFe->trophyCursor.y >> 8) - gFe->rosettes[i].y, 11)) {
            text = gRosetteItems[i].text;
            if (is_unlocked(i + 0x8F)) {
                won = 1;
                if (i == 9)
                    gFe->trophyEgg = 1;
            }
        }
    }
    name = &gFe->trophyText;
    if (!won || text == -1) {
        name->text.sprite = text_sprite_create_str(gStrSpace, 1);
        name->text.flags |= 0x40;
        name->panel.flags |= 0x40;
    } else {
        name->text.sprite = text_sprite_create_line(0x142, text, 1);
        name->text.flags &= ~0x40;
        name->panel.flags &= ~0x40;
    }
    spr_set_layer(name->text.sprite, 22, 0);
    name->text.x = 120 - (gTextWidth >> 1);
}

static inline void trophy_page_cursor_draw(void)
{
    fe_item_draw2(&gFe->trophyText);
    spr_anim_loop(gFe->trophyCursor.sprite, 0x30);
    spr_set_pos(gFe->trophyCursor.sprite, gFe->trophyCursor.x, gFe->trophyCursor.y, 0x80);
}

#endif

/* Walks to a place, stands there for a while and says something */
static inline void trophy_page_walker_update(void)
{
    switch ((u32)gFe->walkerStep) {
    case 0: {
        s32 arrived = 0;

        spr_anim_pingpong(gFe->walker.sprite, 0xF0);
        if (gFe->walker.flags & 1) {
            gFe->walker.x -= 0x50;
            if (gFe->walker.x < gFe->walkerTarget) {
                gFe->walker.x = gFe->walkerTarget;
                arrived = 1;
            }
        } else {
            gFe->walker.x += 0x50;
            if (gFe->walker.x > gFe->walkerTarget) {
                gFe->walker.x = gFe->walkerTarget;
                arrived = 1;
            }
        }
        if (arrived) {
            if (gFe->walker.flags & 1)
                spr_set_anim(gFe->walker.sprite, 1, 0);
            else
                spr_set_anim(gFe->walker.sprite, 2, 0);
            gFe->walkerStep = 1;
        }
        break;
    }
    case 1:
        if (gFe->walker.flags & 1)
            gFe->walker.x -= 0x20;
        else
            gFe->walker.x += 0x20;
        if (spr_anim_once(gFe->walker.sprite, 0x60)) {
            if (gFe->walkerTarget == 0x2300) {
                gFe->bubble.name.flags &= ~0x40;
                gFe->bubble.panel.flags &= ~0x40;
                gFe->bubble.icon.flags &= ~0x40;
                spr_set_anim(gFe->walker.sprite, 3, 0);
                gFe->walkerWait = 110;
                gFe->walkerStep = 2;
            } else {
                gFe->walkerStep = 3;
                gFe->walker.flags ^= 1;
            }
        }
        break;
    case 2:
        if (gFe->walkerWait == 0) {
            gFe->bubble.name.flags |= 0x40;
            gFe->bubble.panel.flags |= 0x40;
            gFe->bubble.icon.flags |= 0x40;
            spr_set_anim(gFe->walker.sprite, 1, 0xF00);
            gFe->walkerStep = 3;
            gFe->walker.flags ^= 1;
        } else {
            if (gFrameCounter & 0x10)
                gFe->bubble.name.flags |= 0x40;
            else
                gFe->bubble.name.flags &= ~0x40;
            gFe->walkerWait--;
            spr_anim_pingpong(gFe->walker.sprite, 0x60);
        }
        break;
    case 3:
        if (gFe->walker.flags & 1)
            gFe->walker.x -= 0x20;
        else
            gFe->walker.x += 0x20;
        if (spr_anim_once(gFe->walker.sprite, -0x60)) {
            gFe->walkerStep = 0;
            spr_set_anim(gFe->walker.sprite, 0, 0);
            if (gFe->walker.flags & 1) {
#ifdef VERSION_PROTO
                if (gFe->walks == 0) {
                    gFe->walks = 4;
                    gFe->walkerTarget = 0x2300;
                } else {
                    gFe->walks--;
                    gFe->walkerTarget = rand_range(0x1300, 0x1500);
                }
#else
                gFe->walkerTarget = rand_range(0x1300, 0x1500);
#endif
            } else
                gFe->walkerTarget = rand_range(0x2500, 0x2700);
        }
        break;
    }
#ifdef VERSION_PROTO
    spr_set_pos(gFe->walker.sprite, gFe->walker.x >> 8, gFe->walker.y >> 8, gFe->walker.flags);
    fe_item_draw3(&gFe->bubble);
#else
    fe_item_draw3(&gFe->bubble);
    spr_set_pos(gFe->walker.sprite, gFe->walker.x >> 8, gFe->walker.y >> 8, gFe->walker.flags);
#endif
}

static inline void trophy_page_draw(void)
{
    s32 i, j;
    struct FeItem *item;

    for (i = 0; i < ROSETTES; i++) {
        if (gFe->rosettesShown[i]) {
            item = &gFe->rosettes[i];
#ifndef VERSION_PROTO
            if (gRosetteItems[i].pingpong != -1)
#endif
            {
                if (gRosetteItems[i].pingpong)
                    spr_anim_pingpong(item->sprite, gRosetteItems[i].speed);
                else
                    spr_anim_loop(item->sprite, gRosetteItems[i].speed);
            }
            fe_item_draw(item);
        }
    }
    for (i = 0; i < TROPHIES; i++) {
        if (gFe->trophiesShown[i]) {
            item = &gFe->trophies[i];
            if (gTrophyItems[i].pingpong)
                spr_anim_pingpong(item->sprite, gTrophyItems[i].speed);
            else
                spr_anim_loop(item->sprite, gTrophyItems[i].speed);
            for (j = 0; j < 2; j++) {
                struct FeItem *sparkle = &gFe->sparkles[i][j];

                if (!(sparkle->flags >> 6 & 1)) {
                    if (gFe->sparkleBack[i][j]) {
                        if (spr_anim_once(sparkle->sprite, -0x90)) {
                            trophy_page_scatter_item(item, sparkle);
                            gFe->sparkleBack[i][j] = 0;
                        }
                    } else {
                        if (spr_anim_once(sparkle->sprite, 0x90))
                            gFe->sparkleBack[i][j] = 1;
                    }
                    fe_item_draw(sparkle);
                }
            }
            fe_item_draw(item);
        }
    }
}

s32 state_61_trophy_page(void)
{
    s32 done = 0;
    s32 i;

    switch (gFe->step) {
    case 0:
        fe_open_page(9);
        win_open();
        spr_free_all_and_res();
        trophy_page_create();
#ifdef VERSION_PROTO
        gFe->step = 3;
        break;
    case 3:
        if (counter_anim_update())
#else
        wipe_start_full(0, 1);
        gFe->step = 1;
        break;
    case 1:
        if (wipe_update())
#endif
            gFe->step = 5;
        break;
    case 5:
        switch ((u32)gFe->action[gGameMode.myLinkId]) {
#ifdef VERSION_PROTO
        case 5:
        case 6:
        case 7:
            gFe->step = STEP_LEAVE;
            break;
#else
        case 5:
        case 6:
            wipe_start_full(0, 0);
            if (gFe->trophyEgg)
                gFe->step = STEP_LEAVE;
            else
                gFe->step = STEP_BACK;
            break;
        case 7:
            wipe_start_full(0, 0);
            gFe->trophyEgg = 0;
            gFe->step = STEP_BACK;
            break;
#endif
        }
        break;
#ifdef VERSION_PROTO
    case STEP_LEAVE:
        done = fe_cube_wipe_update();
        break;
    case STEP_BACK:
        done = fe_cube_wipe_update();
        break;
#else
    case STEP_LEAVE:
    case STEP_BACK:
        done = wipe_update();
        break;
#endif
    }
    if (done) {
        for (i = 0; i < ROSETTES; i++)
            FREE_SPRITE(gRosetteItems[i].sprite);
        for (i = 0; i < TROPHIES; i++)
            FREE_SPRITE(gTrophyItems[i].sprite);
#ifndef VERSION_PROTO
        if (gFe->trophyEgg)
            fe_goto_state(72);
        else
#endif
            fe_goto_state(1);
        return 1;
    }
#ifndef VERSION_PROTO
    if (gFe->step == 5)
        trophy_page_cursor_move();
    trophy_page_name_update();
    trophy_page_cursor_draw();
    trophy_page_walker_update();
#endif
    trophy_page_draw();
#ifdef VERSION_PROTO
    trophy_page_walker_update();
#endif
    return 0;
}
