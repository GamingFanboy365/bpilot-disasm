#ifndef IDS_H
#define IDS_H

/* Numbers of the release that are others in the September 2004 prototype */
#ifdef VERSION_PROTO
/* unlock flags from 0x98 on */
#define UNLOCK_ID(n) ((n) - 1)
/* sprites below 0x6D: it does not have 0x10, 0x4F-0x51 and 0x56-0x58 */
#define SPRITE_ID(n) ((n) - ((n) > 0x58 ? 7 : (n) > 0x51 ? 4 : (n) > 0x10))
#define CUE_WIPE_OPEN 6         /* Fe.soundCue */
#define CUE_WIPE_CLOSE 7
#define ROSETTES 9
#define TROPHY_GOLD 20          /* Save.trophies */
#else
#define UNLOCK_ID(n) (n)
#define SPRITE_ID(n) (n)
#define CUE_WIPE_OPEN 5
#define CUE_WIPE_CLOSE 6
#define ROSETTES 10
#define TROPHY_GOLD 19
#endif
#define LAST_UNLOCK_FLAG UNLOCK_ID(0xAC)
#define TROPHY_SILVER (TROPHY_GOLD + 1)
#define TROPHY_BRONZE (TROPHY_GOLD + 2)
#define TROPHY_NONE (TROPHY_GOLD + 3)

#endif
