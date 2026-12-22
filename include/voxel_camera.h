#ifndef VOXEL_CAMERA_H
#define VOXEL_CAMERA_H

#include "types.h"

struct VoxelBgLayer {
    s32 baseTile;               /* first tile of the layer in its character block */
    u16 *map;                   /* width and height in blocks, then the block numbers */
    u16 *blocks;                /* 4 x 4 tiles each */
    s32 blockX;
    s32 blockY;
    s32 tileX;
    s32 tileY;
    s32 mapX;
    s32 mapY;
    s32 row;
    u16 charBlock;
    u16 flags;
    u8 size;
    u8 priority;
    u8 screenBlock;
    u16 scrollRate;             /* 0x100: moves with the camera */
    s32 offsetX;
    s32 offsetY;
    s32 moveX;                  /* 24.8 */
    s32 moveY;
    s32 scrollX;
    s32 scrollY;
    s32 shownX;
    s32 shownY;
};

struct VoxelBgSystem {
    void *unk0;
    s8 mode;
    u16 page;
    u16 palette;
    s32 width;                  /* pixels */
    s32 height;
    s8 mainLayer;               /* -1: none */
    struct VoxelBgLayer layers[4];
    s32 screenX;                 /* scroll of the main layer */
    s32 screenY;
};

/* flags of a layer */
#define BGL_REDRAW 0x20
#define BGL_TEXT 0x100           /* no data */
#define BGL_NONE 0x200

struct CameraNode {
    s16 x, y, z;
    s16 targetX, targetY, targetZ;
};

/* A camera of the course, for a plane between these angles within the radius */
struct CameraSpot {
    s16 x;
    s16 z;
    s16 height;
    s16 radius;
    s16 angleFrom;
    s16 angleTo;                /* the same: any angle */
};

struct CameraPos {
    s32 x, y, z;
};

struct Object;

struct Camera {
    u32 mode;
    u32 follow;                 /* CAM_ */
    s32 init;                   /* 1: jump to the target, 2: move there */
    struct Object *target;
    s32 viewX;                  /* of the flat backgrounds */
    s32 viewY;
    s32 oldViewX;
    s32 oldViewY;
    s32 speedX;
    s32 speedY;
    s32 centreX;
    s32 centreY;
    s32 wantedX;
    s32 wantedY;
    s32 offsetX;
    s32 offsetY;
    u8 blocked[4];              /* corners of the screen */
    struct CameraPos pos;
    struct CameraPos targetPos;
    u32 targetYaw;
    s32 targetSpeed;
    s32 pitch;
    s32 yaw;
    s32 speed;
    s32 yawOffset;
    struct CameraPos oldPos;
    s32 moveAngle;
    s32 moveDist;
    s16 pathCount;
    struct CameraNode *path;
    s32 node;
    s32 nodeFrac;
    s16 spot;                   /* the one in use, -1 none */
    s16 spotCount;              /* cameras of the course */
    struct CameraSpot *spots;
};

#define CAM_BEHIND 1
#define CAM_INSIDE 2
#define CAM_LOOK_AT 3

/* Records of a course; they stand at odd addresses */
struct CoursePoint1 {           /* 14 bytes */
    u16 type;
    u16 x;
    u16 z;
    s16 id;
    s16 sub;
    u16 kind;
    u16 height;                 /* bits 0-9 height, 10-15 kind of height */
} __attribute__((packed));

struct CoursePoint2 {           /* 12 bytes */
    u16 type;
    u16 x;
    u16 z;
    s16 id;
    u16 next1;
    u16 next2;
} __attribute__((packed));

struct CoursePoint3 {           /* a node of a camera path */
    u16 type;
    u16 x;
    u16 z;
    u16 last;                   /* 0 in the last node */
    u16 y;
    s16 next;                   /* -1 in a target */
    s16 other;
} __attribute__((packed));

struct CoursePoints {
    void *data;
    struct CoursePoint1 *points1;
    struct CoursePoint2 *points2;
    struct CoursePoint3 *points3;
    s16 id;
    s16 count1;
    s16 count2;
    s16 count3;
};

extern struct Camera gCamera;
extern struct CoursePoints *gCoursePoints;

extern void camera_update(void);
extern u16 camera_angle_to(s32 dx, s32 dz);
extern void camera_update_path(void);
extern s32 camera_path_eval(u32 component);
extern s32 camera_path_wrap(s32 node);
extern s32 camera_path_catmull(s32 p0, s32 p1, s32 p2, s32 p3, s32 t);
extern void camera2d_update(void);
extern s32 camera2d_push_out_stub(s32 x, s32 y, s32 *dx, s32 *dy);
extern void camera2d_push_out(s32 x, s32 y, s32 *wantedX, s32 *wantedY);
extern struct CoursePoint3 *course_point3_get(s32 idx);
extern void camera_set_init_flag(s32 init);

#endif
