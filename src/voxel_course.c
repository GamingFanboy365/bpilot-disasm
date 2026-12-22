/* Points of a course: a word count, then three lists of records, each with its type in front */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_asset.h"
#include "voxel_camera.h"

void course_points_clear(void)
{
    gCoursePoints = NULL;
}

void course_points_load(s32 id)
{
    s16 *p;
    s32 n;
    struct CoursePoint1 *p1;
    struct CoursePoint2 *p2;
    struct CoursePoint3 *p3;

    gCoursePoints = heap_alloc(sizeof(struct CoursePoints), MEM_CLEAR);
    gCoursePoints->id = id;
    p = asset_load_or_ptr(ASSET_COURSE, id, 0, 0);
    gCoursePoints->data = p;
    n = *p++;
    gCoursePoints->points1 = NULL;
    gCoursePoints->points2 = NULL;
    gCoursePoints->points3 = NULL;
    gCoursePoints->count1 = 0;
    gCoursePoints->count2 = 0;
    gCoursePoints->count3 = 0;
    while (n) {
        switch (((struct CoursePoint1 *)p)->type) {
        case 1:
            p1 = (struct CoursePoint1 *)p;
            gCoursePoints->points1 = p1;
            while (n && p1->type == 1) {
                gCoursePoints->count1++;
                n--;
                p1++;
            }
            p = (s16 *)p1;
            break;
        case 2:
            p2 = (struct CoursePoint2 *)p;
            gCoursePoints->points2 = p2;
            while (n && p2->type == 2) {
                gCoursePoints->count2++;
                n--;
                p2++;
            }
            p = (s16 *)p2;
            break;
        case 3:
            p3 = (struct CoursePoint3 *)p;
            gCoursePoints->points3 = p3;
            while (n && p3->type == 3) {
                gCoursePoints->count3++;
                n--;
                p3++;
            }
            p = (s16 *)p3;
            break;
        }
    }
}

void course_points_free(void)
{
    mem_free_checked(gCoursePoints->data);
    heap_free(gCoursePoints);
    gCoursePoints = NULL;
}

void course_points_free_data(void)
{
    mem_free_checked(gCoursePoints->data);
    gCoursePoints->data = NULL;
}

struct CoursePoint2 *course_point2_find(s32 id)
{
    s32 i;

    for (i = 0; i < gCoursePoints->count2; i++) {
        if (gCoursePoints->points2[i].id == id)
            return &gCoursePoints->points2[i];
    }
    return NULL;
}

struct CoursePoint2 *course_point2_get(s32 i)
{
    return &gCoursePoints->points2[i];
}

struct CoursePoint1 *course_point1_find(s32 id, s32 sub)
{
    s32 i;

    for (i = 0; i < gCoursePoints->count1; i++) {
        if (gCoursePoints->points1[i].id == id && gCoursePoints->points1[i].sub == sub)
            return &gCoursePoints->points1[i];
    }
    return NULL;
}
#endif
