/* Camera path of the race introduction: control points and a cubic spline */
#include "object.h"

#define CAM_POINTS 32

struct Vec3 {
    s32 x;
    s32 y;
    s32 z;
};

struct CamPoint {
    /* 00 */ struct Vec3 pos;
    /* 0C */ struct Vec3 angle;
    /* 18 */ s32 time;          /* ticks to the next point */
};

/* As stored with a level */
struct CamPointData {
    s16 pos[3];
    s16 angle[2];
    s16 time;
};

extern struct CamPoint gCamPath[CAM_POINTS];
extern u32 gCamPathCount;
extern u32 gCamPathRead;
extern s32 gCamPathLoop;
extern s32 gCamPathSegment;
extern s32 gCamPathTime;
extern s32 gCamPathStep;

extern struct {
    struct Vec3 pos;
    struct Vec3 angle;
} gCamPathSpline[4];

extern s32 ram_reciprocal(s32 value) IWRAM_CODE;
extern u32 grid_span_mask(s32 lo, s32 hi, s32 areaMin, s32 areaSize) IWRAM_CODE;
s32 cam_path_append(const struct Vec3 *pos, const struct Vec3 *angle);
s32 cam_path_start(void);
void campan_start_seg(void);

void cam_path_rewind(void)
{
    gCamPathRead = 0;
}

void cam_path_clear(void)
{
    gCamPathCount = 0;
    cam_path_rewind();
gCamPathLoop = 0;
    if (gGameSetup.variant == 3 || gGameSetup.variant == 4)
        gCamPathLoop = 1;
}

s32 cam_path_append(const struct Vec3 *pos, const struct Vec3 *angle)
{
    if (gCamPathCount == CAM_POINTS)
        return 0;
    gCamPath[gCamPathCount].pos = *pos;
    gCamPath[gCamPathCount].angle = *angle;
    if (gGameSetup.variant == 3 || gGameSetup.variant == 4)
        gCamPath[gCamPathCount].time = 128;
    else
        gCamPath[gCamPathCount].time = 16;
    gCamPath[gCamPathCount].angle.x = (s16)gCamPath[gCamPathCount].angle.x;
    gCamPath[gCamPathCount].angle.y = (s16)gCamPath[gCamPathCount].angle.y;
    gCamPath[gCamPathCount].angle.z = (s16)gCamPath[gCamPathCount].angle.z;
    gCamPathCount++;
    return 1;
}

/* Repeats the first three points at the end */
s32 cam_path_close_loop(void)
{
    s32 i;
    s32 n = gCamPathCount;
    s32 count;

    for (count = n, i = 0; count < n + 3; count++, i++) {
        if (count == CAM_POINTS)
            return 0;
        cam_path_append(&gCamPath[i].pos, &gCamPath[i].angle);
    }
    return 1;
}

void cam_path_count_down_stub(void)
{
    u32 i;

    for (i = 0; i < gCamPathCount; i++)
        ;
}

s32 cam_path_next_point(struct Vec3 *pos, struct Vec3 *angle)
{
    if (gCamPathRead == gCamPathCount - 3)
        return 0;
    pos->x = gCamPath[gCamPathRead].pos.x;
    pos->y = gCamPath[gCamPathRead].pos.y;
    pos->z = gCamPath[gCamPathRead].pos.z;
    angle->x = gCamPath[gCamPathRead].angle.x;
    angle->y = gCamPath[gCamPathRead].angle.y;
    angle->z = gCamPath[gCamPathRead].angle.z;
    gCamPathRead++;
    return 1;
}

/* Brings the angle within half a turn of the one before */
void angle_unwrap(s32 *from, s32 *to)
{
    while (*to > *from + 0x8000)
        *to -= 0x10000;
    while (*to < *from - 0x8000)
        *to += 0x10000;
}

#define SPLINE(field) \
    gCamPathSpline[0].field = gCamPath[cur].field * 2; \
    gCamPathSpline[1].field = gCamPath[prev].field * -1 + gCamPath[next].field; \
    gCamPathSpline[2].field = gCamPath[prev].field * 2 - gCamPath[cur].field * 5 + gCamPath[next].field * 4 - gCamPath[next2].field; \
    gCamPathSpline[3].field = gCamPath[prev].field * -1 + gCamPath[cur].field * 3 + gCamPath[next].field * -3 + gCamPath[next2].field

/* Twice the coefficients of the Catmull-Rom spline through the four points around the segment */
void campan_start_seg(void)
{
    s32 cur, prev, next, next2;

    gCamPathTime = 0;
    prev = gCamPathSegment - 1;
    if (prev < 0) {
        if (gCamPathLoop)
            prev += gCamPathCount;
        else
            prev = gCamPathSegment;
    }
    cur = gCamPathSegment;
    next = cur + 1;
    if (next >= gCamPathCount) {
        if (gCamPathLoop)
            next -= gCamPathCount;
        else
            next = cur;
    }
    next2 = gCamPathSegment + 2;
    if (next2 >= gCamPathCount) {
        if (gCamPathLoop)
            next2 -= gCamPathCount;
        else
            next2 = next;
    }
    SPLINE(pos.x);
    SPLINE(pos.y);
    SPLINE(pos.z);
    angle_unwrap(&gCamPath[cur].angle.y, &gCamPath[prev].angle.y);
    angle_unwrap(&gCamPath[cur].angle.y, &gCamPath[next].angle.y);
    angle_unwrap(&gCamPath[next].angle.y, &gCamPath[next2].angle.y);
    angle_unwrap(&gCamPath[cur].angle.x, &gCamPath[prev].angle.x);
    angle_unwrap(&gCamPath[cur].angle.x, &gCamPath[next].angle.x);
    angle_unwrap(&gCamPath[next].angle.x, &gCamPath[next2].angle.x);
    SPLINE(angle.x);
    SPLINE(angle.y);
    if (gCamPath[cur].time != 1)
        gCamPathStep = ram_reciprocal(gCamPath[cur].time);
}

s32 cam_path_start(void)
{
    if (gCamPathCount < 4)
        return 0;
    gCamPathSegment = 0;
    campan_start_seg();
    return 1;
}

void cam_path_load(const s16 *data)
{
    u32 i, count;
    const struct CamPointData *src;

    count = *data++;
    gCamPathCount = count;
    src = (const struct CamPointData *)data;
    for (i = 0; i < count; i++) {
        gCamPath[i].pos.x = src[i].pos[0] << 8;
        gCamPath[i].pos.y = src[i].pos[1] << 8;
        gCamPath[i].pos.z = src[i].pos[2] << 8;
        gCamPath[i].angle.x = src[i].angle[0];
        gCamPath[i].angle.y = src[i].angle[1];
        gCamPath[i].angle.z = 0;
        gCamPath[i].time = src[i].time;
    }
    gCamPathLoop = 1;
    cam_path_start();
}

void cam_path_set(const s32 *data)
{
    u32 i, count;
    const struct CamPoint *src;

    count = *data++;
    gCamPathCount = count;
    src = (const struct CamPoint *)data;
    for (i = 0; i < count; i++) {
        gCamPath[i].pos.x = src->pos.x;
        gCamPath[i].pos.y = src->pos.y;
        gCamPath[i].pos.z = src->pos.z;
        gCamPath[i].angle.x = src->angle.x;
        gCamPath[i].angle.y = src->angle.y;
        gCamPath[i].angle.z = src->angle.z;
        gCamPath[i].time = src->time;
        src++;
    }
    cam_path_start();
}

u32 grid_span_mask_sorted(s32 a, s32 b, s32 areaMin, s32 areaSize)
{
#ifdef VERSION_PROTO
    if (a > b) {
        s32 t = a;

        a = b;
        b = t;
    }
#else
    if (a > b)
        return grid_span_mask(b, a, areaMin, areaSize);
#endif
    return grid_span_mask(a, b, areaMin, areaSize);
}
