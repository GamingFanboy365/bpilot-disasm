/* Cameras of the voxel prototype: race, path and flat backgrounds */
#ifdef VERSION_VOXEL
#include "voxel_camera.h"

extern s16 gRaceLevel;
extern s32 (*gAtan2Func)(s32 y, s32 x);
extern s32 gViewX;
extern struct { s32 x, z, height, pitch, yaw; } gView;

extern void stub_080009FC(void);
extern void sin_cos_lerp(s32 angle, s32 *sin, s32 *cos);
extern s32 sqrt_abs(s32 x);
extern s32 level_get_camera_speed(s32 level);
extern void *heap_alloc(s32 size, u8 flags);

void camera_reset(void)
{
    gCamera.target = NULL;
    gCamera.unk98 = 0xFFFF;
}

void camera_update(void)
{
    s32 dz, dx, sin, cos, dist, b;
    s32 angle;

    gCamera.oldPos.x = gCamera.pos.x;
    gCamera.oldPos.y = gCamera.pos.y;
    gCamera.oldPos.z = gCamera.pos.z;
    switch (gCamera.mode) {
    case 2:
        stub_080009FC();
        break;
    case 4:
        camera_update_path();
        break;
    }
    dx = gCamera.pos.x - gCamera.oldPos.x;
    dz = gCamera.pos.z - gCamera.oldPos.z;
    if (dx == 0 && dz == 0) {
        gCamera.moveDist = 0;
    } else {
        angle = camera_angle_to(dx, dz);
        sin_cos_lerp(angle, &sin, &cos);
        dist = sin * dx;
        if (dist < 0)
            dist = -dist;
        b = cos * dz;
        if (b < 0)
            b = -b;
        dist = (dist + b) >> 8;
        gCamera.moveAngle = angle;
        gCamera.moveDist = dist;
    }
    gView.x = gCamera.pos.x;
    gView.height = gCamera.pos.y;
    gView.z = gCamera.pos.z;
    gView.yaw = gCamera.yaw << 8;
    gView.pitch = gCamera.pitch;
}

u16 camera_angle_to(s32 dx, s32 dz)
{
    if ((dx < 0 ? -dx : dx) > 0x4000 || (dz < 0 ? -dz : dz) > 0x4000) {
        dx >>= 4;
        dz >>= 4;
    }
    return gAtan2Func(-dz, dx);
}

void camera_update_path(void)
{
    s32 x, y, z, tx, ty, tz, dx, dy, dz;

    if (gCamera.init == 1) {
        gCamera.node = 0;
        gCamera.nodeFrac = 0;
    } else {
        gCamera.nodeFrac += level_get_camera_speed(gRaceLevel);
        gCamera.node += gCamera.nodeFrac >> 8;
        gCamera.nodeFrac &= 0xFF;
    }
    x = camera_path_eval(0);
    y = camera_path_eval(1);
    z = camera_path_eval(2);
    tx = camera_path_eval(3);
    ty = camera_path_eval(4);
    tz = camera_path_eval(5);
    dx = x - tx;
    dy = y - ty;
    dz = z - tz;
    dx *= dx;
    dz *= dz;
    dx += dz;
    gCamera.pitch = (gAtan2Func(dy, sqrt_abs(dx)) & 0xFFFF) - 0x4000;
    gCamera.pos.x = x;
    gCamera.pos.y = y;
    gCamera.pos.z = z;
    gCamera.yaw = camera_angle_to(tx - x, tz - z);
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
#endif
