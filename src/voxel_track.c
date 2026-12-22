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

struct Bsp *bsp_load(s32 type, s32 index)
{
    struct Bsp *bsp = heap_alloc(sizeof(struct Bsp), MEM_IWRAM);
    u8 *data = asset_load_or_ptr(type, index, 0, NULL);
    u8 *stream = data;
    struct BspNode *nodes;
    struct BspPoly *polys;
    struct BspVertex *vertices;
    struct BspVertex **refs;
    u16 nodeCount;
    u16 polyCount;
    u16 refCount;
    u16 shortCount;
    u16 longCount;
    s32 i;
    s32 j;
    s32 k;

    nodeCount = stream_read_u16(&stream);
    polyCount = stream_read_u16(&stream);
    refCount = stream_read_u16(&stream);
    shortCount = stream_read_u16(&stream);
    longCount = stream_read_u16(&stream);
    mem_free_checked(data);
    bsp->data = heap_alloc((refCount + (nodeCount * 3 + polyCount * 5)) * 4 + (longCount + shortCount) * 8, 0);
    data = asset_load_or_ptr(type, index, 0, NULL);
    stream = data;
    nodeCount = stream_read_u16(&stream);
    polyCount = stream_read_u16(&stream);
    stream_read_u16(&stream);
    shortCount = stream_read_u16(&stream);
    longCount = stream_read_u16(&stream);
    nodes = bsp->data;
    polys = (struct BspPoly *)(nodes + nodeCount);
    vertices = (struct BspVertex *)(polys + polyCount);
    refs = (struct BspVertex **)(vertices + (longCount + shortCount));
    bsp->root = NULL;

    for (i = 0; i < nodeCount; i++) {
        struct BspNode *node;
        u8 count = stream_read_u8(&stream);
        u16 front = stream_read_u16(&stream);
        u16 back = stream_read_u16(&stream);

        node = &nodes[i];
        node->polys = NULL;
        if (bsp->root == NULL)
            bsp->root = node;
        if (front == 0xFFFF)
            node->front = NULL;
        else
            node->front = &nodes[front];
        if (back == 0xFFFF)
            node->back = NULL;
        else
            node->back = &nodes[back];
        for (j = 0; j < count; j++) {
            struct BspPoly *poly = polys;
            struct BspPoly *next;
            struct BspVertex **ref;
            s32 flags;
            s32 a;
            s32 b;

            poly->vertices = NULL;
            if (node->polys == NULL)
                node->polys = poly;
            flags = stream_read_u8(&stream);
            poly->axes = flags & 3;
            if (flags & 0x20)
                poly->vertexCount = 3;
            else
                poly->vertexCount = stream_read_u8(&stream);
            poly->normal[0] = stream_read_s16(&stream);
            poly->normal[1] = stream_read_s16(&stream);
            poly->normal[2] = stream_read_s16(&stream);
            poly->normal[0] = fixed_change_shift(poly->normal[0], 14, 14);
            poly->normal[1] = fixed_change_shift(poly->normal[1], 14, 14);
            poly->normal[2] = fixed_change_shift(poly->normal[2], 14, 14);
            poly->distance = stream_read_s32(&stream);
            poly->distance = fixed_change_shift(poly->distance, 8, 8);
            switch (poly->axes) {
            case 0:
                a = 4;
                b = 8;
                break;
            case 1:
                a = 0;
                b = 8;
                break;
            case 2:
                a = 0;
                b = 4;
                break;
            default:
                a = 0;
                b = 0;
                break;
            }
            poly->axes = (a << 4) | b;
            ref = refs;
            refs += poly->vertexCount;
            poly->vertices = ref;
            next = polys + 1;
            for (k = 0; k < poly->vertexCount; k++) {
                s32 n;

                if (flags & 0x40)
                    n = stream_read_u8(&stream);
                else
                    n = stream_read_u16(&stream);
                *ref++ = &vertices[n];
            }
            polys = next;
            poly->next = 0;
            if (j != count - 1)
                poly->next = ((u8 *)next - (u8 *)poly) / 4;
        }
    }

    for (i = 0; i < shortCount + longCount; i++) {
        struct BspVertex *next;
        s32 *p;

        if (i < shortCount) {
            next = vertices + 1;
            p = &vertices->x;
            for (k = 0; k < 2; k++) {
                *p = stream_read_u16(&stream) << 8;
                *p = fixed_change_shift(*p, 8, 8);
                p++;
            }
        } else {
            next = vertices + 1;
            p = &vertices->x;
            for (k = 0; k < 2; k++) {
                *p = stream_read_u24(&stream);
                *p = fixed_change_shift(*p, 8, 8);
                p++;
            }
        }
        vertices = next;
    }
    mem_free_checked(data);
    stub_0800189C();
    stub_08002D20();
    return bsp;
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
