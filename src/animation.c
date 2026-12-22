/* Animation scripts, palettes and fades, the racers' palette effects, ghosts */
#include "gba.h"
#include "object.h"
#include "main.h"
#include "game.h"
#include "animation.h"

#define RACER_FLASH 0x100000        /* as in racer.h */

struct Rle8 {
    u8 unk0[0x14];
};

struct GhostEvent {
    /* 00 */ s32 time;
    /* 04 */ u8 type;           /* 0 autopilot booster, 1 blue booster */
    /* 05 */ s8 next;           /* id of the next blue booster */
    /* 08 */ s32 stunt;
    /* 0C */ s32 boostTime;
    /* 10 */ s32 heading;
};

#define GHOST_EVENTS 6
#define GHOST_SIZE 0x2A30

/* OBJ palettes wanted by the sprites of a frame */
struct PalSlots {
    /* 00 */ s32 count;
    /* 04 */ s32 unk4;
    /* 08 */ const u16 *palettes[16];
    /* 48 */ s32 last;
    /* 4C */ s32 lastSlot;
};

struct PulseColor {
    s16 r, g, b;
    s16 dr, dg, db;
};

/* A palette going back and forth between two sets of colours, 6.10 fixed point */
struct RacerPulse {
    /* 00 */ s32 accel;
    /* 04 */ s32 phase;
    /* 08 */ s32 speed;
    /* 0C */ struct PulseColor colors[16];
    /* CC */ u16 palette[16];
};

extern s32 gFadeBrightness;
extern s32 gFadeLevel;
extern s32 gFadeStep;
extern s32 gFadeMode;
extern s32 gObjPalFade;
extern vu32 gPalDirty;
extern u16 gPalBuffer[256];
extern struct PalSlots gPalSlots[3];
extern u16 gPalSlotCache1[8];
extern u16 gPalSlotCache2[8];
extern struct RacerPulse gRacerPulse[8];
extern const u16 *const gJinjoPalettes[];

extern s32 gGhostRecIndex;
extern s32 gGhostPlayIndex;
extern u16 gGhostLastKeys;
extern struct Rle8 gGhostRle[2];
extern u8 gGhostData[2][GHOST_SIZE];
extern struct GhostEvent gGhostEvents[2][GHOST_EVENTS];
extern u8 gGhostEventCount[2];
extern u8 gGhostEventOverflow[2];

extern s32 is_jinjo_class(void);
extern void pal_copy_bright(const u16 *src, u16 *dst, s32 count, s32 brightness) IWRAM_CODE;
extern void rle8_init(struct Rle8 *rle, u8 *buffer, s32 size);
extern void rle8_clear(struct Rle8 *rle);
extern void rle8_rewind(struct Rle8 *rle);
extern s32 rle8_full(struct Rle8 *rle);
extern void rle8_load(struct Rle8 *rle, const u8 *data, s32 size);
extern void rle8_put(struct Rle8 *rle, u8 value);
extern u8 rle8_get(struct Rle8 *rle);
extern void ghost_booster_blue(struct Object *obj, s32 next, s32 stunt, s32 heading, s32 boostTime);
extern void player_touch_booster_autopilot(struct Object *obj);

void spr_release_anim(s32 sprite)
{
    if (gSprites[sprite].anim < 0)
        gAnims[gSprites[sprite].anim & 0x7FFF].users--;
    gSprites[sprite].anim = 0;
}

void pal_init(void)
{
    gPalDirty = -1;
    {
        u16 zero = 0;
        CpuSet(&zero, gPalBuffer, CPU_FILL | sizeof(gPalBuffer) / 2);
    }
    gFadeBrightness = 0;
    gObjPalFade = 0;
    {
        u16 zero = 0;
        CpuSet(&zero, gPalSlots, CPU_FILL | sizeof(gPalSlots) / 2);
    }
    {
        u16 zero = 0;
        CpuSet(&zero, gPalSlotCache1, CPU_FILL | sizeof(gPalSlotCache1) / 2);
    }
    {
        u16 zero = 0;
        CpuSet(&zero, gPalSlotCache2, CPU_FILL | sizeof(gPalSlotCache2) / 2);
    }
}

void pal_slots_reset(void)
{
    struct PalSlots *slots = &gPalSlots[gDrawBuffer];

    slots->count = 0;
    slots->last = 0;
}

void pal_load(const u16 *pal)
{
    CpuSet(pal, gPalBuffer, 256);
    gPalDirty |= 0xFFFF;
}

void fade_start(void)
{
    gFadeLevel = gFadeBrightness << 8;
    race_flag_clear(RACE_FADE_DONE);
    if (!race_flag_get(RACE_FADING)) {
        REG16(0x04000000) &= ~0x2000;
        REG16(0x04000000) &= ~0x4000;
    }
}

void fade_update(void)
{
    if (gFadeStep == 0)
        return;
    gFadeLevel += race_flag_get(RACE_RUNNING) ? gFadeStep * 2 : gFadeStep;
    switch (gFadeMode) {
    case 0:
        if (gFadeLevel < 0) {
            gFadeLevel = 0;
            gFadeStep = 0;
            race_flag_set(RACE_FADE_DONE);
            REG16(0x04000048) = 0x3F;
            REG16(0x0400004A) = 0;
            REG16(0x04000044) = 160;
            REG16(0x04000040) = 0xF0F0;
            REG16(0x04000000) |= 0x2000;
        }
        break;
    case 1:
        if (gFadeStep > 0) {
            if (gFadeLevel >= 0x1000) {
                gFadeLevel = 0x1000;
                gFadeStep = 0;
                race_flag_set(RACE_FADE_DONE);
            }
        } else {
            if (gFadeLevel <= 0x1000) {
                gFadeLevel = 0x1000;
                gFadeStep = 0;
                race_flag_set(RACE_FADE_DONE);
            }
        }
        /* fall through */
    case 2:
        if (gFadeLevel > 0x2000) {
            gFadeLevel = 0x2000;
            gFadeStep = 0;
            race_flag_set(RACE_FADE_DONE);
        }
        break;
    }
    gFadeBrightness = gFadeLevel >> 8;
    gPalDirty = -1;
}

void fade_to_black(void)
{
    fade_start();
    gFadeStep = -0x80;
    gFadeMode = 0;
}

void fade_to_normal(void)
{
    fade_start();
    gFadeStep = gFadeLevel > 0x1000 ? -0x80 : 0x80;
    gFadeMode = 1;
}

void fade_to_white(void)
{
    fade_start();
    gFadeStep = 0x80;
    gFadeMode = 2;
}

/* level 0-16 */
void pal_blend_to_color(const u16 *src, u16 *dst, u32 count, s32 level, s32 color)
{
    s32 r, g, b, r2, g2, b2;

    r2 = color & 0x1F;
    g2 = (color >> 5) & 0x1F;
    b2 = (color >> 10) & 0x1F;
    if (level > 16)
        level = 16;
    r2 *= 16 - level;
    g2 *= 16 - level;
    b2 *= 16 - level;
    while (count--) {
        r = *src++;
        b = (r >> 10) & 0x1F;
        g = (r >> 5) & 0x1F;
        r &= 0x1F;
        r = (r * level + r2) >> 4;
        g = (g * level + g2) >> 4;
        b = (b * level + b2) >> 4;
        *dst++ = b << 10 | g << 5 | r;
    }
}

void pal_commit(void)
{
    s32 i;
    struct PalSlots *slots = &gPalSlots[gShowBuffer];
    const u16 *src;
    u16 *dst;

    if (gPalDirty) {
        src = gPalBuffer;
        dst = (u16 *)PLTT;
        for (i = 0; i < 16; i++, src += 16, dst += 16) {
            if (gPalDirty & (1 << i))
                pal_copy_bright(src, dst, 16, gFadeBrightness);
        }
    }
    gPalDirty = 0;
    for (i = 0; i < slots->count; i++)
        pal_blend_to_color(slots->palettes[i], (u16 *)(PLTT + 0x200) + i * 16, 16, gObjPalFade, *(vu16 *)PLTT);
}

const u16 *racer_get_palette(s32 racer)
{
    if (is_jinjo_class() && racer >= gGameMode.playerCount)
        return gJinjoPalettes[racer];
    return gSpriteTable[gCharInfo[gGameSetup.character[racer]]->sprite].palette;
}

void racer_restore_palette(struct Object *obj)
{
    s32 sprite = obj->sprite;
    struct RacerData *data = obj->data;

    gSprites[sprite].palette = racer_get_palette(data->racer);
}

const struct CharInfo *racer_init_character(struct Object *obj)
{
    struct RacerData *data = obj->data;
    s32 racer = data->racer;
    const struct CharInfo *info = gCharInfo[gGameSetup.character[racer]];
    const u16 *from, *to;
    struct PulseColor *color;
    s32 i, r, g, b, r2, g2, b2;

    data->mass = info->mass;
    data->inverseMass = 0x10000 / info->mass;
    obj_set_hitbox(obj, info->radius << 8, 0, 0, 1 << OBJ_HIT_SPHERE);
    obj_add_vector_hit(obj);
    from = racer_get_palette(((struct RacerData *)obj->data)->racer);
    to = info->pulsePalette;
    color = gRacerPulse[racer].colors;
    for (i = 0; i < 16; i++) {
        r = from[i] & 0x1F;
        g = (from[i] >> 5) & 0x1F;
        b = (from[i] >> 10) & 0x1F;
        r2 = to[i] & 0x1F;
        g2 = (to[i] >> 5) & 0x1F;
        b2 = (to[i] >> 10) & 0x1F;
        color->r = r << 10;
        color->g = g << 10;
        color->b = b << 10;
        color->dr = (r2 - r) << 10;
        color->dg = (g2 - g) << 10;
        color->db = (b2 - b) << 10;
        color++;
    }
    gRacerPulse[racer].speed = 0;
    gRacerPulse[racer].phase = 0;
    gRacerPulse[racer].accel = 0;
    return info;
}

void racer_setup_sprite(struct Object *obj)
{
    const struct CharInfo *info = gCharInfo[gGameSetup.character[((struct RacerData *)obj->data)->racer]];
    s32 sprite;

    obj_setup_sprite(obj, info->sprite, SETUP_SHADOW | SETUP_ANIM | SETUP_PALETTE);
    sprite = obj->sprite;
    gSprites[sprite].scale = info->scale;
    spr_set_shadow_size(sprite);
}

const struct CharInfo *char_info(s32 character)
{
    return gCharInfo[character];
}

void racer_pal_pulse_reset(struct Object *obj)
{
    struct RacerPulse *pulse = &gRacerPulse[((struct RacerData *)obj->data)->racer];

    pulse->speed = 0x100000;
    pulse->phase = 0;
    pulse->accel = 0;
}

void racer_pal_pulse_end(struct Object *obj)
{
    racer_restore_palette(obj);
}

/* All colours of the racer flash for a moment */
void racer_flash_palette(struct Object *obj)
{
    struct RacerData *data = obj->data;
    const u16 *palette = gCharInfo[gGameSetup.character[data->racer]]->flashPalette;

    gSprites[obj->sprite].palette = palette;
    data->flashTimer = 10;
    data->flags |= RACER_FLASH;
}

void racer_flash_end(struct Object *obj)
{
    struct RacerData *data;

    racer_restore_palette(obj);
    data = obj->data;
    data->flashTimer = 0;
    data->flags &= ~RACER_FLASH;
}

void racer_flash_update(struct Object *obj)
{
    struct RacerData *data = obj->data;

    data->flashTimer -= 2;
    if (data->flashTimer <= 0)
        racer_flash_end(obj);
}

void ghost_events_reset(void)
{
    gGhostEventCount[0] = 0;
    gGhostEventCount[1] = 0;
    gGhostEventOverflow[0] = 0;
    gGhostEventOverflow[1] = 0;
}

void ghost_init(void)
{
    gGhostRecIndex = 0;
    gGhostPlayIndex = -1;
    gGhostLastKeys = 0;
    rle8_init(&gGhostRle[0], gGhostData[0], GHOST_SIZE);
    rle8_init(&gGhostRle[1], gGhostData[1], GHOST_SIZE);
    ghost_events_reset();
}

void ghost_reset(void)
{
    ghost_init();
    ghost_events_reset();
}

void ghost_events_clear(void)
{
    gGhostEventCount[gGhostRecIndex] = 0;
    gGhostEventOverflow[gGhostRecIndex] = 0;
}

void ghost_restart(void)
{
    gGhostLastKeys = 0;
    rle8_clear(&gGhostRle[gGhostRecIndex]);
    rle8_rewind(&gGhostRle[gGhostRecIndex ^ 1]);
    ghost_events_clear();
}

/* Makes the recording the ghost to race against */
s32 ghost_keep(void)
{
    if (rle8_full(&gGhostRle[gGhostRecIndex]) || gGhostEventOverflow[gGhostRecIndex]) {
        gGhostPlayIndex = -1;
    } else {
        gGhostPlayIndex = gGhostRecIndex;
        gGhostRecIndex ^= 1;
    }
    rle8_clear(&gGhostRle[gGhostRecIndex]);
    rle8_rewind(&gGhostRle[gGhostRecIndex ^ 1]);
    ghost_events_clear();
    return gGhostPlayIndex != -1;
}

void ghost_load(const u8 *data, s32 size)
{
    rle8_clear(&gGhostRle[gGhostRecIndex]);
    rle8_load(&gGhostRle[gGhostRecIndex], data, size);
    ghost_keep();
    ghost_events_clear();
}

s32 ghost_exists(void)
{
    if (gGhostPlayIndex == -1)
        return 0;
    return 1;
}

/* Select and Start are left out, so that the keys fit in a byte */
void ghost_set_joy(u16 pressed, u16 held)
{
    u32 keys = held;

    keys = (keys & 3) | (keys & 0xFFF3) >> 2;
    rle8_put(&gGhostRle[gGhostRecIndex], keys);
}

void ghost_get_joy(u16 *pressed, u16 *held)
{
    u16 keys = rle8_get(&gGhostRle[gGhostPlayIndex]);

    keys = (keys & 3) | keys << 2;
    *pressed = keys & ~gGhostLastKeys;
    *held = keys;
    gGhostLastKeys = keys;
}

void ghost_event_add_blue(s32 next, s32 stunt, s32 heading, s32 boostTime)
{
    struct GhostEvent *event;

    if (gGhostEventCount[gGhostRecIndex] < GHOST_EVENTS) {
        event = &gGhostEvents[gGhostRecIndex][gGhostEventCount[gGhostRecIndex]];
        event->time = gGameSetup.clock;
        event->type = 1;
        event->next = next;
        event->stunt = stunt;
        event->heading = heading;
        event->boostTime = boostTime;
        gGhostEventCount[gGhostRecIndex]++;
    } else {
        gGhostEventOverflow[gGhostRecIndex] = 1;
    }
}

void ghost_event_add_autopilot(void)
{
    struct GhostEvent *event;

    if (gGhostEventCount[gGhostRecIndex] < GHOST_EVENTS) {
        event = &gGhostEvents[gGhostRecIndex][gGhostEventCount[gGhostRecIndex]];
        event->time = gGameSetup.clock;
        event->type = 0;
        gGhostEventCount[gGhostRecIndex]++;
    } else {
        gGhostEventOverflow[gGhostRecIndex] = 1;
    }
}

void ghost_events_play(struct Object *obj)
{
    struct GhostEvent *event = gGhostEvents[gGhostPlayIndex];
    u32 count = gGhostEventCount[gGhostPlayIndex];

    while (count--) {
        if (event->time == gGameSetup.clock) {
            if (event->type)
                ghost_booster_blue(obj, event->next, event->stunt, event->heading, event->boostTime);
            else
                player_touch_booster_autopilot(obj);
        }
        event++;
    }
}
