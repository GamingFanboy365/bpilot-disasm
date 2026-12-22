/* Cameras of the voxel prototype: race, path and flat backgrounds */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_camera.h"
#include "voxel_track.h"

#define KEY_A 1
#define KEY_UP 0x40
#define KEY_DOWN 0x80

extern s16 gRaceLevel;
extern struct VoxelBgSystem *gBgSystem;
extern struct RaceMode gGameMode;
extern u8 gLinkActive;
extern void player_get_keys(s32 input, s32 *count, u16 **held, u16 **pressed);
extern void camera_set_pos(s32 x, s32 y, s32 z);
extern void camera_set_target(struct Object *obj);
extern void camera_set_mode2(s32 mode);
extern void camera_start(s32 mode);
extern s32 (*gAtan2Func)(s32 y, s32 x);
extern s32 gViewX;
extern struct { s32 x, z, height, pitch, yaw; } gView;

extern void camera_update_follow(void);
extern void sin_cos_lerp(s32 angle, s32 *sin, s32 *cos);
extern s32 sqrt_abs(s32 x);
extern s32 angle_turn_dir(s32 from, s32 to);
extern s32 level_get_camera_speed(s32 level);
extern void *heap_alloc(s32 size, u8 flags);

void camera_reset(void)
{
    gCamera.target = NULL;
    gCamera.spot = -1;
}

u16 camera_angle_to(s32 dx, s32 dz)
{
    if ((dx < 0 ? -dx : dx) > 0x4000 || (dz < 0 ? -dz : dz) > 0x4000) {
        dx >>= 4;
        dz >>= 4;
    }
    return gAtan2Func(-dz, dx);
}

static inline s32 sq(s32 x)
{
    return x * x;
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
        camera_update_follow();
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
        dist += b;
        dist >>= 8;
        gCamera.moveAngle = angle;
        gCamera.moveDist = dist;
    }
    gView.x = gCamera.pos.x;
    gView.height = gCamera.pos.y;
    gView.z = gCamera.pos.z;
    gView.yaw = gCamera.yaw << 8;
    gView.pitch = gCamera.pitch;
}

void camera_update_path(void)
{
    s32 pitch;
    s32 x, y, z, tx, ty, tz, dx, dy, dz, dist;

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
    dist = sq(dx);
    dist += sq(dz);
    dist = sqrt_abs(dist);
    pitch = gAtan2Func(dy, dist);
    pitch &= 0xFFFF;
    pitch -= 0x4000;
    gCamera.pitch = pitch;
    gCamera.pos.x = x;
    gCamera.pos.y = y;
    gCamera.pos.z = z;
    tx -= x;
    tz -= z;
    gCamera.yaw = camera_angle_to(tx, tz);
}

void camera_update_follow(void)
{
    struct Vec3 line[2];
    struct Vec3 out;
    struct BspPoly *poly;
    struct Object *obj;
    struct Player *player;
    s32 x, z, wantX, wantZ;
    u16 angle;

    obj = gCamera.target;
    switch (obj->type) {
    case 2:
        player = obj->u.player;
        gCamera.targetYaw = player->yaw;
        gCamera.targetPos.x = obj->x;
        gCamera.targetPos.z = obj->z;
        gCamera.targetPos.y = obj->y + 0xA00;
        gCamera.targetSpeed = player->speed;
        break;
    case 10:
        gCamera.targetYaw = obj->yaw;
        gCamera.targetPos.x = obj->x;
        gCamera.targetPos.z = obj->z;
        gCamera.targetPos.y = obj->y + 0xA00;
        gCamera.targetSpeed = obj->u.guided.speed;
        break;
    }
    switch (gCamera.follow) {
    case CAM_BEHIND: {
        s32 wantSpeed, dx, dz, dist, back, yaw, want, dir, diff, step;
        s32 sin, cos, sin2, cos2, sin3, cos3;

        x = gCamera.targetPos.x;
        z = gCamera.targetPos.z;
        back = gCamera.targetYaw + 0x8000;
        back -= gCamera.yawOffset;
        sin_cos_lerp((u16)back, &sin, &cos);
        wantX = x + (sin * 0x2D00 >> 8);
        wantZ = z - (cos * 0x2D00 >> 8);
        if (gCamera.init == 1) {
            gCamera.pos.x = wantX;
            gCamera.pos.y = gCamera.targetPos.y;
            gCamera.pos.z = wantZ;
            gCamera.oldPos.x = gCamera.targetPos.x;
            gCamera.oldPos.y = gCamera.targetPos.y;
            gCamera.oldPos.z = gCamera.targetPos.z;
            gCamera.yaw = (gCamera.targetYaw + gCamera.yawOffset) & 0xFFFF;
        }
        {
            s32 dx = x - gCamera.pos.x;
            s32 dz = z - gCamera.pos.z;

            dx = sqrt_abs(sq(dx) + sq(dz));
            dx -= 0x2D00;
            wantSpeed = dx * 64;
            wantSpeed >>= 8;
        }
        if (gCamera.speed < wantSpeed) {
            gCamera.speed += 30;
            if (gCamera.speed > wantSpeed)
                gCamera.speed = wantSpeed;
        } else {
            gCamera.speed -= 30;
            if (gCamera.speed < wantSpeed)
                gCamera.speed = wantSpeed;
        }
        sin_cos_lerp((u16)gCamera.targetYaw, &sin2, &cos2);
        gCamera.pos.x += sin2 * gCamera.speed >> 8;
        gCamera.pos.z -= cos2 * gCamera.speed >> 8;
        dx = wantX - gCamera.pos.x;
        dz = wantZ - gCamera.pos.z;
        angle = camera_angle_to(dx, dz);
        dist = sqrt_abs(sq(dx) + sq(dz)) * 128 >> 8;
        sin_cos_lerp(angle, &sin3, &cos3);
        gCamera.pos.x += sin3 * dist >> 8;
        gCamera.pos.z -= cos3 * dist >> 8;
        gCamera.pos.y += (gCamera.targetPos.y - gCamera.pos.y) * 32 >> 8;
        gCamera.pitch = 0;
        yaw = gCamera.yaw;
        want = (gCamera.targetYaw + gCamera.yawOffset) & 0xFFFF;
        dir = angle_turn_dir(yaw & 0xFFFF, want & 0xFFFF);
        diff = (want - yaw) & 0xFFFF;
        if (diff > 0x7FFF)
            diff = -diff & 0xFFFF;
        step = diff * 56 >> 8;
        if (step < 0)
            step = -step;
        if (step < 24)
            step = 24;
        if (dir < 0)
            yaw -= step;
        else if (dir > 0)
            yaw += step;
        yaw &= 0xFFFF;
        if (angle_turn_dir(yaw & 0xFFFF, want & 0xFFFF) != dir)
            yaw = want;
        gCamera.yaw = yaw;
        break;
    }
    case CAM_INSIDE:
        gCamera.pos.x = gCamera.targetPos.x;
        gCamera.pos.y = gCamera.targetPos.y;
        gCamera.pos.z = gCamera.targetPos.z;
        gCamera.yaw = gCamera.targetYaw;
        break;
    case CAM_LOOK_AT: {
        s32 yaw = gCamera.yaw;
        s32 x, y, z, dx, dy, dz, dist, want, dir, diff, step;

        x = gCamera.targetPos.x;
        y = gCamera.targetPos.y;
        z = gCamera.targetPos.z;
        dx = x - gCamera.pos.x;
        dy = y - gCamera.pos.y;
        dz = z - gCamera.pos.z;
        want = camera_angle_to(dx, dz);
        if (gCamera.init == 1) {
            gCamera.yaw = want;
            yaw = want;
        }
        dir = angle_turn_dir(yaw & 0xFFFF, want & 0xFFFF);
        diff = (want - yaw) & 0xFFFF;
        if (diff > 0x7FFF)
            diff = -diff & 0xFFFF;
        step = diff * 56 >> 8;
        if (step < 0)
            step = -step;
        if (step < 24)
            step = 24;
        if (dir < 0)
            yaw -= step;
        else if (dir > 0)
            yaw += step;
        yaw &= 0xFFFF;
        if (angle_turn_dir(yaw & 0xFFFF, want & 0xFFFF) != dir)
            yaw = want;
        gCamera.yaw = yaw;
        dist = sq(dx) + sq(dz);
        dist = sqrt_abs(dist);
        gCamera.pitch = (gAtan2Func(-dy, dist) & 0xFFFF) - 0x4000;
        break;
    }
    }
    switch (gCamera.follow) {
    case CAM_LOOK_AT:
        break;
    case CAM_BEHIND:
    case CAM_INSIDE:
        line[0].x = gCamera.oldPos.x;
        line[0].y = gCamera.oldPos.z;
        line[0].z = gCamera.oldPos.y;
        line[1].x = gCamera.pos.x;
        line[1].y = gCamera.pos.z;
        line[1].z = gCamera.pos.y;
        track_collide_slide(line, &poly, &out);
        if (poly) {
            gCamera.pos.x = out.x;
            gCamera.pos.z = out.y;
            gCamera.pos.y = out.z;
        }
        break;
    }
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
/* The size of a speed must be between low and high */
#define CLAMP_SPEED(speed, low, high) \
    if (speed >= 0) { \
        if (speed < low) \
            speed = low; \
        if (speed > high) \
            speed = high; \
    } else { \
        if (speed > -low) \
            speed = -low; \
        if (speed < -high) \
            speed = -high; \
    }

#define ACCELERATE(speed, wanted, up, down) \
    if (wanted >= 0) { \
        speed += up; \
        if (speed > wanted) \
            speed = wanted; \
    } else { \
        speed -= down; \
        if (speed < wanted) \
            speed = wanted; \
    }

#define STOP_AT_EDGES() \
    if (gCamera.speedX >= 0) { \
        if ((gCamera.viewX >> 8) + 240 > gBgSystem->width) \
            gCamera.speedX = 0; \
    } else { \
        if (gCamera.viewX < 0) \
            gCamera.speedX = 0; \
    } \
    if (gCamera.speedY >= 0) { \
        if ((gCamera.viewY >> 8) + 160 > gBgSystem->height) \
            gCamera.speedY = 0; \
    } else { \
        if (gCamera.viewY < 0) \
            gCamera.speedY = 0; \
    }

void camera2d_update(void)
{
    s32 wantX, wantY;
    s32 x, y, halfHeight, i;
    u32 mode;

    gCamera.oldViewX = gCamera.viewX;
    gCamera.oldViewY = gCamera.viewY;
    switch (gCamera.mode) {
    case 2:
    case 3:
        if (gCamera.follow != 5 && gCamera.follow != 7) {
            gCamera.centreX = gCamera.target->x;
            gCamera.centreY = gCamera.target->y;
        }
        break;
    }
    mode = gCamera.mode;
    halfHeight = 80;
    if (mode == 3)
        halfHeight = 98;
    x = gCamera.centreX >> 8;
    y = gCamera.centreY >> 8;
    switch (gCamera.mode) {
    case 1:
    case 2:
    case 3: {
        s32 dx, dy, speedX, speedY;
        s32 rate = 0x20;
        s32 accel = 0x40;
        s32 maxX = 0x580;
        s32 maxY = 0x600;
        s32 offX, offY, leftX, leftY;

        if (gCamera.follow == 7)
            halfHeight = 80;
        offX = gCamera.offsetX;
        offY = gCamera.offsetY;
        x -= 120;
        x += offX;
        wantX = x << 8;
        wantY = (y - halfHeight + offY) << 8;
        if ((wantX >> 8) + 240 >= gBgSystem->width)
            wantX = (gBgSystem->width - 240) << 8;
        if ((wantY >> 8) + 160 >= gBgSystem->height)
            wantY = (gBgSystem->height - 160) << 8;
        if (wantX < 0)
            wantX = 0;
        if (wantY < 0)
            wantY = 0;
        if (gCamera.init == 1) {
            gCamera.viewX = wantX;
            gCamera.viewY = wantY;
            gCamera.oldViewX = wantX;
            gCamera.oldViewY = wantY;
            gCamera.speedX = 0;
            gCamera.speedY = 0;
        } else {
            camera2d_push_out(gCamera.wantedX, gCamera.wantedY, &wantX, &wantY);
        }
        gCamera.wantedX = wantX;
        gCamera.wantedY = wantY;
        dx = (wantX - gCamera.viewX) >> 8;
        dy = (wantY - gCamera.viewY) >> 8;
        speedX = dx * rate;
        speedY = dy * rate;
        CLAMP_SPEED(speedX, 20, maxX);
        CLAMP_SPEED(speedY, 20, maxY);
        ACCELERATE(gCamera.speedX, speedX, 0x40, accel);
        ACCELERATE(gCamera.speedY, speedY, 0x40, accel);
        STOP_AT_EDGES();
        if (gCamera.follow == 6) {
            gCamera.speedX = 0;
            gCamera.speedY = 0;
        } else if (gCamera.init == 2) {
            gCamera.viewX += gCamera.speedX;
            gCamera.viewY += gCamera.speedY;
            leftX = (wantX - gCamera.viewX) ^ dx;
            leftY = ((wantY - gCamera.viewY) >> 8) ^ dy;
            if (leftX < 0)
                gCamera.viewX = wantX;
            if (leftY < 0)
                gCamera.viewY = wantY;
        } else {
            gCamera.viewX = wantX;
            gCamera.viewY = wantY;
        }
        break;
    }
    case 5: {
        s32 dx, dy, speedX, speedY, leftX, leftY;
        s32 toX, toY;
        s32 stopped = 0;

        toX = (x - 120) << 8;
        toY = (y - halfHeight) << 8;
        if (gCamera.init == 1) {
            gCamera.viewX = toX;
            gCamera.viewY = toY;
            gCamera.speedX = stopped;
            gCamera.speedY = stopped;
        }
        dx = (toX - gCamera.viewX) >> 8;
        dy = (toY - gCamera.viewY) >> 8;
        speedX = dx * 16;
        speedY = dy * 16;
        CLAMP_SPEED(speedX, 16, 0x400);
        CLAMP_SPEED(speedY, 16, 0x400);
        ACCELERATE(gCamera.speedX, speedX, 16, 16);
        ACCELERATE(gCamera.speedY, speedY, 16, 16);
        STOP_AT_EDGES();
        gCamera.viewX += gCamera.speedX;
        gCamera.viewY += gCamera.speedY;
        leftX = (toX - gCamera.viewX) ^ dx;
        leftY = ((toY - gCamera.viewY) >> 8) ^ dy;
        if (leftX < 0)
            gCamera.viewX = toX;
        if (leftY < 0)
            gCamera.viewY = toY;
        break;
    }
    }
    if ((gCamera.viewX >> 8) + 240 >= gBgSystem->width)
        gCamera.viewX = (gBgSystem->width - 240) << 8;
    if ((gCamera.viewY >> 8) + 160 >= gBgSystem->height)
        gCamera.viewY = (gBgSystem->height - 160) << 8;
    if (gCamera.viewX < 0)
        gCamera.viewX = 0;
    if (gCamera.viewY < 0)
        gCamera.viewY = 0;
    for (i = 0; i < 4; i++) {
        struct VoxelBgLayer *layer = &gBgSystem->layers[i];

        if (!(layer->flags & BGL_NONE)) {
            layer->scrollX = gCamera.viewX * layer->scrollRate >> 16;
            layer->scrollY = gCamera.viewY * layer->scrollRate >> 16;
            layer->scrollX += layer->offsetX + (layer->moveX >> 8);
            layer->scrollY += layer->offsetY + (layer->moveY >> 8);
            if (gCamera.init == 1) {
                layer->shownX = layer->scrollX + 0x100;
                layer->shownY = layer->scrollY;
                layer->flags |= BGL_REDRAW;
            }
        }
    }
    if (gBgSystem->mainLayer == -1) {
        gBgSystem->screenX = 0;
        gBgSystem->screenY = 0;
    } else {
        gBgSystem->screenX = gBgSystem->layers[gBgSystem->mainLayer].scrollX;
        gBgSystem->screenY = gBgSystem->layers[gBgSystem->mainLayer].scrollY;
    }
}

#endif
