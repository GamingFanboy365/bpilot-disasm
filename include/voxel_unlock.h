#ifndef VOXEL_UNLOCK_H
#define VOXEL_UNLOCK_H

#include "types.h"

struct SaveData {
    u8 initialised;
    u8 loaded;
    u8 flags[22];               /* one bit per unlock id */
};

struct GameMode {
    u8 unk0[0xF4];
    u8 linkFlags[7];            /* own flags to send, by position in gLinkUnlockIds */
};

extern struct SaveData gSaveData;
extern struct GameMode gGameMode;
extern u8 gLinkUnlockFlags[7];   /* the same as gGameMode.linkFlags */
extern u8 gLinkActive;
extern const s32 gLinkUnlockIds[54];

void save_flags_clear(void);
s32 save_flag_test(s32 id);
void save_flag_set(s32 id);
void save_flag_clear(s32 id);
void link_flags_clear(void);
s32 link_unlock_get(s32 id);
s32 unlock_flag_test(s32 id);

#endif
