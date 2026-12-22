/* The BSP tree of a track: loading and collisions */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"
#include "voxel_asset.h"
#include "voxel_track.h"

extern u32 *gBspCode;
extern const u8 gBspCodeStart[];
extern const u8 gBspCodeEnd[];

extern void stub_0800189C(void);
extern void stub_08002D20(void);

/* The trace runs from IWRAM */
void bsp_ram_init(void)
{
    s32 size = gBspCodeEnd - gBspCodeStart;

    gBspCode = heap_alloc(size, MEM_IWRAM);
    CpuSet(gBspCodeStart, gBspCode, (size / 4 & 0x1FFFFF) | CPU_32BIT);
    gBspTraceFunc = (void *)gBspCode;
}

void bsp_ram_clear(void)
{
    gBspCode = NULL;
}

void bsp_free(struct Bsp *bsp)
{
    heap_free(bsp->data);
    bsp->data = NULL;
    heap_free(bsp);
}

/* Streams of bytes; the values stand at any address */
u8 stream_read_u8(u8 **stream)
{
    u8 x = **stream;

    (*stream)++;
    return x;
}

s8 stream_read_s8(u8 **stream)
{
    s8 x = **stream;

    (*stream)++;
    return x;
}

u16 stream_read_u16(u8 **stream)
{
    u8 lo = stream_read_u8(stream);

    return lo | stream_read_u8(stream) << 8;
}

s16 stream_read_s16(u8 **stream)
{
    u8 lo = stream_read_u8(stream);

    return lo | stream_read_s8(stream) << 8;
}

s32 stream_read_u24(u8 **stream)
{
    u8 lo = stream_read_u8(stream);
    u8 mid = stream_read_u8(stream);
    u8 hi = stream_read_u8(stream);

    return lo | mid << 8 | hi << 16;
}

s32 stream_read_s24(u8 **stream)
{
    u8 lo = stream_read_u8(stream);
    u8 mid = stream_read_u8(stream);
    u8 hi = stream_read_s8(stream);     /* so the sign is lost */

    return lo | mid << 8 | hi << 16;
}

u32 stream_read_u32(u8 **stream)
{
    u16 lo = stream_read_u16(stream);

    return lo | stream_read_u16(stream) << 16;
}

s32 stream_read_s32(u8 **stream)
{
    u16 lo = stream_read_u16(stream);

    return lo | stream_read_s16(stream) << 16;
}

/* From a fixed point format to another, by the number of fraction bits */
s32 fixed_change_shift(s32 x, s32 from, s32 to)
{
    if (from > to)
        x >>= from - to;
    else if (from < to)
        x <<= to - from;
    return x;
}

void track_bsp_load(s32 index)
{
    gTrackBsp = bsp_load(5, index);
    bsp_ram_init();
}

/* line: start and end of a movement. Moves the end back to the wall up to three times; when
 * that is not enough the start is taken. poly gets the first wall */
void track_collide_slide(struct Vec3 *line, struct BspPoly **poly, struct Vec3 *out)
{
    struct BspHit hit;
    struct Vec3 *end;
    s32 i;

    if (poly)
        *poly = NULL;
    end = &line[1];
    for (i = 0; i < 3; i++) {
        s32 d;

        if (!gBspTraceFunc(gTrackBsp->root, line, end, &hit))
            return;
        if (poly && *poly == NULL)
            *poly = hit.poly;
        d = plane_dist_point_veneer(end, hit.poly);
        if (d > 0) {
            if (d > 0x33)
                d += 0x100;
            else
                d = -(d + 0x100);
        } else if (d < 0) {
            if (d < -0x33)
                d -= 0x100;
            else
                d = 0x100 - d;
        }
        out->x = end->x - (d * hit.poly->normal[0] >> 14);
        out->y = end->y - (d * hit.poly->normal[1] >> 14);
        out->z = end->z - (d * hit.poly->normal[2] >> 14);
        end = out;
    }
    out->x = line->x;
    out->y = line->y;
    out->z = line->z;
}

s32 track_trace(struct Vec3 *from, struct Vec3 *to, struct BspPoly **poly, struct Vec3 *pos)
{
    struct BspHit hit;

    if (poly)
        *poly = NULL;
    if (gBspTraceFunc(gTrackBsp->root, from, to, &hit)) {
        if (poly)
            *poly = hit.poly;
        pos->x = hit.pos.x;
        pos->y = hit.pos.y;
        pos->z = hit.pos.z;
        return 1;
    }
    return 0;
}

s32 track_floor_height(s32 x, s32 y)
{
    struct Vec3 from;
    struct Vec3 to;
    struct Vec3 pos;

    from.x = x;
    from.y = y;
    from.z = 0x10000;
    to.x = x;
    to.y = y;
    to.z = -0x100;
    if (track_trace(&from, &to, NULL, &pos))
        return pos.z + 0x40;
    return 0;
}

s32 track_trace_blocked(struct Vec3 *line)
{
    s32 hit = gBspTraceFunc(gTrackBsp->root, &line[0], &line[1], NULL);

    stub_0800189C();
    stub_08002D20();
    return hit;
}

void track_bsp_free(void)
{
    bsp_free(gTrackBsp);
    gTrackBsp = NULL;
}
#endif
