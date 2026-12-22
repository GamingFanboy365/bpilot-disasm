/* The course of a boss race: start, finish, result */
#include "boss.h"
#include "game.h"
#include "gamesfx.h"

extern vu32 gRaceFlags;
extern u16 gRaceKeysPressed;

#define race_flag(bit) (gRaceFlags & (1 << (bit)))
#define race_flag_set(bit) (gRaceFlags |= 1 << (bit))
#define race_flag_clear(bit) (gRaceFlags &= ~(1 << (bit)))

void fade_to_normal(void);
void fade_to_black(void);
void fade_update(void);

void camera_race_start(s32 kind);
void player_boss_get_pos(s32 *x, s32 *z);
void boss_get_pos(s32 *x, s32 *z);
void boss_monitor_set_speed(struct Object *obj, s32 distance);

/* Object.data */
struct BossMonitor {
    s32 timer;
    s32 time;
};

#define MONITOR(obj) ((struct BossMonitor *)(obj)->data)

/* Object.data of a marker, see act_boss_marker.c */
struct BossMarker {
    s32 sprite;
    s32 unk4[2];
    s32 visible;            /* init_boss_marker makes it 1 after all */
};

void act_boss_monitor(struct Object *obj)
{
    s32 bossX, bossZ, x, z, dx, dz;
    struct Object *player, *boss;

    if ((u32)gGameSetup.phase > 6)
        MONITOR(obj)->time += 2;
    player = gRacerObjects[0];
    boss = gRacerObjects[1];
    if (RACER_INFO(player)->state == 2 || RACER_INFO(player)->state == 3) {
        gGameSetup.ranking.order[0] = RACER_INFO(player)->index;
        gGameSetup.ranking.order[1] = RACER_INFO(boss)->index;
        gGameSetup.currentPlace[RACER_INFO(player)->index] = 0;
        gGameSetup.currentPlace[RACER_INFO(boss)->index] = 1;
    } else if (RACER_INFO(player)->state == 1 || RACER_INFO(player)->state == 4) {
        gGameSetup.ranking.order[0] = RACER_INFO(boss)->index;
        gGameSetup.ranking.order[1] = RACER_INFO(player)->index;
        gGameSetup.currentPlace[RACER_INFO(player)->index] = 1;
        gGameSetup.currentPlace[RACER_INFO(boss)->index] = 0;
    }
    if (gGameSetup.phase == 7 && (BOSS_HEALTH(player) <= 0 || BOSS_HEALTH(boss) <= 0)) {
        if (BOSS_HEALTH(player) >= BOSS_HEALTH(boss)) {
            gGameSetup.place[0] = RACER_INFO(player)->index;
            gGameSetup.place[1] = RACER_INFO(boss)->index;
        } else {
            gGameSetup.place[0] = RACER_INFO(boss)->index;
            gGameSetup.place[1] = RACER_INFO(player)->index;
        }
#ifdef VERSION_PROTO
        if (BOSS_HEALTH(player) <= 0 || RACER_INFO(boss)->flags & RACER_CRASHED)
#else
        if (RACER_INFO(player)->flags & RACER_CRASHED || RACER_INFO(boss)->flags & RACER_CRASHED)
#endif
            gGameSetup.phase = 9;
    }
    fade_update();
    switch (gGameSetup.phase) {
    case 0:
        fade_to_normal();
        obj_initialise(obj_new(7), 0);
        camera_race_start(1);
        gGameSetup.phase = 1;
        music_play_if_changed(7);
        MONITOR(obj)->timer = 120;
        break;
    case 1:
        if (MONITOR(obj)->timer > 0) {
            MONITOR(obj)->timer -= 2;
        } else if (race_flag(11) && 9 & gRaceKeysPressed) {
            audio_halt_tune();
            fade_to_black();
            gGameSetup.phase = 2;
        }
        break;
    case 2:
        if (race_flag(11)) {
            fade_to_normal();
            gFrameCount = (gFrameCount & ~4) | 1;
            gGameSetup.phase = 4;
            camera_race_start(2);
            music_play_if_changed(8);
            MONITOR(obj)->timer = 160;
        }
        break;
    case 4:
        if (race_flag(11))
            race_flag_clear(6);
        if (MONITOR(obj)->timer > 0) {
            MONITOR(obj)->timer -= 2;
        } else {
            gGameSetup.phase = 5;
            MONITOR(obj)->timer = 80;
            gamesfx_play(300, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(0x1E), 0);
        }
        break;
    case 5:
        if (MONITOR(obj)->timer > 0) {
            MONITOR(obj)->timer -= 2;
        } else {
            gGameSetup.phase = 6;
            MONITOR(obj)->timer = 40;
            gRaceFlags |= 2;
            gFrameCount |= 0x40;
            gamesfx_play(0x103, 127, 0x10000, 1, -1, 0);
            obj_initialise(obj_new(0x1F), 0);
        }
        break;
    case 6:
        if (MONITOR(obj)->timer > 0) {
            MONITOR(obj)->timer -= 2;
        } else {
            music_request(gLevelHeaders[gGameSetup.level].raceMusic, 0);
            gGameSetup.phase = 7;
        }
        break;
    case 8:
        if (!race_flag(6))
            race_flag_set(6);
        if (gGameSetup.place[gLocalPlayerIndex] > 3)
            music_play_if_changed(11);
        else if (gGameSetup.place[gLocalPlayerIndex] == 0)
            music_play_if_changed(9);
        else
            music_play_if_changed(10);
        gGameSetup.phase = 9;
        break;
    case 9:
        if (!race_flag(6))
            race_flag_set(6);
        fade_to_black();
        gGameSetup.phase = 10;
        break;
    case 10:
        if (race_flag(11))
            gRaceFlags |= 0x20;
        break;
    }
    player_boss_get_pos(&x, &z);
    boss_get_pos(&bossX, &bossZ);
    dx = x - bossX;
    dz = z - bossZ;
    boss_monitor_set_speed(gRacerObjects[1], isqrt(dx * dx + dz * dz));
}

void init_boss_monitor(struct Object *obj)
{
    struct Object *marker;

    obj->flags = 5;
    marker = obj_new(0x37);
    ((struct BossMarker *)marker->data)->sprite = 0;
    marker->y = 0xAE00;
    marker->x = 0x6000;
    ((struct BossMarker *)marker->data)->visible = 0x8400;
    obj_initialise(marker, 8);
    marker = obj_new(0x37);
    ((struct BossMarker *)marker->data)->sprite = 1;
    marker->y = 0xC000;
    marker->x = 0x6000;
    ((struct BossMarker *)marker->data)->visible = 0x9600;
    obj_initialise(marker, 8);
    obj_initialise(obj_new(5), 8);
    gGameSetup.phase = 0;
    MONITOR(obj)->time = 0;
    MONITOR(obj)->timer = 0xA0;
    gFrameCount = (gFrameCount & ~1) | 4;
}
