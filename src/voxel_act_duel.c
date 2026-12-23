/* Objects of the two duels: notes, centre, hoops, radar markers and the icons of the HUD */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_util.h"

enum {
    TYPE_PLAYER = 2,
    TYPE_NOTE_RED = 0x3F,
    TYPE_NOTE_BLUE,
    TYPE_DUEL_CENTRE = 0x43,
    TYPE_RADAR_MARKER = 0x45,
    TYPE_HUD_NOTE,
    TYPE_HUD_HEAD,
    TYPE_HOOP
};

/* Palettes of the notes, also of the hoops */
#define PAL_BLUE 0xA1
#define PAL_RED 0xA2

struct HudPos {
    s32 x;
    s32 y;
};

extern struct RaceMode gGameMode;
extern s32 (*gAtan2Func)(s32 y, s32 x);
extern const s16 gSinTable256[256];
extern const s32 gCharIconSprites[];
extern const struct HudPos gHudNoteIconPos[4][2];

extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 voxel_get_height(s32 x, s32 z);
extern void race_set_state(s32 state);
extern void sprite_res_set_shared(s32 resource);
extern struct Object *obj_find_type(s32 type);

struct Object *radar_marker_create(s32 frame, struct Object *target);
void duel_note_wait(struct Object *obj);
void duel_note_carried(struct Object *obj);
void duel_note_sink(struct Object *obj);
void hud_note_icon_add(s32 red);

struct Object *plane_find_by_index(s32 player)
{
    struct Object *obj;

    for (obj = gObjWorldHead; obj; obj = obj->next) {
        if (obj->type == TYPE_PLAYER && obj->u.player->id == player)
            return obj;
    }
    return NULL;
}

void duel_notes_link_centre(void)
{
    struct Object *obj;

    for (obj = gObjWorldHead; obj; obj = obj->next) {
        switch ((u32)obj->type) {
        case TYPE_NOTE_RED:
        case TYPE_NOTE_BLUE:
            obj->u.note.centre = obj_find_type(TYPE_DUEL_CENTRE);
            break;
        }
    }
}

/* Player 0 collects the red notes; only the own ones are on the radar */
void duel_note_init(struct Object *obj)
{
    obj->y = (obj->record->z + 16) << 8;
    if (obj->type == TYPE_NOTE_RED) {
        obj->pieces->palette = PAL_RED;
        gGameMode.notesLeft[0]++;
    } else {
        gGameMode.notesLeft[1]++;
    }
    obj->viewMargin = 4;
    obj->flags |= 0x8000;
    obj->yaw = 0;
    if ((obj->type == TYPE_NOTE_RED && gGameMode.myLinkId == 0) || (obj->type == TYPE_NOTE_BLUE && gGameMode.myLinkId == 1))
        obj->u.note.marker = radar_marker_create(2, obj);
    else
        obj->u.note.marker = NULL;
    obj->u.note.carrier = NULL;
    obj->u.note.centre = NULL;
    obj->u.note.update = duel_note_wait;
}

void duel_note_update(struct Object *obj)
{
    obj->yaw += 0x1000;
    obj->u.note.update(obj);
}

/* The last note of a colour ends the duel */
void duel_note_destroy(struct Object *obj)
{
    s32 done = 0;

    if (obj->type == TYPE_NOTE_RED) {
        gGameMode.notesLeft[0]--;
        if (gGameMode.feReturn == 0 && gGameMode.notesLeft[0] == 0) {
            gGameMode.feReturn = 1;
            done = 1;
        }
    } else {
        gGameMode.notesLeft[1]--;
        if (gGameMode.feReturn == 0 && gGameMode.notesLeft[1] == 0) {
            gGameMode.feReturn = 2;
            done = 1;
        }
    }
    if (done) {
        gRaceState->nextMode = 0;
        race_set_state(5);
    }
    if (obj->u.note.marker)
        obj_destroy(obj->u.note.marker);
}

void duel_note_wait(struct Object *obj)
{
    if (obj->u.note.touched == 1) {
        obj->u.note.update = duel_note_carried;
        snd_play(2, 200, 0x10000);
    }
}

/* Hangs below the plane until that is within 50 units of the centre */
void duel_note_carried(struct Object *obj)
{
    s32 dx, dz;

    obj->x = obj->u.note.carrier->x;
    obj->z = obj->u.note.carrier->z;
    obj->y = obj->u.note.carrier->y - 0x1000;
    dx = (obj->x - obj->u.note.centre->x) >> 8;
    dz = (obj->z - obj->u.note.centre->z) >> 8;
    if (dx * dx + dz * dz < 2500) {
        obj->u.note.update = duel_note_sink;
        hud_note_icon_add(obj->type == TYPE_NOTE_RED);
    }
}

void duel_note_sink(struct Object *obj)
{
    obj->y -= 0x100;
    if (obj->y < obj->u.note.centre->y)
        obj_kill(obj);
}

void duel_centre_init(struct Object *obj)
{
    obj->flags |= 0x40;
    obj->y = voxel_get_height(obj->x >> 8, obj->z >> 8) << 8;
    obj->viewMargin = 4;
    obj->flags |= 0x4000;
    obj->yaw = 0;
    obj->u.marker.obj = radar_marker_create(4, obj);
    obj = obj_create_hud(TYPE_HUD_HEAD, 0, 141, 143);
    obj->pieces->res = gCharIconSprites[gGameMode.racers[0].character];
    obj = obj_create_hud(TYPE_HUD_HEAD, 0, 198, 143);
    obj->pieces->res = gCharIconSprites[gGameMode.racers[1].character];
}

void duel_centre_update(struct Object *obj)
{
}

void duel_centre_destroy(struct Object *obj)
{
    obj_destroy(obj->u.marker.obj);
}

void duel_zone_star_init(struct Object *obj)
{
    obj->y = voxel_get_height(obj->x >> 8, obj->z >> 8) << 8;
    obj->viewMargin = 4;
    obj->flags |= 0x4000;
    obj->yaw = 0;
}

void duel_zone_star_update(struct Object *obj)
{
}

void duel_zone_star_destroy(struct Object *obj)
{
}

/* The hoop that the local player has to take next is red */
void duel_hoop_set_colour(struct Object *obj)
{
    if (obj->u.hoop.state[gGameMode.myLinkId] == 1)
        obj->pieces->palette = PAL_RED;
    else
        obj->pieces->palette = PAL_BLUE;
}

void duel_hoop_init(struct Object *obj)
{
    obj->yaw = (obj->record->yaw + 0x8000) & 0xFFFF;
    obj->y = obj->record->z << 8;
    obj->u.hoop.number = obj->record->id;
    obj->viewMargin = 4;
    obj->flags |= 0x8000;
    obj->u.hoop.player = NULL;
    obj->u.hoop.marker = radar_marker_create(0, obj);
    if (obj->u.hoop.number == 0) {
        obj->u.hoop.state[0] = 1;
        obj->u.hoop.state[1] = 1;
    } else {
        obj->u.hoop.state[0] = 0;
        obj->u.hoop.state[1] = 0;
    }
    duel_hoop_set_colour(obj);
}

void duel_hoop_destroy(struct Object *obj)
{
    if (obj->u.hoop.marker)
        obj_destroy(obj->u.hoop.marker);
}

struct Object *radar_marker_create(s32 frame, struct Object *target)
{
    struct Object *obj = obj_create_hud(TYPE_RADAR_MARKER, 0, 260, 180);

    obj->pieces->frame = frame << 8;
    obj->u.marker.obj = target;
    return obj;
}

void radar_marker_init(struct Object *obj)
{
    sprite_res_set_shared(260);
    obj->pieces->layer = 1;
}

/* Radar of the lower right corner, the own plane in the middle */
void radar_marker_update(struct Object *obj)
{
    struct Object *player = gPlayerObjects[gGameMode.myLinkId];
    s32 dx, dz, dist, angle, hide;

    dx = (obj->u.marker.obj->x - player->x) >> 8;
    dz = (obj->u.marker.obj->z - player->z) >> 8;
    dist = sqrt_abs(dx * dx + dz * dz);
    angle = gAtan2Func(dx, dz);
    angle -= player->yaw;
    angle = (angle >> 8) & 0xFF;
    obj->x = gSinTable256[(u8)(angle + 64)] * dist;
    obj->y = gSinTable256[angle] * dist;
    obj->x >>= 5;
    obj->y >>= 6;
    obj->x += 0x6500;
    obj->y += 0x9C00;
    hide = 0;
    if (obj->y > 0x9C00)
        hide = 1;
    if (dist > 940)
        hide |= 1;
    if (hide)
        obj->flags |= 0x40;
    else
        obj->flags &= ~0x40;
}

void radar_marker_destroy(struct Object *obj)
{
}

void hud_note_icon_init(struct Object *obj)
{
    sprite_res_set_shared(256);
    obj->pieces->layer = 1;
}

void hud_note_icon_update(struct Object *obj)
{
}

void hud_note_icon_destroy(struct Object *obj)
{
}

/* Both rows go by the number of red notes left */
void hud_note_icon_add(s32 red)
{
    struct Object *obj;
    const struct HudPos *pos;
    s32 palette;

    if (red) {
        palette = PAL_RED;
        pos = &gHudNoteIconPos[4 - gGameMode.notesLeft[0]][0];
    } else {
        palette = PAL_BLUE;
        pos = &gHudNoteIconPos[3 - gGameMode.notesLeft[0]][1];
    }
    obj = obj_create_hud(TYPE_HUD_NOTE, 0, pos->x, pos->y);
    obj->pieces->palette = palette;
}

void hud_duel_head_init(struct Object *obj)
{
    obj->pieces->layer = 1;
}

void hud_duel_head_update(struct Object *obj)
{
}

void hud_duel_head_destroy(struct Object *obj)
{
}

/* Who has flown through the last one has won */
void duel_hoop_update(struct Object *obj)
{
    struct Object *next, *o;
    struct PlayerObject *player;
    s32 found;

    if (obj->u.hoop.touched == 1) {
        player = (struct PlayerObject *)obj->u.hoop.player;
        ((struct HoopObject *)obj)->hoop.state[player->player->id] = 2;
        next = NULL;
        for (o = gObjWorldHead, found = 0; o; o = o->next) {
            if (o->type != TYPE_HOOP)
                continue;
            next = o;
            if (next->u.hoop.number != obj->u.hoop.number + 1)
                continue;
            found = 1;
            ((struct HoopObject *)next)->hoop.state[player->player->id] = 1;
            break;
        }
        if (!found) {
            if (gGameMode.feReturn == 0) {
                if (player->player->id == gGameMode.myLinkId)
                    gGameMode.feReturn = 1;
                else
                    gGameMode.feReturn = 2;
                gRaceState->nextMode = 0;
                race_set_state(5);
            }
        } else {
            duel_hoop_set_colour(next);
            duel_hoop_set_colour(obj);
        }
    }
}

#endif
