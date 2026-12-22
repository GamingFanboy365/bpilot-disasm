/* Differs in the registers of the loop variables (the ROM has one more on the stack), and the ROM loads gPlaneColliderKinds before the index */
#include "voxel_frontend.h"
#include "voxel_object.h"
#include "voxel_race.h"

extern struct PlayerInit gPlayerInit;
extern u8 gLocalPlayer;
extern struct Object *gLocalPlayerObj;
extern struct Player *gLocalPlayerStruct;
extern const s32 gPlaneColliderKinds[][3];

extern u32 link_player_count(void);
extern struct LayoutRecord *obj_layout_find_id(s32 id);
extern void camera_set_target(struct Object *obj);
extern void camera_set_mode2(s32 mode);
extern void camera_start(s32 mode);
extern void race_positions_update(void);

/* Creates the planes of all racers at their start places; the camera follows the local player.
   The option invertY is read but not used without link: the value is always 1 */
void players_create(void)
{
    s32 i;
    struct GameMode *gm = &gGameMode;

    for (i = 0; i < gGameMode.racerCount; i++) {
        struct Racer *racer = &gm->racers[i];
        struct LayoutRecord *record;

        gPlayerInit.character = racer->character;
        gPlayerInit.plane = racer->plane;
        gPlayerInit.input = racer->input;
        gPlayerInit.invertY = 0;
        record = obj_layout_find_id(racer->slot);
        gObjLayoutRecord = record;
        if (gLinkActive) {
            if (i < link_player_count() && gSaveData.invertYLink[i])
                gPlayerInit.invertY = 1;
        } else if (i == gLocalPlayer) {
            gSaveData.invertY;
            gPlayerInit.invertY = 1;
        }
        gPlayerObjects[i] = obj_create(2, 4, record->x, record->z, record->y);
        gPlayerObjects[i]->u.player->id = i;
        obj_add_collider(gPlayerObjects[i], gPlaneColliderKinds[gGameMode.racers[i].character][gGameMode.racers[i].plane]);
        if (gLocalPlayer == i) {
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
