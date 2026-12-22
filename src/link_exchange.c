/* Link cable: the exchange of the keys */
#include "link.h"

#ifdef VERSION_PROTO
struct Rle16 {
    u16 *data;
    s32 size;
    s32 writePos;
    s32 readPos;
    s32 readCount;
};

extern s32 gLinkGameUnk;
extern struct Rle16 gLinkRecordKeys1[LINK_PLAYERS];
extern struct Rle16 gLinkRecordKeys2[LINK_PLAYERS];
extern void rle16_put(struct Rle16 *rle, s32 value);
#endif

/* Sends the own keys, stores those of all players. The loop runs once; without it the compiler orders the first
   instructions in another way */
void link_keys_exchange(s32 count)
{
    s16 got;
    s32 any, i;

    while (1) {
        link_send(&gKeysHeld);
        any = 0;
        for (i = 0; i < count; i++) {
            link_recv(&got, 2, i);
            gKeysHeld.playerPressed[i] = (got ^ gKeysHeld.playerHeld[i]) & got;
            gKeysHeld.playerHeld[i] = got;
            any |= got;
        }
        gKeysHeld.anyPressed = any & ~gKeysHeld.anyHeld;
        gKeysHeld.anyHeld = any;
#ifdef VERSION_PROTO            /* records the keys of the game */
        if (gLinkGameUnk) {
            for (i = 0; i < LINK_PLAYERS; i++) {
                rle16_put(&gLinkRecordKeys1[i], gKeysHeld.playerPressed[i]);
                rle16_put(&gLinkRecordKeys2[i], gKeysHeld.playerHeld[i]);
            }
        }
#endif
        break;
    }
}
