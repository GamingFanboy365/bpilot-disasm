/* The battle: set-up, damage and "shot down"; also the buttons of all players and the volume */
#include "object.h"
#include "main.h"
#include "link.h"
#include "animation.h"
#include "gamesfx.h"
#include "act_hud.h"
#include "act_pause.h"

struct BattleMonitorData {
    s32 timer;
    s32 clock;
};

/* Object.data of a health meter */
struct BattleMeterData {
    /* 00 */ s32 racer;
    /* 04 */ s32 unk4[2];
    /* 0C */ s32 endY;
};

struct ShotDownData {
    s32 timer;
    s32 visible;
};

struct BattleMeterPos {
    s32 x;
    s32 y;
    s32 endY;
};

extern const struct BattleMeterPos gBattleMeterPos[4];
extern const s32 gCharDamageFactor[9];
extern const s32 gSoundVolumeCurve[17];
extern s32 gPausePlayer;
extern s32 gRaceInputDelay;
extern u16 gInputPressed;
extern u16 gInputHeld;

extern s32 link_my_id_wrapper(void);
extern s32 link_player_count_wrapper(void);

void init_battle_monitor(struct Object *obj)
{
    struct BattleMonitorData *data;
    const struct BattleMeterPos *pos = gBattleMeterPos;
    s32 i;

    obj->flags = 5;
    obj_initialise(obj_new(9), 8);
    for (i = 0; i < gGameSetup.racerCount; i++) {
        struct Object *meter = obj_new(0x37);
        struct BattleMeterData *meterData;

        ((struct BattleMeterData *)meter->data)->racer = i;
        meterData = meter->data;
        meter->x = pos[i].x << 8;
        meter->y = pos[i].y << 8;
        meterData->endY = pos[i].endY << 8;
        obj_initialise(meter, 8);
    }
    obj_initialise(obj_new(5), 8);
    gGameSetup.phase = 0;
    data = obj->data;
    data->clock = 0;
    data->timer = 160;
    gFrameCount = (gFrameCount & ~1) | 4;
}

void racer_take_damage(struct Object *racer, s32 damage)
{
    struct RacerData *data = racer->data;
    s32 factor = gCharDamageFactor[gGameSetup.character[data->racer]];

    data->energy -= damage * factor >> 12;
}

void init_hud_shot_down(struct Object *obj)
{
    struct ShotDownData *data;

    obj->flags = HUD_SPRITE_FLAGS;
    obj->x = 120 << 8;
    obj->y = 80 << 8;
    obj->sprite = spr_get_info(text_length(0x147));
    hud_text_draw_id(0x147, FONT_BIG, obj->sprite, 0, 0);
    hud_center_text(obj);
    obj_add_draw(obj);
    data = obj->data;
    data->timer = 0;
    data->visible = 1;
}

void act_hud_shot_down(struct Object *obj)
{
    struct ShotDownData *data = obj->data;

    if (data->timer > 29) {
        data->visible ^= 1;
        data->timer = 0;
    } else {
        data->timer += 2;
    }
    if (data->visible) {
        if (!bit_get(obj->flags, OBJ_DRAW))
            obj_add_draw(obj);
    } else {
        if (bit_get(obj->flags, OBJ_DRAW))
            obj_remove_draw(obj);
    }
    if ((u32)gGameSetup.phase > 7)
        obj_free(obj);
}

void race_input_init(void)
{
    s32 i;

    if (gLinkMode == 0) {
        gLocalPlayerIndex = 0;
        gRacePlayerCount = 1;
        race_flag_clear(RACE_LINK);
    } else {
        gLocalPlayerIndex = link_my_id_wrapper();
        gRacePlayerCount = link_player_count_wrapper();
        race_flag_set(RACE_LINK);
    }
    gRaceTicks = 0;
    gInputPressed = 0;
    gInputHeld = 0;
    for (i = 0; i < 4; i++) {
        gPlayerKeysHeld[i] = 0;
        gPlayerKeysPressed[i] = 0;
        gPlayerRacePhase[i] = 0xFFFF;
    }
    gPausePlayer = -1;
#ifdef VERSION_PROTO
    gRaceInputDelay = 20;
#else
    gRaceInputDelay = 10;
#endif
}

void pause_player_set(s32 player)
{
    gPausePlayer = player;
}

s32 pause_player_get(void)
{
    return gPausePlayer;
}

static inline s32 sfx_level(s32 balance, s32 master)
{
    return (balance < 0 ? balance + 16 : 16) * master >> 4;
}

static inline s32 music_level(s32 balance, s32 master)
{
    return (balance > 0 ? 16 - balance : 16) * master >> 4;
}

void sound_volume_apply(void)
{
    s32 sfx = sfx_level(gSoundVolume.balance, gSoundVolume.master);
    s32 music = music_level(gSoundVolume.balance, gSoundVolume.master);

    music_set_volume(gSoundVolumeCurve[music] * gSoundVolume.music >> 7);
    audio_set_fx_vol(gSoundVolumeCurve[sfx] * gSoundVolume.sfx >> 7);
}

void music_play_if_changed(s32 song)
{
    if (song < 0) {
        audio_halt_tune();
    } else if (music_current() != song) {
        music_play(song);
        music_set_volume(music_volume_get() * 100 >> 8);
    }
}

void sound_set_master(s32 volume)
{
    gSoundVolume.master = volume;
    sound_volume_apply();
}

void sound_set_sfx_volume(s32 volume)
{
    gSoundVolume.sfx = volume;
    sound_volume_apply();
}

void sound_set_music_volume(s32 volume)
{
#ifdef VERSION_PROTO
    gSoundVolume.music = volume;
#else
    gSoundVolume.music = volume * music_volume_get() >> 8;
#endif
    sound_volume_apply();
}

void sound_set_balance(s32 balance)
{
    gSoundVolume.balance = balance;
    sound_volume_apply();
}
