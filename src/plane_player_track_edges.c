/* The planes flown by the players: the walls of the track */
#include "racer.h"

/* racer.h does not say that it is const; here the compiler has to know it. */
extern s16 ram_atan2(s32 x, s32 y) __attribute__((long_call, const));

/* On which side of the line across its first end is (x, z)? 0 or more is the side of the edge. */
#define START_DISTANCE(out, e) {                                                    \
    s32 startX;                                                                     \
                                                                                    \
    other = &(e);                                                                   \
    startX = other->startX;                                                         \
    startZ = other->startZ;                                                         \
    offset = other->startDistance;                                                  \
    out = (x * startX >> 8) + (startZ * z >> 8) + offset;                           \
}

#ifdef VERSION_PROTO
/* the same with variables of its own */
#define OWN_START_DISTANCE(out, e) {                                                \
    s32 startZ, offset;                                                             \
                                                                                    \
    START_DISTANCE(out, e)                                                          \
}
#endif

/* The vector (lineX, lineZ) of the edge from (x1, z1), made to length 1, gives the distance
   of (x, z) from it in 1/16 units. The two lists have it on different sides. */
#define LINE_DISTANCE(out)                                                          \
    scale = lineX * lineX + lineZ * lineZ;                                          \
    square = scale << 8;                                                            \
    if (square < 0)                                                                 \
        square = -square;                                                           \
    scale = div(isqrt(square), 0x1000000);                                          \
    unitX = lineX * scale >> 8;                                                     \
    unitZ = lineZ * scale >> 8;                                                     \
    out = (unitX * z - x * unitZ + x1 * unitZ - unitX * z1) >> 12

/* The walls near a player's plane. It is always between two walls of the list it follows; the
   one beside it is kept in racer->edge, and racer->edgeTurn turns the plane away from it. */
s32 player_track_edges(struct Object *obj, struct Racer *racer)
{
    s32 x, z, dx, dz, i, count;
    u32 cellsX, cellsZ;
    const struct Edge *edges, *edge, *other;
    s32 start, end, distance, startZ, offset;
    s32 lineX, lineZ, scale;
    s32 normalX, normalOffset, turnX, angle;

    dx = obj->prevX;
    dz = obj->prevZ;
    x = obj->x;
    z = obj->z;
    dx = x - dx;
    dz = z - dz;
    if (isqrt(dx * dx + dz * dz) <= 0)
#ifdef VERSION_PROTO
        return 0;
    cellsX = obj->gridX;
    cellsZ = obj->gridZ;
#else
        goto out;
    cellsX = grid_span_mask_sorted(obj->minX, obj->maxX, gAreaMinX, gAreaSizeX);
    cellsZ = grid_span_mask_sorted(obj->minZ, obj->maxZ, gAreaMinZ, gAreaSizeZ);
#endif

    /* list 1: the wall may be up to 517 on the negative side; not every level has the lists */
    if (gGameSetup.variant == 1) {
        s32 address = (s32)gLevelHeaders[gGameSetup.level].edgeLists[2];

        if (address == 0)
            return 0;
        count = *(const s32 *)address;
        edges = (const struct Edge *)(address + 4);
    } else {
        s32 address = (s32)gLevelHeaders[gGameSetup.level].edgeLists[0];

        if (address == 0)
            return 0;
        count = *(const s32 *)address;
        edges = (const struct Edge *)(address + 4);
    }
    if (count > 0) {
        if (racer->edgeList == 0) {
            for (i = 0; i < count; i++) {
                if ((gTrackEdgeCells[i].x & cellsX) && (gTrackEdgeCells[i].z & cellsZ)) {
                    s32 x1, z1, x2, z2, unitX, unitZ, square, side;

                    edge = &edges[i];
                    x1 = edge->x1;
                    z1 = edge->z1;
                    x2 = edge->x2 - x1;
                    z2 = edge->z2 - z1;
                    lineX = x2 >> 8;
                    lineZ = z2 >> 8;
                    LINE_DISTANCE(side);
                    if (side > -517) {
#ifdef VERSION_PROTO
                        OWN_START_DISTANCE(end, edges[edge->next])
                        OWN_START_DISTANCE(start, *edge)
#else
                        START_DISTANCE(end, edges[edge->next])
                        START_DISTANCE(start, *edge)
#endif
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
            s32 x1, z1, x2, z2, unitX, unitZ, square;

            edge = &edges[racer->edge[0]];
#ifdef VERSION_PROTO
            OWN_START_DISTANCE(start, *edge)
            /* before its start: go back. It never goes on to the next one */
            switch (start > 0) {
            case 0: {
                s32 end;

                goto prev0;
                do {
                    racer->edge[0] = edge->prev;
                prev0:
                    edge = &edges[racer->edge[0]];
                    OWN_START_DISTANCE(start, *edge)
                    START_DISTANCE(end, edges[edge->prev])
                } while (start > 0 || end < 0);
                racer->edge[0] = edge->prev;
                edge = &edges[racer->edge[0]];
            }
            }
#else
            START_DISTANCE(start, *edge)
            START_DISTANCE(end, edges[edge->next])
            /* past its end: go on to the next one, or back */
            switch (end >= 0) {
            case 1: {
                s32 end;

                goto next0;
                do {
                    racer->edge[0] = edge->next;
                next0:
                    edge = &edges[racer->edge[0]];
                    START_DISTANCE(start, *edge)
                    START_DISTANCE(end, edges[edge->next])
                } while (end < 0 || start < 0);
                racer->edge[0] = edge->next;
                edge = &edges[racer->edge[0]];
                break;
            }
            case 0:
                if (start <= 0) {
                    s32 end;

                    goto prev0;
                    do {
                        racer->edge[0] = edge->prev;
                    prev0:
                        edge = &edges[racer->edge[0]];
                        START_DISTANCE(start, *edge)
                        {
                            s32 startZ;

                            START_DISTANCE(end, edges[edge->prev])
                        }
                    } while (start > 0 || end < 0);
                    racer->edge[0] = edge->prev;
                    edge = &edges[racer->edge[0]];
                }
            }
#endif

            x1 = edge->x1;
            z1 = edge->z1;
            x2 = edge->x2 - x1;
            z2 = edge->z2 - z1;
            lineX = x2 >> 8;
            lineZ = z2 >> 8;
            LINE_DISTANCE(distance);
            if (distance <= -517) {
                racer->edgeList = 0;
                racer->edgeTurn = 0;
            } else {
                s32 normalZ;

                normalX = edge->normalX;
                normalZ = edge->normalZ;
                normalOffset = edge->distance;
                distance = (x * normalX >> 8) + (normalZ * z >> 8) + normalOffset;
                /* along the wall and a little away from it; scale is the z part */
                turnX = edge->dirX * 2000 >> 16;
                scale = edge->dirZ * 2000 >> 16;
                turnX += normalX * 1000 >> 8;
                scale += normalZ * 1000 >> 8;
                angle = ram_atan2(turnX, scale);
                if (distance < -0x7FFF)
                    distance = -0x7FFF;
                else if (distance > 0)
                    distance = -distance;
                angle = angle_diff_iwram(angle, RACER_INFO(obj)->heading) * -distance >> 15;
                racer->edgeTurn = angle;
            }
        }
    }

    /* list 2: up to 506 on the positive side */
    if (gGameSetup.variant == 1) {
        s32 address = (s32)gLevelHeaders[gGameSetup.level].edgeLists[3];

        if (address == 0)
            return 0;
        count = *(const s32 *)address;
        edges = (const struct Edge *)(address + 4);
    } else {
        s32 address = (s32)gLevelHeaders[gGameSetup.level].edgeLists[1];

        if (address == 0)
            return 0;
        count = *(const s32 *)address;
        edges = (const struct Edge *)(address + 4);
    }
    if (count > 0) {
        if (racer->edgeList == 0) {
            for (i = 0; i < count; i++) {
                if ((gTrackEdgeCells2[i].x & cellsX) && (gTrackEdgeCells2[i].z & cellsZ)) {
                    s32 x1, z1, x2, z2, unitX, unitZ, square, side;

                    edge = &edges[i];
                    x1 = edge->x1;
                    z1 = edge->z1;
                    x2 = edge->x2 - x1;
                    z2 = edge->z2 - z1;
                    lineX = x2 >> 8;
                    lineZ = z2 >> 8;
                    LINE_DISTANCE(side);
                    if (side <= 506) {
#ifdef VERSION_PROTO
                        OWN_START_DISTANCE(end, edges[edge->next])
                        OWN_START_DISTANCE(start, *edge)
#else
                        START_DISTANCE(end, edges[edge->next])
                        START_DISTANCE(start, *edge)
#endif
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
            s32 x1, z1, x2, z2, unitX, unitZ, square;

            edge = &edges[racer->edge[1]];
#ifdef VERSION_PROTO
            OWN_START_DISTANCE(start, *edge)
            /* before its start: go back. It never goes on to the next one */
            switch (start > 0) {
            case 0: {
                s32 end;

                goto prev1;
                do {
                    racer->edge[1] = edge->prev;
                prev1:
                    edge = &edges[racer->edge[1]];
                    OWN_START_DISTANCE(start, *edge)
                    START_DISTANCE(end, edges[edge->prev])
                } while (start > 0 || end < 0);
                racer->edge[1] = edge->prev;
                edge = &edges[racer->edge[1]];
            }
            }
#else
            START_DISTANCE(start, *edge)
            START_DISTANCE(end, edges[edge->next])
            /* past its end: go on to the next one, or back */
            switch (end >= 0) {
            case 1: {
                s32 end;

                goto next1;
                do {
                    racer->edge[1] = edge->next;
                next1:
                    edge = &edges[racer->edge[1]];
                    START_DISTANCE(start, *edge)
                    START_DISTANCE(end, edges[edge->next])
                } while (end < 0 || start < 0);
                racer->edge[1] = edge->next;
                edge = &edges[racer->edge[1]];
                break;
            }
            case 0:
                if (start <= 0) {
                    s32 end;

                    goto prev1;
                    do {
                        racer->edge[1] = edge->prev;
                    prev1:
                        edge = &edges[racer->edge[1]];
                        START_DISTANCE(start, *edge)
                        {
                            s32 startZ;

                            START_DISTANCE(end, edges[edge->prev])
                        }
                    } while (start > 0 || end < 0);
                    racer->edge[1] = edge->prev;
                    edge = &edges[racer->edge[1]];
                }
            }
#endif

            x1 = edge->x1;
            z1 = edge->z1;
            x2 = edge->x2 - x1;
            z2 = edge->z2 - z1;
            lineX = x2 >> 8;
            lineZ = z2 >> 8;
            LINE_DISTANCE(distance);
            if (distance > 506) {
                racer->edgeList = 0;
                racer->edgeTurn = 0;
            } else {
                s32 normalZ;

                normalX = edge->normalX;
                normalZ = edge->normalZ;
                normalOffset = edge->distance;
                distance = (x * normalX >> 8) + (normalZ * z >> 8) + normalOffset;
                /* along the wall and a little away from it; scale is the z part */
                turnX = edge->dirX * 2000 >> 16;
                scale = edge->dirZ * 2000 >> 16;
                turnX += normalX * 1000 >> 8;
                scale += normalZ * 1000 >> 8;
                angle = ram_atan2(turnX, scale);
                if (distance < -0x7FFF)
                    distance = -0x7FFF;
                else if (distance > 0)
                    distance = -distance;
                angle = angle_diff_iwram(angle, RACER_INFO(obj)->heading) * -distance >> 15;
                racer->edgeTurn = angle;
            }
        }
    }
#ifndef VERSION_PROTO
out:
#endif
    return 0;
}
