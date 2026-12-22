/* Gates of a course, order of the racers and the results of those who have not finished */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_util.h"
#include "voxel_camera.h"
#include "voxel_object.h"
#include "voxel_race.h"

struct ObjLayout {
    s32 count;
    void *data;
    s32 unk8;
    struct LayoutRecord *records;
};

/* Layout record of type 13 */
struct SpotRecord {
    u16 flags;
    s16 type;
    s16 x;
    s16 y;
    s16 z;
    s16 targetX;
    s16 targetY;
    s16 targetZ;
};

#define TYPE_CAMERA_SPOT 13

extern struct RaceMode gGameMode;
extern struct ObjLayout gObjLayoutCount;

extern struct CoursePoint2 *course_point2_get(s32 id);
extern void *mem_alloc_largest(s32 flags, s32 *size);
extern void mem_shrink(void *p, void *end);
extern s32 sqrt_abs(s32 x);

#define PLAYER(obj) ((struct Player *)(obj)->u.data)
#define GATE(n) (&gRaceState->gates[n])

/* The race is over: results for everybody still under way */
void race_finish_all(void)
{
    struct Object *obj;
    s32 rank = 0;
    s32 i;

    do {
        for (i = 0; i < gGameMode.racerCount; i++) {
            obj = gPlayerObjects[i];
            if (gGameMode.racers[PLAYER(obj)->id].rank == rank) {
                race_estimate_result(obj);
                rank++;
                PLAYER(obj)->finished = 1;
                break;
            }
        }
    } while (rank != gGameMode.racerCount);
}

void race_estimate_result(struct Object *obj)
{
    struct Player *player = obj->u.data;
    struct Player *leader = race_get_leader()->u.data;
    struct Player *before;
    struct Object *last;
    s32 dist, time;

    if (player->lap >= leader->lap - 1) {
        gGameMode.racers[player->id].lapsBehind = 1;
        if (player->finished) {
            gGameMode.racers[player->id].timeBehind = (player->time - gGameMode.lapTimes[gGameMode.lapCount - 1]) << 8;
        } else {
            last = race_last_finished();
            before = last->u.data;
            dist = before->gate - player->gate;
            if (dist < 0)
                dist += gRaceState->gateCount;
            if (dist > 0) {
                dist = gate_path_distance(obj, player, last, before);
            } else {
                dist = gate_parallel_distance(obj->x, obj->z, player->gate, last->x, last->z);
                dist = -dist;
            }
            time = div(leader->stats.topSpeed, dist << 8) + gGameMode.racers[before->id].timeBehind;
            gGameMode.racers[player->id].timeBehind = time;
        }
    } else {
        gGameMode.racers[player->id].lapsBehind = gGameMode.lapCount - player->lap;
        gGameMode.racers[player->id].timeBehind = 0;
    }
}

struct Object *race_last_finished(void)
{
    s32 found = -1;
    s32 rank = -1;
    s32 i;

    for (i = 0; i < gGameMode.racerCount; i++) {
        struct Player *player = gPlayerObjects[i]->u.data;
        s32 id = player->id;

        if (player->finished && gGameMode.racers[id].rank > rank) {
            rank = gGameMode.racers[id].rank;
            found = i;
        }
    }
    return gPlayerObjects[found];
}

struct Object *race_get_leader(void)
{
    s32 i;

    for (i = 0; i < gGameMode.racerCount; i++)
        if (gGameMode.racers[PLAYER(gPlayerObjects[i])->id].rank == 0)
            break;
    return gPlayerObjects[i];
}

/* Ends the race for the first one */
void player_mark_finished(void)
{
    struct Player *player = race_get_leader()->u.data;

    player->finished = 1;
    player->lap = gGameMode.lapCount;
}

/* segment: x and z of both ends */
void gate_cut_segment(s32 *segment, s32 gate, s32 *x, s32 *z)
{
    struct Gate *g = GATE(gate);
    s32 dz = g->dz;
    s32 mdz = -dz;
    s32 dx = g->dx;
    s32 x0 = segment[0];
    s32 z0 = segment[1];
    s32 x1 = segment[2];
    s32 z1 = segment[3];
    s32 num, den, t;

    num = mdz * (x0 - g->x) + dx * (z0 - g->z);
    x1 -= x0;
    den = dz * x1;
    dx = -dx;
    z1 -= z0;
    den += dx * z1;
    t = div(den >> 8, num);
    x0 += (x1 * t) >> 8;
    *x = x0;
    z0 += (z1 * t) >> 8;
    *z = z0;
}

void gate_waypoint_average(s32 *x, s32 *z, s32 gate)
{
    struct Gate *g = GATE(gate);
    struct Waypoint *w = g->waypoints;
    s32 sumX = w->x;
    s32 sumZ = w->z;
    s32 i;

    for (i = 1; i < g->waypointCount; i++) {
        w++;
        sumX += w->x;
        sumZ += w->z;
    }
    if (g->waypointCount > 1) {
        if (g->waypointCount == 2) {
            sumX >>= 1;
            sumZ >>= 1;
        } else {
            sumX = div(g->waypointCount, sumX);
            sumZ = div(g->waypointCount, sumZ);
        }
    }
    *x = sumX;
    *z = sumZ;
}

s32 gate_distance(s32 x, s32 z, s32 gate)
{
    struct Gate *g = GATE(gate);
    s32 gx = g->x;
    s32 gz = g->z;
    s32 dx = g->dx;
    s32 dz = g->dz;

    return point_line_distance(x, z, gx << 8, gz << 8, dx, dz);
}

s32 gate_parallel_distance(s32 x, s32 z, s32 gate, s32 px, s32 pz)
{
    struct Gate *g = GATE(gate);
    s32 dx = g->dx;
    s32 dz = g->dz;

    return point_line_distance(x, z, px, pz, dx, dz);
}

void race_gates_init(void)
{
    s32 i, n, count, waypoints, start;
    struct CoursePoint2 *p, *q, *next;
    struct Gate *gate, *gates;
    s32 x, z, dx, dz, id;

    switch (gGameMode.mode) {
    case 1:
        gGameMode.lapCount = 5;
        break;
    case 4:
        gGameMode.lapCount = 3;
        break;
    case 8:
        gGameMode.lapCount = 3;
        break;
    case 0x20:
    case 0x40:
    case 0x80:
        gGameMode.lapCount = 0;
        break;
    case 2:
        gGameMode.lapCount = 0;
        break;
    }
    count = gCoursePoints->count2;
    waypoints = gCoursePoints->count1;
    gRaceState->gateCount = count >> 1;
    gRaceState->waypointCount = waypoints;
    gRaceState->gates = heap_alloc(gRaceState->gateCount * sizeof(struct Gate), MEM_CLEAR);
    gRaceState->waypoints = heap_alloc(gRaceState->waypointCount * sizeof(struct Waypoint), MEM_CLEAR);
    gates = gRaceState->gates;
    p = gCoursePoints->points2;
    start = -1;
    for (i = 0; i < count; i++) {
        if (p->id == 0)
            start = i;
        p++;
    }
    p = &gCoursePoints->points2[start];
    n = 0;
    gate = gates;
    do {
        q = course_point2_get((s16)p->unk8);
        next = course_point2_get((s16)p->unkA);
        id = q->id;
        if (id != -1) {
            next = q;
            q = course_point2_get((s16)p->unkA);
        }
        x = (s16)p->unk2;
        z = (s16)p->unk4;
        dx = (s16)q->unk2 - x;
        dz = (s16)q->unk4 - z;
        gate->x = x;
        gate->z = z;
        gate->dx = dx;
        gate->dz = dz;
        gate->c = (x << 8) * dz - dx * (z << 8);
        gate_load_waypoints(n, p->id);
        gate++;
        n++;
        p = next;
    } while (p->id != 0);
}

/* The types 2-5 name the next waypoint: the one with id type - 2 */
s32 waypoint_type_has_target(u32 type)
{
    switch (type) {
    case 2:
    case 3:
    case 4:
    case 5:
        return 1;
    }
    return 0;
}

/* The waypoints between a gate and the next one */
void gate_load_waypoints(s32 gate, s32 id)
{
    s32 count = gCoursePoints->count1;
    struct Gate *gates = gRaceState->gates;
    struct CoursePoint1 *points = gCoursePoints->points1;
    struct Waypoint *w;
    s32 i, n;

    if (gate == 0)
        w = gRaceState->waypoints;
    else
        w = gates[gate - 1].waypoints + gates[gate - 1].waypointCount;
    gates[gate].waypoints = w;
    n = 0;
    for (i = 0; i < count; i++) {
        if (points[i].id == id) {
            w[n].kind = (s16)points[i].unkA;
            w[n].x = (s16)points[i].unk2;
            w[n].z = (s16)points[i].unk4;
            w[n].id = points[i].sub;
            w[n].height = (u16)(points[i].unkC << 6) >> 6;
            w[n].heightKind = (s16)points[i].unkC >> 10;
            n++;
        }
    }
    gates[gate].waypointCount = n;
}

/* The sign tells the side */
s32 gate_side(s32 x, s32 z, s32 gate)
{
    struct Gate *g = GATE(gate);
    s32 a = x * g->dz;
    s32 b = z * g->dx;

    return b - a + g->c;
}

s32 line_side(s32 x, s32 z, s32 px, s32 pz, s32 dx, s32 dz)
{
    s32 a = dz * x;
    s32 b = dx * z;

    return b - a + dz * (px << 8) - dx * (pz << 8);
}

s32 gate_next(s32 gate)
{
    gate++;
    if (gate >= gRaceState->gateCount)
        gate -= gRaceState->gateCount;
    return gate;
}

s32 gate_prev(s32 gate)
{
    gate--;
    if (gate < 0)
        gate += gRaceState->gateCount;
    return gate;
}

/* Collects the cameras of the layout */
void camera_spots_init(void)
{
    s32 size, i, type, step;
    struct CameraNode *spots, *spot;
    struct SpotRecord *r;

    gCamera.spots = spots = spot = mem_alloc_largest(0, &size);
    r = (struct SpotRecord *)gObjLayoutCount.records;
    for (i = 0; i < gObjLayoutCount.count; i++) {
        step = gObjClasses[r->type].recordSize;
        if (r->type == TYPE_CAMERA_SPOT) {
            spot->x = r->x;
            spot->y = r->y + r->targetX;
            spot->z = r->z;
            spot->targetX = r->targetX;
            spot->targetY = r->targetY;
            spot->targetZ = r->targetZ;
            spot++;
            gCamera.spotCount++;
        }
        r = (struct SpotRecord *)((u8 *)r + step);
    }
    if (spots == spot) {
        heap_free(spot);
        gCamera.spots = NULL;
    } else {
        mem_shrink(spots, spot);
    }
}

/* Way from a to b along the middle of the gates */
static inline s32 square_sum(s32 x, s32 y)
{
    return x * x + y * y;
}

static inline s32 sqr(s32 x)
{
    return x * x;
}

s32 gate_path_distance(struct Object *a, struct Player *pa, struct Object *b, struct Player *pb)
{
    s32 seg[4];
    s32 oldX, oldZ;
    s32 x, z;
    s32 gate, dist, dx, dz, d;

    gate = gate_next(pa->gate);
    dist = -gate_distance(a->x, a->z, gate);
    gate = pb->gate;
    dist += gate_distance(b->x, b->z, gate);
    gate = pa->gate;
    gate_waypoint_average(&seg[0], &seg[1], gate);
    gate = gate_next(gate);
    if (gate != pb->gate) {
        gate_waypoint_average(&seg[2], &seg[3], gate);
        gate_cut_segment(seg, gate, &oldX, &oldZ);
        do {
            seg[0] = seg[2];
            seg[1] = seg[3];
            gate = gate_next(gate);
            gate_waypoint_average(&seg[2], &seg[3], gate);
            gate_cut_segment(seg, gate, &x, &z);
            dx = oldX - x;
            dz = oldZ - z;
            dx = dx * dx;
            dist += sqrt_abs((dz * dz + dx) << 8) << 4;
            oldX = x;
            oldZ = z;
        } while (gate != pb->gate);
    }
    return dist;
}
#endif
