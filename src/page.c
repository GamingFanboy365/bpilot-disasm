/* Pages of the front end and courses: names, classes, what is open */
#include "frontend.h"

struct FePage {
    u8 unk0[4];
    const u8 *name;
    u8 unk8[0x5C - 8];
};

struct Course {
    s32 nameText;
    u8 unk4[0x18];
};

struct ClassInfo {
    u8 unk0[0x10];
    u16 unk10;                  /* read by class_checked_field10_get only, which nothing calls */
};

extern const s32 gFirstCoursePage;
extern struct FePage gFePages[];
extern struct Course gCourses[];

extern const u8 *text_get(s32 id, s32 line);
extern s32 is_unlocked(s32 id);
extern void unlock_flag_set(s32 id);

s32 page_id_is_course(s32 page)
{
    if (page >= gFirstCoursePage)
        return 1;
    return 0;
}

s32 page_id_is_not_course(s32 page)
{
    s32 not = 0;

    if (!page_id_is_course(page))
        not = 1;
    return not;
}

const u8 *course_name_get(s32 page)
{
    if (!page_id_is_course(page))
        return gFePages[page].name;
    return text_get(gCourses[page - gFirstCoursePage].nameText, 0);
}

s32 class_checked_field10_get(struct ClassInfo *info)
{
    u32 class;

    switch (gGameMode.mode) {
    case 1:
    case 2:
    case 0x10:
    case 0x20:
    case 0x40:
    case 0x80:
        class = gGameMode.gpClass;
        break;
    case 8:
        class = gGameMode.jiggyClass;
        break;
    case 4:
        class = gGameMode.timeTrialClass;
        break;
    default:
        return -1;
    }
    switch (class) {
    case 0:
    case 1:
    case 2:
        return info->unk10;
    case 3:
        return info->unk10;
    default:
        return -1;
    }
}

struct FePage *fe_page_get(s32 page)
{
    return &gFePages[page];
}

s32 course_is_open(s32 course)
{
    if (gLinkMode)
        return (s32)gSave.linkHighestCourse[0] >= course;
    return gSave.highestCourse >= course;
}

/* Bits of Save.noticeFlags: the player is told about it in the menus */
#define NOTICE_CUP 2
#define NOTICE_SHOP 0x10

void cup_unlock(s32 cup, s32 class)
{
    s32 id = class * 4 + cup + 0x71;

    if (is_unlocked(id))
        return;
    unlock_flag_set(id);
    gSave.noticeFlags |= NOTICE_CUP;
    if ((class && (cup == 1 || cup == 3)) || (!class && cup == 2))
        gSave.noticeFlags |= NOTICE_SHOP;
}

void class_unlock(s32 class)
{
    s32 id = class + 0x6D;

    if (is_unlocked(id))
        return;
    unlock_flag_set(id);
    gSave.noticeFlags |= NOTICE_CUP;
    if (id != 0x70)
        gSave.noticeFlags |= NOTICE_SHOP;
    unlock_flag_set(UNLOCK_ID(0xA9));
}
