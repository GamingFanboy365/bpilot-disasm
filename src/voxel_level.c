/* Pages and levels: records, names, what is open; the main loop */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

#define NOTICE_CUP 1
#define NOTICE_SHOP 8

s32 level_is_playable(s32 level)
{
    if (level >= 0) {
        if (level > 12) {
            if (level <= 54)
                return 1;
        }
    }
    return 0;
}

s32 level_is_page(s32 level)
{
    s32 playable = level_is_playable(level);
    s32 not = 0;

    if (!playable)
        not = 1;
    return not;
}

const u8 *level_get_name(s32 level)
{
    if (level_is_playable(level))
        return gLevelRecords[level - gFirstLevel].name;
    return gPageRecords[level].name;
}

s32 level_get_object_list(const struct LevelRecord *record)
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
    case 4:
        class = gGameMode.timeTrialClass;
        break;
    case 8:
        class = gGameMode.jiggyClass;
        break;
    default:
        class = -1;
        break;
    }
    switch (class) {
    case 0:
    case 1:
    case 2:
        return record->objectList;
    case 3:
        return record->objectList;
    default:
        return -1;
    }
}

s32 level_get_object_list_id(s32 level)
{
    if (level_is_playable(level))
        return level_get_object_list(&gLevelRecords[level - gFirstLevel]);
    return gPageRecords[level].objectList;
}

s32 level_get_waypoints(s32 level)
{
    if (level_is_playable(level))
        return gLevelRecords[level - gFirstLevel].waypoints;
    return gPageRecords[level].waypoints;
}

s32 level_get_camera_speed(s32 level)
{
    if (level_is_playable(level))
        return gLevelRecords[level - gFirstLevel].cameraSpeed;
    return 0;
}

s32 level_get_collision(s32 level)
{
    if (level_is_playable(level))
        return gLevelRecords[level - gFirstLevel].collision;
    return gPageRecords[level].collision;
}

const struct PageRecord *page_get_record(s32 page)
{
    return &gPageRecords[page];
}

const struct LevelRecord *level_get_record(s32 level)
{
    return &gLevelRecords[level - gFirstLevel];
}

s32 level_get_ceiling(s32 level)
{
    return gLevelRecords[level - gFirstLevel].ceiling;
}

static inline s32 cup_flag(s32 cup)
{
    return cup + 0x71;
}

static inline s32 cup_flag2(s32 cup, s32 class)
{
    return class * 4 + (cup + 0x71);
}

void cup_unlock(s32 cup, s32 class)
{
    s32 row = class * 4;
    s32 id = row + cup_flag(cup);

    if (unlock_flag_test(id))
        return;
    save_flag_set(id);
    gSaveData.noticeFlags |= NOTICE_CUP;
    if ((class == 0 && cup == 2) || (class != 0 && (cup == 1 || cup == 3)))
        gSaveData.noticeFlags |= NOTICE_SHOP;
}

void class_unlock(s32 class)
{
    s32 id = class + 0x6D;

    if (unlock_flag_test(id))
        return;
    save_flag_set(id);
    gSaveData.noticeFlags |= NOTICE_CUP;
    if (id != 0x70)
        gSaveData.noticeFlags |= NOTICE_SHOP;
    if (id == 0x6F) {
        if (unlock_flag_test(0x9E))
            save_flag_set(0xA8);
        if (unlock_flag_test(0x9E))
            save_flag_set(0xA9);
    }
}

/* flags: the modes an object is for; level: page or level number of the race */
s32 level_obj_in_mode(s32 flags, s32 mode)
{
    s32 mask = 0;

    switch (mode) {
    case 0x16 ... 0x2C:
    case 0x2E ... 0x33:
        mask = 0xFF7F;
        break;
    case 0x3B:
    case 0x3D:
        mask = 0x5D;
        break;
    case 3 ... 6:
    case 0x15:
    case 0x2D:
        mask = 0xFF1F;
        break;
    case 0x14:
    case 0x35:
        mask = 0xFF5F;
        break;
    case 0x13:
        mask = 8;
        break;
    case 0x34:
        mask = gLinkActive && gSaveData.linkWeapons == 0 ? 2 : 0x53;
        break;
    case 0x3F ... 0x44:
    case 0x48:
        mask = 2;
        break;
    }
    return mask & flags;
}

/* Always 0; made for another flag */
s32 level_obj_mode_flag4(s32 flags, s32 mode)
{
    s32 mask = 0;

    switch (mode) {
    case 3 ... 6:
    case 0x13 ... 0x35:
    case 0x3B:
    case 0x3D:
    case 0x3F ... 0x44:
    case 0x48:
        mask = 0;
        break;
    }
    return mask & flags;
}
#endif
