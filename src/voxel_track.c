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

static inline s32 words(s32 bytes)
{
    return bytes / 4;
}

struct Bsp *bsp_load(s32 type, s32 index)
{
    struct Bsp *bsp = heap_alloc(sizeof(struct Bsp), 4);
    u8 *stream, *file;
    struct BspNode *nodes, *node;
    struct BspPoly *poly;
    struct BspVertex *vertices;
    struct BspVertex **refs, **ref;
    s32 nodeCount, polyCount, refCount, shortCount, longCount;
    s32 i, j, k, total;

    file = asset_load_or_ptr(type, index, 0, NULL);
    stream = file;
    nodeCount = stream_read_u16(&stream);
    polyCount = stream_read_u16(&stream);
    refCount = stream_read_u16(&stream);
    shortCount = stream_read_u16(&stream);
    longCount = stream_read_u16(&stream);
    mem_free_checked(file);
    bsp->data = heap_alloc(nodeCount * sizeof(struct BspNode) + polyCount * sizeof(struct BspPoly) + refCount * 4 + (longCount + shortCount) * sizeof(struct BspVertex), 0);

    file = asset_load_or_ptr(type, index, 0, NULL);
    stream = file;
    nodeCount = stream_read_u16(&stream);
    polyCount = stream_read_u16(&stream);
    stream_read_u16(&stream);
    shortCount = stream_read_u16(&stream);
    longCount = stream_read_u16(&stream);
    nodes = bsp->data;
    poly = (struct BspPoly *)(nodes + nodeCount);
    vertices = (struct BspVertex *)(poly + polyCount);
    refs = (struct BspVertex **)(vertices + (longCount + shortCount));
    bsp->root = NULL;
    for (i = 0; i < nodeCount; i++) {
        u8 count = stream_read_u8(&stream);
        u16 front = stream_read_u16(&stream);
        s32 n = front;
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
            struct BspPoly *p = poly;
            struct BspPoly *next;
            s32 flags;
            s32 a, b;

            p->vertices = NULL;
            if (node->polys == NULL)
                node->polys = p;
            flags = stream_read_u8(&stream);
            p->axes = flags & 3;
            if (flags & 0x20)
                p->vertexCount = 3;
            else
                p->vertexCount = stream_read_u8(&stream);
            p->normal[0] = stream_read_s16(&stream);
            p->normal[1] = stream_read_s16(&stream);
            p->normal[2] = stream_read_s16(&stream);
            p->normal[0] = fixed_change_shift(p->normal[0], 14, 14);
            p->normal[1] = fixed_change_shift(p->normal[1], 14, 14);
            p->normal[2] = fixed_change_shift(p->normal[2], 14, 14);
            p->distance = stream_read_s32(&stream);
            p->distance = fixed_change_shift(p->distance, 8, 8);
            switch (p->axes) {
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
            p->axes = a << 4 | b;
            ref = refs;
            refs += p->vertexCount;
            p->vertices = ref;
            for (k = 0, next = poly + 1; k < p->vertexCount; k++) {
                u16 n;

                if (flags & 0x40)
                    n = stream_read_u8(&stream);
                else
                    n = stream_read_u16(&stream);
                *ref++ = &vertices[n];
            }
            poly = next;
            p->next = 0;
            if (j != count - 1)
            {
                s32 size = (u8 *)next - (u8 *)p;

                size /= 4;
                p->next = size;
            }
        }
    }
    for (i = 0; i < shortCount + longCount; i++) {
        if (i < shortCount) {
            for (k = 0; k < 2; k++) {
                ((s32 *)vertices)[k] = stream_read_u16(&stream) << 8;
                ((s32 *)vertices)[k] = fixed_change_shift(((s32 *)vertices)[k], 8, 8);
            }
            vertices++;
        } else {
            for (k = 0; k < 2; k++) {
                ((s32 *)vertices)[k] = stream_read_u24(&stream);
                ((s32 *)vertices)[k] = fixed_change_shift(((s32 *)vertices)[k], 8, 8);
            }
            vertices++;
        }
    }
    mem_free_checked(file);
    stub_0800189C();
    stub_08002D20();
    return bsp;
}

#endif
