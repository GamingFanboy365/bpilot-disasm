/* The planes flown by the players: the walls of the track */
#include "racer.h"
/* (matches better with ram_atan2 declared MATH_CODE, but camera_follow_vblank does not match then) */

static inline s32 point_line_distance(s32 x, s32 z, s32 lineX, s32 lineZ, s32 dirX, s32 dirZ)
{
    s32 square, scale, nx, nz;

    
    square = dirX * dirX + dirZ * dirZ; square <<= 8;
    if (square < 0)
        square = -square;
    scale = div(isqrt(square), 0x1000000);
    nx = dirX * scale >> 8; nz = dirZ * scale >> 8;
    return (nx * z - x * nz + lineX * nz - lineZ * nx) >> 12;
}

static inline s32 edge_distance(const struct Edge *edge, s32 x, s32 z)
{
    s32 x1 = edge->x1;
    s32 z1 = edge->z1;
    s32 dx = edge->x2;
    s32 dz = edge->z2;

    dx -= x1; dz -= z1;
    return point_line_distance(x, z, x1, z1, dx >> 8, dz >> 8);
}

static inline s32 plane_side(s32 x, s32 z, s32 normalX, s32 normalZ, s32 distance)
{
    return (x * normalX >> 8) + (z * normalZ >> 8) + distance;
}

static inline s32 edge_start_side(const struct Edge *edge, s32 x, s32 z)
{
    s32 normalX = edge->startX;
    s32 normalZ = edge->startZ;
    s32 distance = edge->startDistance;
    return (x * normalX >> 8) + (z * normalZ >> 8) + distance;
}
#define START(e) edge_start_side(e, x, z)
#define DIST(e) point_line_distance(x, z, (e).x1, (e).z1, ((e).x2 - (e).x1) >> 8, ((e).z2 - (e).z1) >> 8)

s32 player_track_edges(struct Object *obj, struct Racer *racer)
{
    const struct EdgeList *list;
    const struct Edge *edges, *edge;
    s32 x, z, dx, dz, count, i, start, end, d, turn;
    u32 cellsX, cellsZ;
    s16 angle;

    x = obj->x;
    dx = x - obj->prevX;
    z = obj->z;
    dz = z - obj->prevZ;
    if (isqrt(dx * dx + dz * dz) <= 0)
        return 0;
    cellsX = grid_span_mask_sorted(obj->minX, obj->maxX, gAreaMinX, gAreaSizeX);
    cellsZ = grid_span_mask_sorted(obj->minZ, obj->maxZ, gAreaMinZ, gAreaSizeZ);

    if (gGameSetup.sky != 1) {
        list = gLevelHeaders[gGameSetup.level].unk44[0];
        if (list == NULL)
            return 0;
        count = list->count;
        edges = list->edges;
    } else {
        list = gLevelHeaders[gGameSetup.level].unk44[2];
        if (list == NULL)
            return 0;
        count = list->count;
        edges = list->edges;
    }
    if (count > 0) {
        if (racer->edgeList == 0) {
            for (i = 0; i < count; i++) {
                if ((gTrackEdgeCells[i].x & cellsX) && (gTrackEdgeCells[i].z & cellsZ)) {
                    if (edge_distance(&edges[i], x, z) > -517) {
                        edge = &edges[i];

                        end = START(&edges[edge->next]);
                        start = START(edge);
                        if (end <= 0 && start >= 0) {
                            racer->edgeList = 1;
                            racer->edge[0] = i;
                            i = count;
                        }
                    }
                }
            }
        }
        if (racer->edgeList == 1) {
            edge = &edges[racer->edge[0]];
            start = START(edge);
            end = START(&edges[edge->next]);
            if (end >= 0) {
                do {
                    edge = &edges[racer->edge[0]];
                    start = START(edge);
                    end = START(&edges[edge->next]);
                    racer->edge[0] = edge->next;
                } while (end < 0 || start < 0);
            } else if (start <= 0) {
                do {
                    edge = &edges[racer->edge[0]];
                    start = START(edge);
                    end = START(&edges[edge->prev]);
                    racer->edge[0] = edge->prev;
                } while (start > 0 || end < 0);
            }
            edge = &edges[racer->edge[0]];
            if (DIST(*edge) > -517) {
                d = plane_side(x, z, edge->normalX, edge->normalZ, edge->distance);
                angle = ram_atan2((edge->dirX * 2000 >> 16) + (edge->normalX * 1000 >> 8),
                                  (edge->dirZ * 2000 >> 16) + (edge->normalZ * 1000 >> 8));
                if (d < -0x7FFF)
                    d = -0x7FFF;
                else if (d > 0)
                    d = -d;
                racer->edgeTurn = -d * angle_diff_iwram(angle, RACER_INFO(obj)->heading) >> 15;
            } else {
                racer->edgeList = 0;
                racer->edgeTurn = 0;
            }
        }
    }

    if (gGameSetup.sky != 1) {
        list = gLevelHeaders[gGameSetup.level].unk44[1];
        if (list == NULL)
            return 0;
        count = list->count;
        edges = list->edges;
    } else {
        list = gLevelHeaders[gGameSetup.level].unk44[3];
        if (list == NULL)
            return 0;
        count = list->count;
        edges = list->edges;
    }
    if (count > 0) {
        if (racer->edgeList == 0) {
            for (i = 0; i < count; i++) {
                if ((gTrackEdgeCells2[i].x & cellsX) && (gTrackEdgeCells2[i].z & cellsZ)) {
                    if (edge_distance(&edges[i], x, z) <= 506) {
                        edge = &edges[i];

                        end = START(&edges[edge->next]);
                        start = START(edge);
                        if (end <= 0 && start >= 0) {
                            racer->edgeList = 2;
                            racer->edge[1] = i;
                            i = count;
                        }
                    }
                }
            }
        }
        if (racer->edgeList == 2) {
            edge = &edges[racer->edge[1]];
            start = START(edge);
            end = START(&edges[edge->next]);
            if (end >= 0) {
                do {
                    edge = &edges[racer->edge[1]];
                    start = START(edge);
                    end = START(&edges[edge->next]);
                    racer->edge[1] = edge->next;
                } while (end < 0 || start < 0);
            } else if (start <= 0) {
                do {
                    edge = &edges[racer->edge[1]];
                    start = START(edge);
                    end = START(&edges[edge->prev]);
                    racer->edge[1] = edge->prev;
                } while (start > 0 || end < 0);
            }
            edge = &edges[racer->edge[1]];
            if (DIST(*edge) <= 506) {
                d = plane_side(x, z, edge->normalX, edge->normalZ, edge->distance);
                angle = ram_atan2((edge->dirX * 2000 >> 16) + (edge->normalX * 1000 >> 8),
                                  (edge->dirZ * 2000 >> 16) + (edge->normalZ * 1000 >> 8));
                if (d < -0x7FFF)
                    d = -0x7FFF;
                else if (d > 0)
                    d = -d;
                racer->edgeTurn = -d * angle_diff_iwram(angle, RACER_INFO(obj)->heading) >> 15;
            } else {
                racer->edgeList = 0;
                racer->edgeTurn = 0;
            }
        }
    }
    return 0;
}
