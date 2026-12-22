#ifndef ACT_PAUSE_H
#define ACT_PAUSE_H

/* The pause menu */
#include "types.h"

struct PauseState {
    /* 00 */ u32 state;         /* 0 menu, 3 restart confirmed, 4 quit confirmed */
    /* 04 */ u32 prevState;
    /* 08 */ s32 choice;        /* of a question: 0 yes, 1 no */
};

extern struct PauseState gPauseState;

void pause_player_set(s32 player);
s32 pause_player_get(void);

#endif
