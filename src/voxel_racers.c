/* Who flies in the race: characters, planes, start places; the order of the planes */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"
#include "voxel_object.h"
#include "voxel_race.h"

struct RacePlace {
    u8 id;
    u8 finished;
    s32 gates;                  /* passed since the start */
    s32 distance;               /* to the last one, only good for a comparison */
};

extern struct PlayerInit gPlayerInit;
extern struct Object *gLocalPlayerObj;
extern struct Player *gLocalPlayerStruct;
extern const u8 gCharStandardPlaneFrom[][2];
extern const s32 gPlaneColliderKinds[][3];

extern u32 link_player_count(void);
extern s32 unlock_flag_test(s32 flag);
extern s32 rand(s32 n);
extern s32 default_opponent_get(void);
extern struct LayoutRecord *obj_layout_find_id(s32 id);
extern void camera_set_target(struct Object *obj);
extern void camera_set_mode2(s32 mode);
extern void camera_start(s32 mode);

void race_positions_update(void);

/* In a GP the plane comes from the class: 0 the weak one, 2 the good one; in the middle class each
   character changes to plane 1 from a course of its own */
void racer_set(s32 i, s8 character)
{
    s32 plane, local, input;
    u32 n;

    gGameMode.racers[i].character = character;
    if (gGameMode.mode == 1) {
        switch (gGameMode.gpClass) {
        case 0:
            plane = 0;
            break;
        case 1:
            if ((u32)gGameMode.cup >= gCharStandardPlaneFrom[character][0] && gGameMode.track >= gCharStandardPlaneFrom[character][1])
                plane = 1;
            else
                plane = 0;
            break;
        case 2:
        case 3:
            plane = 2;
            break;
        default:
            plane = -1;
            break;
        }
    } else {
        plane = gGameMode.plane;
    }
    gGameMode.racers[i].slot = i;
    gGameMode.racers[i].rank = i;
    local = 0;
    input = 6;
    if (gLinkActive) {
        for (n = 0; n < link_player_count(); n++) {
            if (i == n) {
                local = 1;
                input = i + 2;
                break;
            }
        }
    } else if (i == gGameMode.myLinkId) {
        local = 1;
        input = 1;
    }
    if (local) {
        gGameMode.racers[i].plane = gGameMode.plane;
        gGameMode.racers[i].input = input;
    } else {
        gGameMode.racers[i].plane = plane;
        gGameMode.racers[i].input = 6;
    }
}

void racer_clear(s32 i)
{
    gGameMode.racers[i].character = -1;
    gGameMode.racers[i].plane = -1;
    gGameMode.racers[i].slot = -1;
    gGameMode.racers[i].input = -1;
    gGameMode.racers[i].rank = i;
    gGameMode.racers[i].lapsBehind = 0;
    gGameMode.racers[i].timeBehind = 0;
}

/* Characters 1, 2 and 4 are in every GP; after its first race the winner starts last */
void racers_setup(void)
{
    s8 chars[8];
    s32 i;

    switch (gGameMode.mode) {
    case 1:
        if (gLinkActive)
            gGameMode.racerCount = 4;
        else
            gGameMode.racerCount = 8;
        if (gGameMode.track == 0) {
            s32 a = -1, b = -1, c = -1;

            for (i = 0; i < 8; i++)
                racer_clear(i);
            for (i = 0; i < gGameMode.playerCount; i++) {
                chars[i] = gGameMode.chosenChars[i];
                if (chars[i] == 1)
                    a = i;
                if (chars[i] == 2)
                    b = i;
                if (chars[i] == 4)
                    c = i;
            }
            for (i = gGameMode.playerCount; i < gGameMode.racerCount; i++) {
                s32 character, used, j;

                if (a == -1) {
                    character = 1;
                    a = i;
                } else if (b == -1) {
                    character = 2;
                    b = i;
                } else if (c == -1) {
                    character = 4;
                    c = i;
                } else {
                    do {
                        if (unlock_flag_test(0x6C))
                            character = rand(9);
                        else
                            character = rand(8);
                        used = 0;
                        for (j = 0; j < i; j++) {
                            if (chars[j] == character)
                                used = 1;
                        }
                    } while (used == 1);
                }
                chars[i] = character;
            }
            for (i = 0; i < gGameMode.racerCount; i++)
                racer_set(i, chars[i]);
        } else {
            for (i = 0; i < gGameMode.racerCount; i++)
                gGameMode.racers[i].slot = gGameMode.racerCount - gGameMode.racers[i].rank - 1;
        }
        break;
    case 2:
        gGameMode.racerCount = 1;
        for (i = 0; i < 8; i++)
            racer_clear(i);
        racer_set(0, gGameMode.chosenChars[gGameMode.myLinkId]);
        racer_set(1, default_opponent_get());
        break;
    case 8:
        gGameMode.racerCount = 2;
        for (i = 0; i < 8; i++)
            racer_clear(i);
        racer_set(0, gGameMode.chosenChars[gGameMode.myLinkId]);
        if (gGameMode.jiggyClass == 1)
            racer_set(1, 5);
        else
            racer_set(1, 8);
        break;
    case 4:
        for (i = 0; i < 8; i++)
            racer_clear(i);
        if (gLinkActive)
            gGameMode.racerCount = link_player_count();
        else
            gGameMode.racerCount = 1;
        if (gLinkActive) {
            for (i = 0; i < gGameMode.racerCount; i++)
                racer_set(i, gGameMode.chosenChars[i]);
        } else {
            racer_set(0, gGameMode.chosenChars[gGameMode.myLinkId]);
        }
        break;
    case 0x10:
        gGameMode.racerCount = 8;
        for (i = 0; i < 8; i++)
            racer_clear(i);
        for (i = 0; i < gGameMode.racerCount; i++)
            racer_set(i, i);
        break;
    case 0x20:
    case 0x40:
    case 0x80:
        gGameMode.racerCount = 0;
        break;
    }
}

/* Creates the planes of all racers at their start places; the camera follows the local player.
   Without link both branches of the option invertY give 1 */
void players_create(void)
{
    s32 i;

    for (i = 0; i < gGameMode.racerCount; i++) {
        struct LayoutRecord *record;

        gPlayerInit.character = gGameMode.racers[i].character;
        gPlayerInit.plane = gGameMode.racers[i].plane;
        gPlayerInit.input = gGameMode.racers[i].input;
        gPlayerInit.invertY = 0;
        record = obj_layout_find_id(gGameMode.racers[i].slot);
        gObjLayoutRecord = record;
        if (gLinkActive) {
            if (i < link_player_count() && gSaveData.invertYLink[i])
                gPlayerInit.invertY = 1;
        } else if (i == gGameMode.myLinkId) {
            if (gSaveData.invertY)
                gPlayerInit.invertY = 1;
            else
                gPlayerInit.invertY = 1;
        }
        gPlayerObjects[i] = obj_create(2, 4, record->x, record->z, record->y);
        gPlayerObjects[i]->u.player->id = i;
        obj_add_collider(gPlayerObjects[i], gPlaneColliderKinds[gGameMode.racers[i].character][gGameMode.racers[i].plane]);
        if (gGameMode.myLinkId == i) {
            camera_set_target(gPlayerObjects[i]);
            camera_set_mode2(1);
            camera_start(2);
            gLocalPlayerObj = gPlayerObjects[i];
            gLocalPlayerStruct = gLocalPlayerObj->u.player;
        }
    }
    if (gGameMode.mode != 2)
        race_positions_update();
}

/* Sorts the planes by gates and distance; those that are home keep their places */
void race_positions_update(void)
{
    struct RacePlace places[8];
    struct RacePlace temp;
    s32 gateCount = gRaceState->gateCount;
    s32 i, j, swapped;

    for (i = 0; i < gGameMode.racerCount; i++) {
        struct Object *obj = gPlayerObjects[i];
        struct Player *player = obj->u.player;
        s32 rank = gGameMode.racers[i].rank;
        s32 gates = player->lap * gateCount;

        if (player->forward)
            gates += player->gate;
        else
            gates -= gateCount - player->gate;
        places[rank].id = i;
        places[rank].finished = player->finished;
        places[rank].gates = gates;
        places[rank].distance = gate_side(obj->x, obj->z, player->gate);
    }
    for (i = 1; i < gGameMode.racerCount; i++) {
        swapped = 0;
        for (j = 0; j < gGameMode.racerCount - i; j++) {
            if (places[j].finished == 0) {
                if (places[j].gates < places[j + 1].gates) {
                    temp = places[j];
                    places[j] = places[j + 1];
                    places[j + 1] = temp;
                    swapped = 1;
                } else if (places[j].gates == places[j + 1].gates && places[j].distance < places[j + 1].distance) {
                    temp = places[j];
                    places[j] = places[j + 1];
                    places[j + 1] = temp;
                    swapped = 1;
                }
            }
        }
        if (!swapped)
            break;
    }
    for (i = 0; i < gGameMode.racerCount; i++) {
        struct Racer *racers = gGameMode.racers;
        racers[places[i].id].rank = i;
    }
}

#endif
