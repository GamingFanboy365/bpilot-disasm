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
#endif
