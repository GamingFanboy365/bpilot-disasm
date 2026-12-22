/* The intro and the title screen */
#include "frontend.h"

struct IntroState {
    s32 previous;
    u32 state;
    u32 next;
};

struct Fade {
    u8 unk0[4];
    s16 level;                  /* 0x100 = full */
    u8 unk6[0xE];
};

struct Sprite {
    u8 unk0[0x12];
    s16 frame;                  /* 8.8 */
};

/* Up and down on a sine */
struct Bounce {
    s16 offset;
    s16 amplitude;              /* 8.8 */
    u16 angle;
    u16 speed;
};

struct IntroFlight {
    s32 res;
    s32 layer;
    s32 scale;
    s32 x;
    s32 y;
    s32 speed;
    s32 endX;
};

struct IntroFlyer {
    s32 active;
    struct Sprite *sprite;
    s32 x;                      /* 8.8 */
    s32 y;
    struct Bounce bounce;
    const struct IntroFlight *flight;
};

struct IntroScroll {
    s32 stepX;
    s32 stepY;
    s32 speedX;
    s32 speedY;
};

enum IntroFly {
    INTRO_FLY_WAIT,
    INTRO_FLY_RIGHT,            /* all nine, to the right */
    INTRO_FLY_LEFT,
    INTRO_FLY_ONE               /* one racer alone */
};

/* The logo that turns round and the racers that fly past it */
struct IntroObjects {
    u32 state;                  /* 1 turns to the right, 2 to the left */
    s32 oldState;
    struct Sprite *sprite;
    struct Bounce bounce;       /* 0x0C */
    s32 turn;                   /* 0x14 */
    s32 sound;                  /* 0x18: -1 none */
    enum IntroFly flyState;     /* 0x1C */
    s32 oldFlyState;
    enum IntroFly lastFly;
    s32 delay;                  /* 0x28 */
    struct IntroFlyer flyers[9];
};

/* The engine of the racer that flies past alone */
struct IntroEngine {
    u32 racer;
    s32 x;                      /* 8.8, of the last frame */
    s32 sound;                  /* -1 none */
    s32 pitch;
    s32 volume;
};

struct Intro {
    struct IntroState state;
    struct Fade fade;           /* 0x0C */
    struct Sprite *banjo;       /* 0x20 */
    struct Sprite *shadow;
    struct Sprite *flash;
    s32 x;
    s32 y;                      /* 0x30 */
    s32 scale;
    s32 angle;                  /* 8.8 */
    s32 angleSpeed;
    struct Sprite *burst;       /* 0x40 */
    struct Sprite *plane;
    struct Sprite *rope;
    struct Sprite *banner;
#ifndef VERSION_PROTO
    struct Bounce bounce;       /* 0x50 */
#endif
    s32 planeX;                 /* 0x58, 8.8 */
    s32 planeY;
    struct Sprite *logo;        /* 0x60 */
    s32 logoY;                  /* 8.8 */
    s32 logoSpeed;
    struct Sprite *start;
#ifndef VERSION_PROTO
    struct IntroObjects objects;        /* 0x70 */
    struct IntroEngine engine;          /* 0x198 */
#endif
    s32 speedX;                 /* 0x1AC */
    s32 speedY;
    s32 scrollX;
    s32 scrollY;
    const struct IntroScroll *scroll;   /* 0x1BC */
    s32 timer;
#ifndef VERSION_PROTO
    s32 soundTimer;             /* 0x1C4: the sound comes when it is over */
    s32 soundId;
    s32 soundVolume;
    s32 soundPitch;
#endif
};

extern struct Intro *gIntro;
extern struct IntroScroll gIntroScrollNone;
extern const struct IntroScroll gIntroScrollPlusX;
extern const struct IntroScroll gIntroScrollPlusXPlusY;
extern const struct IntroScroll gIntroScrollStop;
extern const struct IntroScroll gIntroScrollMinusX;
extern const struct IntroScroll gIntroScrollMinusXMinusY;
extern const struct IntroFlight *const gIntroFlyers[18];
extern const struct IntroFlight gIntroFlyerLeft0, gIntroFlyerLeft1, gIntroFlyerLeft2;
extern const struct IntroFlight gIntroFlyerLeft3, gIntroFlyerLeft4, gIntroFlyerLeft5;
extern const struct IntroFlight gIntroFlyerLeft6, gIntroFlyerLeft7, gIntroFlyerLeft8;
extern const struct IntroFlight gIntroFlyerRight0, gIntroFlyerRight1, gIntroFlyerRight2;
extern const struct IntroFlight gIntroFlyerRight3, gIntroFlyerRight4, gIntroFlyerRight5;
extern const struct IntroFlight gIntroFlyerRight6, gIntroFlyerRight7, gIntroFlyerRight8;
extern struct { vu16 held; vu16 pressed; } gKeysHeld;

struct CharInfo {
    u8 unk0[0xC];
    s32 engineSound;
};

extern const struct CharInfo *char_info(s32 character);
extern void bounce_init(struct Bounce *b, s32 amplitude, s32 speed);
extern void bounce_update(struct Bounce *b, s32 *y);
extern s32 intro_flyer_find_free(void) __attribute__((pure));
extern void intro_flyer_spawn(struct IntroFlyer *flyer, const struct IntroFlight *flight);
extern void intro_flyer_update(struct IntroFlyer *flyer);
extern s32 intro_scroll_update(void);
extern s32 div(s32 denom, s32 num);
extern s32 rand(s32 n);
extern s32 is_unlocked(s32 id);
extern void frame_wait(void);
extern void keys_read(void);
extern void bg_update(void);
extern void fe_page_load(s32 page);
extern void pal_bg_upload(void);
extern void pal_obj_upload(void);
extern void pal_obj_reset(void);
extern void oam_commit_cpu(void);
extern void oam_dma_commit(void);
extern void oam_flush(void);
extern void brightness_update(void *fade);
extern struct Sprite *spr_create_ptr(s16 res);
extern struct Sprite *spr_create_p(s32 res, s32 palette);
extern s32 spr_index(struct Sprite *spr);
extern s32 spr_anim_once(s32 sprite, s32 speed);
extern s32 spr_anim_loop(s32 sprite, s32 speed);
extern void spr_set_frame_p(struct Sprite *spr, s32 frame);
extern void spr_set_layer_p(struct Sprite *spr, s32 layer, s32 priority);
extern void spr_set_pos_flags_p(struct Sprite *spr, s32 x, s32 y, s32 flags);
extern void spr_set_scale_p(struct Sprite *spr, s32 sx, s32 sy, s32 angle);
extern void spr_system_init(s32 count);
extern void spr_draw_all(void);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern void snd_stop_all(void);
extern void audio_release_fx(s32 handle);
extern void audio_set_fx_vol(s32 volume);
extern void audio_fx_volume_mod(s32 handle, s32 volume);
extern void audio_fx_pitch_mod(s32 handle, s32 pitch);
extern s32 music_current(void);
extern void music_play(s32 track);
extern void music_set_volume(s32 volume);
extern s32 music_volume_calc(void);

#ifdef VERSION_PROTO
#define INTRO_SPRITES 70
#define BURST_LAYER    0
#define SPR_LOGO       0x10
#define SPR_ROPE       0xA9
#define SPR_FLASH      0xAA
#define SPR_BURST      0xAB
#define SPR_BANJO_NEAR 0xAC
#define SPR_BANJO      0xAD
#define SPR_SHADOW     0xAE
#define SPR_PLANE      0xAF
#define SPR_BANNER     0xB0
#else
#define INTRO_SPRITES 80
#define BURST_LAYER    1
#define SPR_LOGO       0x11
#define SPR_ROPE       0xB5
#define SPR_FLASH      0xB6
#define SPR_BURST      0xB7
#define SPR_BANJO_NEAR 0xB8
#define SPR_BANJO      0xB9
#define SPR_SHADOW     0xBA
#define SPR_PLANE      0xBB
#define SPR_BANNER     0xBC
#endif

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* 1 in the first frame of a state */
static inline s32 state_entered(struct IntroState *s)
{
    s32 entered = 0;

    if (s->state != s->previous) {
        s->previous = s->state;
        entered = 1;
    }
    return entered;
}

#ifndef VERSION_PROTO
static inline void intro_objects_init(struct IntroObjects *o)
{
    o->sprite = spr_create_ptr(SPR_LOGO);
    spr_set_layer_p(gIntro->logo, 5, 0);
    o->state = 0;
    o->oldState = -1;
    o->flyState = INTRO_FLY_RIGHT;
    o->oldFlyState = -1;
    o->lastFly = INTRO_FLY_RIGHT;
}

static inline void intro_logo_turn(struct IntroObjects *o)
{
    s32 entered = 0;

    if (o->state != o->oldState) {
        o->oldState = o->state;
        entered = 1;
    }

    switch (o->state) {
    case 0:
        if (entered) {
            /* the logo just hangs there */
        }
        break;
    case 1:
        if (entered) {
            bounce_init(&o->bounce, 0x100, 0x800);
            o->bounce.angle = 0x4000;
            o->turn = 0;
        }
        o->bounce.speed -= 0x10;
        if ((s16)o->bounce.speed <= 0) {
            o->turn = 0x100;
            o->state = 0;
        } else {
            bounce_update(&o->bounce, &o->turn);
        }
        spr_set_scale_p(gIntro->logo, ABS(o->turn), 0x100, 0);
        break;
    case 2:
        if (entered) {
            bounce_init(&o->bounce, 0x100, -0x800);
            o->bounce.angle = 0x4000;
            o->turn = 0;
        }
        o->bounce.speed += 0x10;
        if ((s16)o->bounce.speed >= 0) {
            o->turn = 0x100;
            o->state = 0;
        } else {
            bounce_update(&o->bounce, &o->turn);
        }
        spr_set_scale_p(gIntro->logo, ABS(o->turn), 0x100, 0);
        break;
    }
}

static inline void intro_engine_start(u32 racer, s32 x)
{
    struct IntroEngine *engine = &gIntro->engine;

    engine->racer = racer;
    engine->sound = -1;
    engine->x = x;
}

static inline s32 intro_racer_char(u32 racer)
{
    s32 character = -1;

    switch (racer) {
    case 0:
        character = 5;
        break;
    case 1:
        character = 2;
        break;
    case 2:
        character = 0;
        break;
    case 3:
        character = 8;
        break;
    case 4:
        character = 3;
        break;
    case 6:
        character = 6;
        break;
    case 7:
        character = 7;
        break;
    case 8:
        character = 1;
        break;
    case 5:
        character = 4;
        break;
    }
    return character;
}

/* Louder near the middle of the screen, higher while it comes nearer */
static inline void intro_engine_update(s32 x)
{
    struct IntroEngine *engine = &gIntro->engine;

    if (engine->sound == -1)
        engine->sound = snd_play(char_info(intro_racer_char(engine->racer))->engineSound, 1, 0x10000);
    if (engine->sound != -1) {
        s32 volume;
        s32 before = ABS(engine->x - 0x7800);
        s32 now = ABS(x - 0x7800);
        s32 bend = ABS(before - now) * 16;

        bend = now > before ? -bend : bend;
        bend += 0x10000;
        if (bend > 0x20000)
            engine->pitch = 0x20000;
        else if (bend < 0)
            engine->pitch = 0;
        else
            engine->pitch = bend;
        engine->volume = 0x80 - (ABS((now << 8) + 0x80) >> 16);
        if (engine->volume < 1)
            engine->volume = 1;
        if (engine->volume > 0x7F)
            engine->volume = 0x7F;
        audio_fx_volume_mod(engine->sound, engine->volume);
        audio_fx_pitch_mod(engine->sound, engine->pitch);
    }
    engine->x = x;
}

static inline void intro_engine_stop(void)
{
    struct IntroEngine *engine = &gIntro->engine;

    if (engine->sound != -1) {
        audio_release_fx(engine->sound);
        engine->sound = -1;
    }
}

static inline void intro_racers_fly(struct IntroObjects *o)
{
    s32 entered = 0;

    if (o->flyState != o->oldFlyState) {
        o->oldFlyState = o->flyState;
        entered = 1;
    }

    switch (o->flyState) {
    case INTRO_FLY_WAIT:
        if (entered)
            o->delay = rand(240) + 120;
        if (--o->delay == 0) {
            do {
                o->flyState = rand(22);
                if (o->flyState > INTRO_FLY_LEFT)
                    o->flyState = INTRO_FLY_ONE;
            } while (o->flyState == INTRO_FLY_WAIT);
        }
        break;
    case INTRO_FLY_RIGHT:
        if (entered) {
            intro_flyer_spawn(&o->flyers[0], &gIntroFlyerRight8);
            intro_flyer_spawn(&o->flyers[1], &gIntroFlyerRight7);
            intro_flyer_spawn(&o->flyers[2], &gIntroFlyerRight6);
            intro_flyer_spawn(&o->flyers[3], &gIntroFlyerRight5);
            intro_flyer_spawn(&o->flyers[4], &gIntroFlyerRight4);
            intro_flyer_spawn(&o->flyers[5], &gIntroFlyerRight3);
            intro_flyer_spawn(&o->flyers[6], &gIntroFlyerRight2);
            intro_flyer_spawn(&o->flyers[7], &gIntroFlyerRight1);
            intro_flyer_spawn(&o->flyers[8], &gIntroFlyerRight0);
            snd_play(0xED, 0x7F, 0x10000);
            o->lastFly = INTRO_FLY_RIGHT;
            o->sound = -1;
        }
        if (o->sound == -1 && o->flyers[8].x > 0x47FF)
            o->sound = snd_play(0x138, 0xFF, 0x10000);
        if (o->state == 0 && o->flyers[8].x > 0x4FFF)
            o->state = 1;
        if (intro_flyer_find_free())
            o->flyState = INTRO_FLY_WAIT;
        break;
    case INTRO_FLY_LEFT:
        if (entered) {
            intro_flyer_spawn(&o->flyers[0], &gIntroFlyerLeft8);
            intro_flyer_spawn(&o->flyers[1], &gIntroFlyerLeft7);
            intro_flyer_spawn(&o->flyers[2], &gIntroFlyerLeft6);
            intro_flyer_spawn(&o->flyers[3], &gIntroFlyerLeft5);
            intro_flyer_spawn(&o->flyers[4], &gIntroFlyerLeft4);
            intro_flyer_spawn(&o->flyers[5], &gIntroFlyerLeft3);
            intro_flyer_spawn(&o->flyers[6], &gIntroFlyerLeft2);
            intro_flyer_spawn(&o->flyers[7], &gIntroFlyerLeft1);
            intro_flyer_spawn(&o->flyers[8], &gIntroFlyerLeft0);
            snd_play(0xED, 0x7F, 0x10000);
            o->lastFly = INTRO_FLY_LEFT;
            o->sound = -1;
        }
        if (o->sound == -1 && o->flyers[8].x <= 0x5800)
            o->sound = snd_play(0x138, 0xFF, 0x10000);
        if (o->state == 0 && o->flyers[8].x <= 0x5000)
            o->state = 2;
        if (intro_flyer_find_free())
            o->flyState = INTRO_FLY_WAIT;
        break;
    case INTRO_FLY_ONE:
        if (entered) {
            const struct IntroFlight *flight = gIntroFlyers[rand(18)];

            intro_flyer_spawn(&o->flyers[0], flight);
            o->lastFly = INTRO_FLY_ONE;
            intro_engine_start(flight->res, o->flyers[0].x);
        }
        if (intro_flyer_find_free()) {
            o->flyState = INTRO_FLY_WAIT;
            intro_engine_stop();
        } else {
            intro_engine_update(o->flyers[0].x);
        }
        break;
    }
    intro_flyer_update(&o->flyers[0]);
    intro_flyer_update(&o->flyers[1]);
    intro_flyer_update(&o->flyers[2]);
    intro_flyer_update(&o->flyers[3]);
    intro_flyer_update(&o->flyers[4]);
    intro_flyer_update(&o->flyers[5]);
    intro_flyer_update(&o->flyers[6]);
    intro_flyer_update(&o->flyers[7]);
    intro_flyer_update(&o->flyers[8]);
}
#endif

/* How far the picture moves until the speed of "from" is gone */
static inline s32 intro_scroll_way(const struct IntroScroll *from, const struct IntroScroll *to)
{
    s32 way = div(to->stepY, from->speedY << 8);

    way *= from->speedY / 2;
    return way;
}

#ifndef VERSION_PROTO
static inline void intro_sound_later(s32 id, s32 volume, s32 pitch, s32 delay)
{
    gIntro->soundId = id;
    gIntro->soundVolume = volume;
    gIntro->soundPitch = pitch;
    gIntro->soundTimer = delay;
}
#endif

void intro_main(void)
{
#ifndef VERSION_PROTO
    struct IntroObjects *objects;
#endif
    s32 entered;

    pal_obj_reset();
    fe_page_load(12);
    spr_system_init(INTRO_SPRITES);
    gIntro = mem_alloc(sizeof(struct Intro), 8);
    gIntro->state.state = 2;
    gIntro->state.previous = -1;
    gIntro->scroll = &gIntroScrollNone;
#ifndef VERSION_PROTO
    audio_set_fx_vol(gSave.sfxVolume);
    music_set_volume(music_volume_calc());
#endif
    while (gNextMode == -1) {
        pal_obj_set_brightness(0x100);
        frame_wait();
        pal_bg_upload();
        pal_obj_upload();
        bg_update();
        if (gLinkSafeDma)
            oam_commit_cpu();
        else
            oam_dma_commit();
        keys_read();
        entered = state_entered(&gIntro->state);
        switch (gIntro->state.state) {
        case 2:     /* start */
            gIntro->state.state = 0;
            gIntro->state.next = 3;
            break;
        case 0:     /* fade in */
            if (entered)
                gIntro->fade.level = 0;
            gIntro->fade.level += 8;
            intro_scroll_update();
            if (gIntro->fade.level > 0xFF) {
                gIntro->fade.level = 0x100;
                gIntro->state.state = gIntro->state.next;
            }
            break;
        case 1:     /* fade out */
            if (entered) {
                gIntro->fade.level = 0x100;
#ifndef VERSION_PROTO
                snd_stop_all();
#endif
            }
            if ((gIntro->fade.level -= 8) <= 0) {
                gIntro->fade.level = 0;
                gIntro->state.state = gIntro->state.next;
            }
#ifndef VERSION_PROTO
            if (music_current() != 28 && gIntro->fade.level == 0x68) {
                music_play(28);
                music_set_volume(gSave.musicVolume * 127 >> 8);
            }
#endif
            intro_scroll_update();
            if (gIntro->logo)
                spr_set_pos_flags_p(gIntro->logo, 120, gIntro->logoY >> 8, 0);
            break;
        case 3:     /* the first page */
            if (entered)
                gIntro->timer = 120;
            if (--gIntro->timer == 0) {
                gIntro->state.state = 1;
                gIntro->state.next = 4;
            }
            break;
        case 4:     /* load the sky */
            gIntro->scroll = &gIntroScrollMinusXMinusY;
            gIntro->scrollY = 0x5000;
            fe_page_load(30);
            gIntro->state.state = 0;
            gIntro->state.next = 5;
#ifndef VERSION_PROTO
            intro_sound_later(0x12E, 0xCD, 0x10000, 12);
#endif
            break;
        case 5:     /* the plane with its banner */
            if (entered) {
                gIntro->plane = spr_create_ptr(SPR_PLANE);
                gIntro->rope = spr_create_ptr(SPR_ROPE);
                gIntro->banner = spr_create_ptr(SPR_BANNER);
                spr_set_layer_p(gIntro->plane, 2, 0);
                spr_set_layer_p(gIntro->rope, 0, 0);
                spr_set_layer_p(gIntro->banner, 1, 0);
                gIntro->planeX = 0x19000;
                gIntro->planeY = 0x5000;
#ifndef VERSION_PROTO
                bounce_init(&gIntro->bounce, 0x400, 0x400);
#endif
            }
            intro_scroll_update();
            if (gIntro->scroll == &gIntroScrollMinusXMinusY) {
                s32 way = intro_scroll_way(gIntro->scroll, &gIntroScrollMinusX);

#ifdef VERSION_PROTO
                if (gIntro->scrollY <= way >> 16)
#else
                if (gIntro->scrollY <= way >> 8)
#endif
                    gIntro->scroll = &gIntroScrollMinusX;
            }
#ifndef VERSION_PROTO
            bounce_update(&gIntro->bounce, &gIntro->planeY);
#endif
            spr_anim_loop(spr_index(gIntro->plane), 0x30);
            spr_anim_loop(spr_index(gIntro->rope), 0x60);
            spr_set_pos_flags_p(gIntro->plane, gIntro->planeX >> 8, gIntro->planeY >> 8, 0);
            spr_set_pos_flags_p(gIntro->rope, (gIntro->planeX >> 8) - 128, gIntro->planeY >> 8, 0);
            spr_set_pos_flags_p(gIntro->banner, (gIntro->planeX >> 8) - 121, gIntro->planeY >> 8, 0);
            gIntro->planeX -= 0x180;
            if (gIntro->planeX < -0x6000)
                gIntro->state.state = 6;
            break;
        case 6:     /* stop the sky */
            if (entered)
                gIntro->scroll = &gIntroScrollStop;
            if (intro_scroll_update())
                gIntro->state.state = 7;
            break;
        case 7:     /* a flash, Banjo comes */
            if (entered) {
                REG16(0x04000052) = 16;
                gIntro->flash = spr_create_ptr(SPR_FLASH);
                spr_set_layer_p(gIntro->flash, 0, 0);
                gIntro->banjo = NULL;
                gIntro->scale = 0x10;
                gIntro->angle = -0x8C00;
                gIntro->angleSpeed = 0x1800;
                gIntro->x = 120;
                gIntro->y = 80;
            }
            if (spr_anim_once(spr_index(gIntro->flash), 0x60))
                gIntro->state.state = 8;
            if (gIntro->banjo == NULL && gIntro->flash->frame >> 8 == 19) {
#ifndef VERSION_PROTO
                if (is_unlocked(0xA3))
                    gIntro->banjo = spr_create_p(SPR_BANJO_NEAR, 0x6B);
                else
#endif
                    gIntro->banjo = spr_create_ptr(SPR_BANJO_NEAR);
                spr_set_layer_p(gIntro->banjo, 1, 0);
            }
            if (gIntro->banjo) {
                gIntro->scale += 3;
                gIntro->angle += gIntro->angleSpeed;
                gIntro->angleSpeed -= 0x40;
                spr_set_scale_p(gIntro->banjo, gIntro->scale, gIntro->scale, gIntro->angle >> 8);
                spr_set_pos_flags_p(gIntro->banjo, gIntro->x, gIntro->y, 0);
            }
            spr_set_pos_flags_p(gIntro->flash, 190, 80, 0);
            break;
        case 8:     /* Banjo turns and grows */
            if (gIntro->flash) {
                spr_set_pos_flags_p(gIntro->flash, 190, 80, 0);
                if (spr_anim_once(spr_index(gIntro->flash), 0x60))
                    gIntro->flash = NULL;
            }
            gIntro->scale += 3;
            if (gIntro->scale > 0x100)
                gIntro->scale = 0x100;
            gIntro->angle += gIntro->angleSpeed;
            if (gIntro->angleSpeed > 0) {
                if (gIntro->angleSpeed - 0x40 < 0)
                    gIntro->angleSpeed = 0;
                else
                    gIntro->angleSpeed -= 0x40;
            }
            spr_set_scale_p(gIntro->banjo, gIntro->scale, gIntro->scale, gIntro->angle >> 8);
            spr_set_pos_flags_p(gIntro->banjo, gIntro->x, gIntro->y, 0);
            if (gIntro->scale == 0x100 && gIntro->angleSpeed == 0)
                gIntro->state.state = 9;
            break;
        case 9:     /* Banjo waits */
            if (entered)
                gIntro->timer = 80;
            spr_set_pos_flags_p(gIntro->banjo, gIntro->x, gIntro->y, 0);
            if (gIntro->timer == 0)
                gIntro->state.state = 10;
            else
                gIntro->timer--;
            break;
        case 10:    /* the burst */
            if (entered) {
                gIntro->burst = spr_create_ptr(SPR_BURST);
                spr_set_layer_p(gIntro->burst, BURST_LAYER, 0);
            }
            if (spr_anim_once(spr_index(gIntro->burst), 0x40))
                gIntro->burst = NULL;
            if (gIntro->burst == NULL || gIntro->burst->frame >> 8 > 7) {
                if (gIntro->shadow == NULL) {
#ifndef VERSION_PROTO
                    if (is_unlocked(0xA3)) {
                        gIntro->banjo = spr_create_p(SPR_BANJO, 0x6B);
                        gIntro->shadow = spr_create_p(SPR_SHADOW, 0x6B);
                    } else {
#endif
                        gIntro->banjo = spr_create_ptr(SPR_BANJO);
                        gIntro->shadow = spr_create_ptr(SPR_SHADOW);
#ifndef VERSION_PROTO
                    }
#endif
                    spr_set_layer_p(gIntro->banjo, 1, 0);
                    spr_set_layer_p(gIntro->shadow, 1, 0);
                }
                if (gKeysHeld.pressed & 9) {
                    gIntro->state.state = 1;
                    gIntro->state.next = 14;
                }
                if (spr_anim_once(spr_index(gIntro->banjo), 0x30))
                    gIntro->state.state = 11;
            }
            if (gIntro->banjo)
                spr_set_pos_flags_p(gIntro->banjo, gIntro->x, gIntro->y, 0);
            if (gIntro->shadow) {
                spr_set_frame_p(gIntro->shadow, gIntro->banjo->frame);
                spr_set_pos_flags_p(gIntro->shadow, gIntro->x, gIntro->y, 0);
            }
            spr_set_pos_flags_p(gIntro->burst, 80, 80, 0);
            break;
        case 11:    /* the sky moves again */
            gIntro->scroll = &gIntroScrollPlusXPlusY;
            if (intro_scroll_update())
                gIntro->state.state = 12;
            if (gKeysHeld.pressed & 9) {
                gIntro->state.state = 1;
                gIntro->state.next = 14;
            }
            break;
        case 12:    /* the logo falls */
            if (entered) {
                gIntro->logo = spr_create_ptr(SPR_LOGO);
                spr_set_layer_p(gIntro->logo, 0, 0);
#ifdef VERSION_PROTO
                gIntro->logoSpeed = 0x400;
#else
                gIntro->logoSpeed = 0;
                gIntro->logoY = -0x3800;
#endif
            }
            intro_scroll_update();
            if (gIntro->scroll == &gIntroScrollPlusXPlusY) {
                s32 way = intro_scroll_way(gIntro->scroll, &gIntroScrollPlusX) >> 16;

                if (80 - (gIntro->scrollY >> 8) <= way)
                    gIntro->scroll = &gIntroScrollPlusX;
            }
            spr_set_pos_flags_p(gIntro->logo, 120, gIntro->logoY >> 8, 0);
            gIntro->logoSpeed += 0x20;
            if (gIntro->logoSpeed > 0x400)
                gIntro->logoSpeed = 0x400;
            if (gIntro->logoY + gIntro->logoSpeed > 0x3200) {
                gIntro->logoY = 0x3200;
                gIntro->logoSpeed = -(gIntro->logoSpeed * 0xC0 >> 8);
                if (gIntro->logoSpeed > -0x80)
                    gIntro->state.state = 13;
            } else {
                gIntro->logoY += gIntro->logoSpeed;
            }
            if (gKeysHeld.pressed & 9) {
                gIntro->state.state = 1;
                gIntro->state.next = 14;
            }
            break;
        case 13:    /* title screen: press start */
            if (entered) {
#ifndef VERSION_PROTO
                intro_objects_init(&gIntro->objects);
#endif
                gIntro->start = NULL;
                gIntro->timer = 180;
            }
#ifdef VERSION_PROTO
            intro_scroll_update();
            spr_set_pos_flags_p(gIntro->logo, 120, gIntro->logoY >> 8, 0);
            if (gIntro->timer == 0) {
                s32 blink;

                if (gIntro->start == NULL)
                    gIntro->start = spr_ptr(text_sprite_create(16, 2));
                blink = gFrameCounter & 0x1F;
                if (blink > 20)
                    spr_set_pos_flags_p(gIntro->start, 120 - gTextWidth / 2, 136, 0x40);
                else
                    spr_set_pos_flags_p(gIntro->start, 120 - gTextWidth / 2, 136, 0);
            } else {
                gIntro->timer--;
            }
#else
            objects = &gIntro->objects;
            intro_logo_turn(objects);
            intro_racers_fly(&gIntro->objects);
            if (objects->turn < 0)
                spr_set_pos_flags_p(gIntro->logo, 120, gIntro->logoY >> 8, 1);
            else
                spr_set_pos_flags_p(gIntro->logo, 120, gIntro->logoY >> 8, 0);
            intro_scroll_update();
            if (--gIntro->timer < 0) {
                if (gIntro->start == NULL) {
                    gIntro->start = spr_ptr(text_sprite_create(16, 2));
                    snd_play(0x12F, 0x7F, 0x10000);
                }
                if ((gIntro->timer & 0x1F) < 10)
                    spr_set_pos_flags_p(gIntro->start, 120 - gTextWidth / 2, 136, 0x40);
                else
                    spr_set_pos_flags_p(gIntro->start, 120 - gTextWidth / 2, 136, 0);
            }
#endif
            if (gKeysHeld.pressed & 9) {
                gIntro->state.state = 1;
                gIntro->state.next = 14;
            }
            break;
        case 14:    /* to the menu */
            gNextMode = 1;
            gCoursePage = -1;
            break;
        }
#ifndef VERSION_PROTO
        if (gIntro->soundTimer && --gIntro->soundTimer == 0)
            snd_play(gIntro->soundId, gIntro->soundVolume, gIntro->soundPitch);
#endif
        spr_draw_all();
        oam_flush();
        brightness_update(&gIntro->fade);
    }
    frame_wait();
    pal_bg_upload();
    pal_obj_upload();
}
