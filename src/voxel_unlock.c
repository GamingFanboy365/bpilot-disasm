/* Unlock flags of the save data and of a link game */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_unlock.h"

void save_flags_clear(void)
{
    s32 i;

    for (i = 0; i < 22; i++)
        gSaveData.flags[i] = 0;
}

s32 save_flag_test(s32 id)
{
    return gSaveData.flags[(u32)id >> 3] & (1 << (id & 7));
}

void save_flag_set(s32 id)
{
    gSaveData.flags[(u32)id >> 3] |= 1 << (id & 7);
}

void save_flag_clear(s32 id)
{
    gSaveData.flags[(u32)id >> 3] &= ~(1 << (id & 7));
}

void link_flags_clear(void)
{
    s32 i;

    for (i = 0; (u32)i < sizeof(gLinkUnlockFlags); i++)
        gLinkUnlockFlags[i] = 0;
}

void link_flags_or(u8 *flags)
{
    u32 i;

    for (i = 0; i < 7; i++)
        gGameMode.linkFlags[i] |= flags[i];
}

void link_flags_and(u8 *flags)
{
    u32 i;

    for (i = 0; i < 7; i++)
        gGameMode.linkFlags[i] &= flags[i];
}

s32 link_unlock_get(s32 id)
{
    s32 i;

    for (i = 0; (u32)i < 54; i++)
        if (gLinkUnlockIds[i] == id)
            return gGameMode.linkFlags[i / 8] & (1 << (i & 7));
    return 0;
}

/* Own flags, in the order of gLinkUnlockIds */
void link_flags_pack(void)
{
    s32 i;

    link_flags_clear();
    for (i = 0; (u32)i < 54; i++)
        if (save_flag_test(gLinkUnlockIds[i]))
            gGameMode.linkFlags[i / 8] |= 1 << (i & 7);
}

s32 unlock_flag_test(s32 id)
{
    if (gLinkActive)
        return link_unlock_get(id);
    return save_flag_test(id);
}

#endif
