/* Things to collect: Cheato's pages, honeycombs, jiggies */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_track.h"

extern struct RaceMode gGameMode;
extern u8 gLinkActive;
extern const s32 gCheatoPageBob[14];

extern s32 unlock_flag_test(s32 flag);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern void obj_colliders_enable(struct Object *obj);

void cheato_page_fly(struct Object *obj);
void cheato_page_taken(struct Object *obj);
void jiggy_wait(struct Object *obj);
void jiggy_taken(struct Object *obj);

/* The pages of each mode need a flag of their own; none over the link cable */
void cheato_page_init(struct Object *obj)
{
    s32 open;

    obj->viewMargin = 5;
    obj->flags |= 0x4000;
    obj->u.page.floor = obj->y = track_floor_height(obj->x, obj->z);
    if (obj->record->flags & 0x200)
        obj->flags |= 1;
    obj->u.page.update = cheato_page_fly;
    if (!gLinkActive) {
        switch (gGameMode.mode) {
        case 1:
            open = unlock_flag_test(0x9A);
            break;
        case 4:
            open = unlock_flag_test(0x9B);
            break;
        case 8:
            open = unlock_flag_test(0x9C);
            break;
        default:
            open = 1;
            break;
        }
        if (open)
            return;
    }
    obj_kill(obj);
}

void cheato_page_update(struct Object *obj)
{
    if (obj->u.page.touched == 1) {
        obj->flags |= 0x40;
        obj->u.page.timer = 20;
        obj->u.page.update = cheato_page_taken;
    }
    obj->u.page.touched = 0;
    obj->u.page.update(obj);
}

void cheato_page_destroy(struct Object *obj)
{
}

void cheato_page_fly(struct Object *obj)
{
    piece_anim_loop(obj->pieces, 0xE0);
    obj->y = obj->u.page.floor + (gCheatoPageBob[obj->pieces->frame >> 8] << 8);
}

void cheato_page_taken(struct Object *obj)
{
    if (obj->u.page.timer == 0)
        obj_kill(obj);
    else
        obj->u.page.timer--;
}

void honeycomb_init(struct Object *obj)
{
    obj->y = (obj->record->z + 16) << 8;
    obj->viewMargin = 5;
    obj->flags |= 0x8000;
    obj->yaw = 0;
    obj->u.honeycomb.timer = 0;
    obj->u.honeycomb.there = 1;
}

/* Comes back a second after it was taken */
void honeycomb_update(struct Object *obj)
{
    if (obj->u.honeycomb.touched == 1) {
        obj->u.honeycomb.there = 0;
        obj->u.honeycomb.timer = 60;
        obj->flags |= 0x40;
    }
    obj->u.honeycomb.touched = 0;
    if (obj->u.honeycomb.there) {
        obj->yaw += 0x1000;
    } else if (obj->u.honeycomb.timer == 0) {
        obj_colliders_enable(obj);
        obj->flags &= ~0x40;
        obj->u.honeycomb.there = 1;
    } else {
        obj->u.honeycomb.timer--;
    }
}

void honeycomb_destroy(struct Object *obj)
{
}

void jiggy_init(struct Object *obj)
{
    obj->y = (obj->record->z + 16) << 8;
    obj->viewMargin = 4;
    obj->flags |= 0x8000;
    obj->yaw = 0;
    obj->u.note.update = jiggy_wait;
}

void jiggy_update(struct Object *obj)
{
    obj->yaw += 0x1000;
    obj->u.note.update(obj);
}

void jiggy_destroy(struct Object *obj)
{
}

void jiggy_wait(struct Object *obj)
{
    if (obj->u.note.touched == 1) {
        obj->u.note.update = jiggy_taken;
        snd_play(1, 200, 0x10000);
    }
}

void jiggy_taken(struct Object *obj)
{
    obj_kill(obj);
}

/* Class 0 */
void dummy_obj_init(struct Object *obj)
{
}

void dummy_obj_update(struct Object *obj)
{
}

void dummy_obj_destroy(struct Object *obj)
{
}

#endif
