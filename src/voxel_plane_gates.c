/* How far one plane is ahead of another along the course */
#ifdef VERSION_VOXEL
#include "voxel_object.h"
#include "voxel_race.h"
#include "voxel_util.h"

/* From a to b: both ends to the next gate, and between them from gate to gate */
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
            d = dx * dx + dz * dz;
            d = sqrt_abs(d << 8);
            dist += d << 4;
            oldX = x;
            oldZ = z;
        } while (gate != pb->gate);
    }
    return dist;
}

#endif
