#ifndef UNLOCK_H
#define UNLOCK_H

#include "types.h"

struct SaveData {
    u8 initialised;
    u8 loaded;
    u8 flags[22];               /* one bit per unlock id */
};

struct GameMode {
    u8 unk0[0xE4];
    u8 linkFlags[9];            /* flags that any of the linked players has, by position in gLinkUnlockIds */
};

extern struct SaveData gSave;
extern struct GameMode gGameMode;
extern u8 gLinkMode;
extern const s32 gLinkUnlockIds[66];

void unlock_flags_clear(void);
s32 unlock_flag_get(s32 id);
void unlock_flag_set(s32 id);
void unlock_flag_clear(s32 id);
void link_flags_clear(void);
s32 link_unlock_get(s32 id);
s32 is_unlocked(s32 id);

#endif
