/* Cameras of the voxel prototype: race, path and flat backgrounds */
#ifdef VERSION_VOXEL
#include "voxel_camera.h"

extern s16 gRaceLevel;
extern s32 (*gAtan2Func)(s32 y, s32 x);
extern s32 gViewX;
extern struct { s32 x, z, height, pitch, yaw; } gView;

extern void camera_update_follow(void);
extern void sin_cos_lerp(s32 angle, s32 *sin, s32 *cos);
extern s32 sqrt_abs(s32 x);
extern s32 level_get_camera_speed(s32 level);
extern void *heap_alloc(s32 size, u8 flags);

void camera_reset(void)
{
    gCamera.target = NULL;
    gCamera.unk98 = 0xFFFF;
}

u16 camera_angle_to(s32 dx, s32 dz)
{
    if ((dx < 0 ? -dx : dx) > 0x4000 || (dz < 0 ? -dz : dz) > 0x4000) {
        dx >>= 4;
        dz >>= 4;
    }
    return gAtan2Func(-dz, dx);
}

s32 camera_path_eval(u32 component)
{
    s32 n[4];

    n[0] = camera_path_wrap(gCamera.node - 1);
    n[1] = camera_path_wrap(gCamera.node);
    n[2] = camera_path_wrap(gCamera.node + 1);
    n[3] = camera_path_wrap(gCamera.node + 2);
    switch (component) {
    case 0:
        return camera_path_catmull(gCamera.path[n[0]].x, gCamera.path[n[1]].x, gCamera.path[n[2]].x, gCamera.path[n[3]].x, gCamera.nodeFrac);
    case 1:
        return camera_path_catmull(gCamera.path[n[0]].y, gCamera.path[n[1]].y, gCamera.path[n[2]].y, gCamera.path[n[3]].y, gCamera.nodeFrac);
    case 2:
        return camera_path_catmull(gCamera.path[n[0]].z, gCamera.path[n[1]].z, gCamera.path[n[2]].z, gCamera.path[n[3]].z, gCamera.nodeFrac);
    case 3:
        return camera_path_catmull(gCamera.path[n[0]].targetX, gCamera.path[n[1]].targetX, gCamera.path[n[2]].targetX, gCamera.path[n[3]].targetX, gCamera.nodeFrac);
    case 4:
        return camera_path_catmull(gCamera.path[n[0]].targetY, gCamera.path[n[1]].targetY, gCamera.path[n[2]].targetY, gCamera.path[n[3]].targetY, gCamera.nodeFrac);
    case 5:
        return camera_path_catmull(gCamera.path[n[0]].targetZ, gCamera.path[n[1]].targetZ, gCamera.path[n[2]].targetZ, gCamera.path[n[3]].targetZ, gCamera.nodeFrac);
    }
    return 0;
}

void camera_set_pos(s32 x, s32 y, s32 z)
{
    gCamera.pos.x = x;
    gCamera.pos.y = y;
    gCamera.pos.z = z;
}

s32 camera_path_wrap(s32 node)
{
    while (node < 0)
        node += gCamera.pathCount;
    while (node >= gCamera.pathCount)
        node -= gCamera.pathCount;
    return node;
}

/* Catmull-Rom spline between p1 and p2, 8 bits after the point */
s32 camera_path_catmull(s32 p0, s32 p1, s32 p2, s32 p3, s32 t)
{
    s32 a, b, c, d;

    a = (-p0 + p1 * 3 - p2 * 3 + p3) * (t * t * t >> 16);
    b = (p0 * 2 - p1 * 5 + p2 * 4 - p3) * (t * t >> 8);
    c = (-p0 + p2) * t;
    d = p1 << 9;
    return (a + b + c + d) >> 1;
}

void camera_set_xy(s32 x, s32 y)
{
    gCamera.centreX = x;
    gCamera.centreY = y;
}

void camera_set_target(struct Object *obj)
{
    gCamera.target = obj;
}

void camera2d_start(s32 mode)
{
    gCamera.mode = mode;
    camera_set_init_flag(1);
    camera2d_update();
    camera_set_init_flag(2);
}

void camera_start(s32 mode)
{
    gCamera.mode = mode;
    camera_set_init_flag(1);
    camera_update();
    camera_set_init_flag(2);
}

/* Nothing blocks the camera */
s32 camera2d_push_out_stub(s32 x, s32 y, s32 *dx, s32 *dy)
{
    *dx = 0;
    *dy = 0;
    return 0;
}

void camera_path_build(void)
{
    struct CoursePoint3 *p, *a, *b;
    struct CameraNode *path, *node;
    s32 count = gCoursePoints->count3;
    s32 i, last;

    gCamera.pathCount = count >> 1;
    path = gCamera.path = heap_alloc(gCamera.pathCount * sizeof(struct CameraNode), 8);
    p = gCoursePoints->points3;
    last = -1;
    for (i = 0; i < count; i++) {
        if (p->last == 0)
            last = i;
        p++;
    }
    p = &gCoursePoints->points3[last];
    node = path;
    do {
        a = course_point3_get(p->next);
        b = course_point3_get(p->other);
        if (a->next != -1) {
            b = a;
            a = course_point3_get(p->other);
        }
        node->x = p->x;
        node->z = p->z;
        node->y = p->y;
        node->targetX = a->x;
        node->targetZ = a->z;
        node->targetY = a->y;
        node++;
        p = b;
    } while (p->last);
}

struct CoursePoint3 *course_point3_get(s32 idx)
{
    return &gCoursePoints->points3[idx];
}

void camera_set_mode2(s32 mode)
{
    gCamera.follow = mode;
}

void camera_set_init_flag(s32 init)
{
    gCamera.init = init;
}

/* Moves the wanted offsets by the largest correction that the corners of the screen ask for */
void camera2d_push_out(s32 x, s32 y, s32 *offX, s32 *offY)
{
    s32 dx0, dy0, dx1, dy1, dx2, dy2, dx3, dy3;
    s32 hits, moveX, moveY;

    gCamera.blocked[0] = 0;
    gCamera.blocked[1] = 0;
    gCamera.blocked[2] = 0;
    gCamera.blocked[3] = 0;
    hits = 0;
    dx0 = *offX;
    dy0 = *offY;
    if (camera2d_push_out_stub(x, y, &dx0, &dy0)) {
        gCamera.blocked[0] = 1;
        hits++;
    }
    dx1 = *offX + 0xF000;
    dy1 = *offY;
    if (camera2d_push_out_stub(x + 0xF000, y, &dx1, &dy1)) {
        gCamera.blocked[1] = 1;
        hits++;
    }
    dx2 = *offX;
    dy2 = *offY + 0xA000;
    if (camera2d_push_out_stub(x, y + 0xA000, &dx2, &dy2)) {
        gCamera.blocked[2] = 1;
        hits++;
    }
    dx3 = *offX + 0xF000;
    dy3 = *offY + 0xA000;
    if (camera2d_push_out_stub(x + 0xF000, y + 0xA000, &dx3, &dy3)) {
        gCamera.blocked[3] = 1;
        hits++;
    }
    if (hits != 0) {
        moveX = 0;
        moveY = 0;
        if (dx0 >= 0 && dx1 >= 0 && dx2 >= 0 && dx3 >= 0) {
            if (dx0 > moveX)
                moveX = dx0;
            if (dx1 > moveX)
                moveX = dx1;
            if (dx2 > moveX)
                moveX = dx2;
            if (dx3 > moveX)
                moveX = dx3;
        } else if (dx0 <= 0 && dx1 <= 0 && dx2 <= 0 && dx3 <= 0) {
            if (dx0 < moveX)
                moveX = dx0;
            if (dx1 < moveX)
                moveX = dx1;
            if (dx2 < moveX)
                moveX = dx2;
            if (dx3 < moveX)
                moveX = dx3;
        }
        if (dy0 >= 0 && dy1 >= 0 && dy2 >= 0 && dy3 >= 0) {
            if (dy0 > moveY)
                moveY = dy0;
            if (dy1 > moveY)
                moveY = dy1;
            if (dy2 > moveY)
                moveY = dy2;
            if (dy3 > moveY)
                moveY = dy3;
        } else if (dy0 <= 0 && dy1 <= 0 && dy2 <= 0 && dy3 <= 0) {
            if (dy0 < moveY)
                moveY = dy0;
            if (dy1 < moveY)
                moveY = dy1;
            if (dy2 < moveY)
                moveY = dy2;
            if (dy3 < moveY)
                moveY = dy3;
        }
        *offX += moveX;
        *offY += moveY;
    }
}
#endif
