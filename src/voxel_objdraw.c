/* Drawing the objects of a race */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_util.h"
#include "voxel_camera.h"
#include "voxel_object.h"
#include "voxel_race.h"

extern struct Object *(*gObjSortFunc)(s32 *frustum, struct Object *list);
extern s32 (*gAtan2Func)(s32 y, s32 x);
extern struct { s32 x, z, height, pitch, yaw; } gView;

extern void voxel_calc_frustum(s32 *frustum);
extern void obj_transform_to_view(void);
extern void piece_list_free_sprites(struct Piece *list);

/* Piece.flags */
#define FLIP_X 1
#define FLIP_Y 2

/* Object.flags: how the sprite follows the angle it is seen from */
#define OBJ_VIEW 0x1E000
#define OBJ_VIEW_MIRROR 0x2000  /* 9 frames, the rest mirrored */
#define OBJ_VIEW_NONE 0x4000    /* the pieces keep their own frame */
#define OBJ_VIEW_16 0x8000      /* 16 frames */
#define OBJ_VIEW_PLANE 0x10000  /* animation by angle, frame by bank, two pieces */
#define OBJ_OWN_LAYER 0x20000

/* Sorts out what is seen, projects it and draws it with the frame for the angle */
void obj_draw_world(void)
{
    s32 frustum[20];
    s32 x, y;
    s32 depth;
    u32 flip;
    s32 layer2;
    struct Object *obj, *out;
    struct Piece *p;
    struct Player *player;
    s32 frame, anim, layer1;
    s32 scale;
    s32 size;
    s32 angle;
    s32 dx, dz;

    voxel_calc_frustum(frustum);
    if (gCamera.target && !obj_draw_list_remove(&gObjDrawList, gCamera.target))
        obj_draw_list_remove(&gObjHiddenList, gCamera.target);
    obj = gObjDrawList;
    gObjDrawList = NULL;
    out = gObjSortFunc(frustum, obj);
    gObjHiddenList = gObjSortFunc(frustum, gObjHiddenList);
    if (gCamera.target) {
        struct Object *target = gCamera.target;

        target->drawNext = gObjDrawList;
        gObjDrawList = target;
    }
    obj = out;
    if (obj) {
        while (1) {
            piece_list_free_sprites(obj->pieces);
            if (!obj->drawNext)
                break;
            obj = obj->drawNext;
        }
        obj->drawNext = gObjHiddenList;
        gObjHiddenList = out;
    }
    obj_transform_to_view();
    for (obj = gObjDrawList; obj; obj = obj->drawNext) {
        depth = -obj->viewZ;
        scale = div(depth >> 4, 0x100000);
        x = (obj->viewX * scale >> 8) * 210 >> 16;
        y = obj->viewY * scale >> 18;
        x += 120;
        y = 80 - y;
        if (y < -20 || y > 180 || (size = scale * 12800 >> 16) > 0x200) {
            piece_list_free_sprites(obj->pieces);
            continue;
        }
        layer1 = 0;
        layer2 = 0;
        switch (obj->flags & OBJ_VIEW) {
        case OBJ_VIEW_NONE:
            frame = 0;
            anim = 0;
            flip = 0;
            break;
        case OBJ_VIEW_16:
            angle = (gAtan2Func(gView.x - obj->x >> 8, gView.z - obj->z >> 8) & 0xFFFF) >> 8;
            frame = angle + 0xC0;
            frame -= obj->yaw >> 8;
            frame = (frame + 8) / 16 & 15;
            anim = 0;
            flip = 0;
            break;
        case OBJ_VIEW_MIRROR:
            angle = (gAtan2Func(gView.x - obj->x >> 8, gView.z - obj->z >> 8) & 0xFFFF) >> 8;
            frame = angle + 0xC0;
            frame -= obj->yaw >> 8;
            frame = (frame + 8) / 16 & 15;
            if (frame > 8) {
                frame = 16 - frame;
                obj->flags |= 1;
            } else {
                obj->flags &= ~1;
            }
            anim = 0;
            flip = 0;
            break;
        case OBJ_VIEW_PLANE:
            player = obj->u.player;
            angle = (player->bank >> 8) + 0x40;
            angle &= 0xFF;
            frame = angle >> 3;
            frame = 16 - frame;
            dx = obj->x - gView.x >> 8;
            dz = obj->z - gView.z >> 8;
            anim = gAtan2Func(dz, dx);
            anim &= 0xFFFF;
            anim += obj->yaw;
            anim += 0x400;
            anim &= 0xFFFF;
            anim >>= 11;
            flip = 0;
            flip |= FLIP_X;
            if (anim > 16) {
                anim = 32 - anim;
                flip = 0;
                frame = 16 - frame;
            }
            if (frame > 16) {
                flip |= FLIP_Y;
                frame = 16 - frame;
                flip ^= FLIP_X;
                if (frame < 0) {
                    frame += 16;
                    flip ^= FLIP_X;
                }
            } else if (frame < 0) {
                flip |= FLIP_Y;
                frame = -frame;
            }
            if (anim >= 0 && anim <= 16) {
                if (frame == 0)
                    frame = 1;
                else if (frame == 16)
                    frame = 15;
            }
            if ((anim == 15 || anim == 16) && frame == 8) {
                if (player->pitch < 0x2800) {
                    anim = 17;
                    frame = 0;
                } else if (player->pitch < 0x3800) {
                    anim = 17;
                    frame = 1;
                } else if (player->pitch >= 0x4800) {
                    if (player->pitch < 0x5800) {
                        anim = 18;
                        frame = 1;
                    } else {
                        anim = 18;
                        frame = 0;
                    }
                }
            }
            if (anim == 17) {
                layer1 = 1;
                layer2 = 0;
            } else if (anim == 18 || anim == 16) {
                layer1 = 0;
                layer2 = 1;
            } else if (anim <= 8) {
                if (frame > 7) {
                    layer1 = 1;
                    layer2 = 0;
                } else {
                    layer1 = 0;
                    layer2 = 1;
                }
            } else {
                if (frame > 7) {
                    layer1 = 1;
                    layer2 = 0;
                } else {
                    layer1 = 0;
                    layer2 = 1;
                }
            }
            break;
        default:
            frame = 0;
            anim = 0;
            flip = 0;
            break;
        }
        if (obj->flags & OBJ_VIEW_PLANE) {
            p = obj->pieces;
            if (p) {
                p->scaleX = size;
                p->scaleY = size;
                p->frame = frame << 8;
                p->anim = anim;
                p->flags = flip;
                p->layer = (depth >> 8) + layer1;
                piece_draw(p, x, y, obj->flags & OBJ_PRIORITY);
                p = p->next;
                if (p) {
                    p->scaleX = size;
                    p->scaleY = size;
                    p->frame = frame << 8;
                    p->anim = anim;
                    p->flags = flip;
                    p->layer = (depth >> 8) + layer2;
                    piece_draw(p, x, y, obj->flags & OBJ_PRIORITY);
                }
            }
            {
                struct Object *plane = obj;

                if (plane->u.player->feathers) {
                    struct Piece *feathers = plane->u.player->feathers->pieces;

                    if (feathers->frame < 0x700 || feathers->frame > 0xD00)
                        feathers->layer = (depth >> 8) + 2;
                    else
                        feathers->layer = (depth >> 8) - 1;
                }
                if (plane->u.player->eggShield) {
                    struct Piece *shield = plane->u.player->eggShield->pieces;

                    shield->layer = (depth >> 8) - 1;
                }
            }
        } else {
            for (p = obj->pieces; p; p = p->next) {
                p->scaleX = size;
                p->scaleY = size;
                if (!(obj->flags & OBJ_OWN_LAYER))
                    p->layer = depth >> 8;
                if (!(obj->flags & OBJ_VIEW_NONE)) {
                    p->frame = frame << 8;
                    p->anim = anim;
                    p->flags = flip;
                }
                piece_draw(p, x, y, obj->flags & OBJ_PRIORITY);
            }
        }
    }
}

#endif
