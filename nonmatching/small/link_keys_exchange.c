#include "link.h"
void link_keys_exchange(s32 count)
{
    s16 got;
    s32 any = 0;
    s32 i;

    link_send(&gKeysHeld);
    for (i = 0; i < count; i++) {
        link_recv(&got, 2, i);
        gKeysHeld.playerPressed[i] = (got ^ gKeysHeld.playerHeld[i]) & got;
        gKeysHeld.playerHeld[i] = got;
        any |= (s16)got;
    }
    gKeysHeld.anyPressed = any & ~gKeysHeld.anyHeld;
    gKeysHeld.anyHeld = any;
}
