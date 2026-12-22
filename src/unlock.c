/* Unlock flags of the save data and of a link game */
#include "types.h"
#include "unlock.h"

void unlock_flags_clear(void)
{
    s32 i;

    for (i = 0; i < 22; i++)
        gSave.flags[i] = 0;
}

s32 unlock_flag_get(s32 id)
{
    return gSave.flags[(u32)id >> 3] & (1 << (id & 7));
}

void unlock_flag_set(s32 id)
{
    gSave.flags[(u32)id >> 3] |= 1 << (id & 7);
}

void unlock_flag_clear(s32 id)
{
    gSave.flags[(u32)id >> 3] &= ~(1 << (id & 7));
}

void link_flags_clear(void)
{
    s32 i;

    for (i = 0; i < 9; i++)
        gGameMode.linkFlags[i] = 0;
}

void link_flags_or(u8 *flags)
{
    u32 i;

    for (i = 0; i < 9; i++)
        gGameMode.linkFlags[i] |= flags[i];
}

void link_flags_and(u8 *flags)
{
    u32 i;

    for (i = 0; i < 9; i++)
        gGameMode.linkFlags[i] &= flags[i];
}

s32 link_unlock_get(s32 id)
{
    s32 i;

    for (i = 0; (u32)i < 66; i++)
        if (gLinkUnlockIds[i] == id)
            return gGameMode.linkFlags[i / 8] & (1 << (i & 7));
    return 0;
}

/* Own flags, in the order of gLinkUnlockIds */
void link_flags_pack(void)
{
    s32 i;

    link_flags_clear();
    for (i = 0; (u32)i < 66; i++)
        if (unlock_flag_get(gLinkUnlockIds[i]))
            gGameMode.linkFlags[i / 8] |= 1 << (i & 7);
}

s32 is_unlocked(s32 id)
{
    if (gLinkMode)
        return link_unlock_get(id);
    return unlock_flag_get(id);
}
