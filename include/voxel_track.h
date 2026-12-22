#ifndef VOXEL_TRACK_H
#define VOXEL_TRACK_H

#include "types.h"

/* Walls and floors of a track as a BSP tree */
struct BspVertex {
    s32 x;
    s32 y;
};

struct BspPoly {
    s16 normal[3];              /* 2.14 */
    struct BspVertex **vertices;
    s32 distance;
    u8 vertexCount;
    u8 axes;                    /* offsets of the two coordinates of the vertices */
    s16 next;                   /* words to the next one of the node, 0: last */
};

struct BspNode {
    struct BspNode *front;
    struct BspNode *back;
    struct BspPoly *polys;
};

struct Bsp {
    void *data;
    struct BspNode *root;
};

struct Vec3 {
    s32 x;
    s32 y;
    s32 z;
};

/* What a line hits first */
struct BspHit {
    struct BspPoly *poly;
    struct Vec3 pos;
};

extern struct Bsp *gTrackBsp;
extern s32 (*gBspTraceFunc)(struct BspNode *root, struct Vec3 *from, struct Vec3 *to, struct BspHit *hit);

extern s32 bsp_trace_segment_call(struct BspNode *root, struct Vec3 *from, struct Vec3 *to, struct BspHit *hit);
extern s32 plane_dist_point_veneer(struct Vec3 *point, struct BspPoly *poly);

void bsp_ram_init(void);
struct Bsp *bsp_load(s32 type, s32 index);
void bsp_free(struct Bsp *bsp);

u8 stream_read_u8(u8 **stream);
s8 stream_read_s8(u8 **stream);
u16 stream_read_u16(u8 **stream);
s16 stream_read_s16(u8 **stream);
s32 stream_read_u24(u8 **stream);
s32 stream_read_s24(u8 **stream);
u32 stream_read_u32(u8 **stream);
s32 stream_read_s32(u8 **stream);
s32 fixed_change_shift(s32 x, s32 from, s32 to);

void track_bsp_load(s32 index);
void track_bsp_free(void);
void track_collide_slide(struct Vec3 *line, struct BspPoly **poly, struct Vec3 *out);
s32 track_trace(struct Vec3 *from, struct Vec3 *to, struct BspPoly **poly, struct Vec3 *pos);
s32 track_floor_height(s32 x, s32 y);
s32 track_trace_blocked(struct Vec3 *line);

#endif
