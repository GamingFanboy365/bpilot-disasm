/* Front end: the larger parts of the selection screens */
#include "fe_big.h"

struct TrophyItem {
    s32 sprite;
    s32 x;
    s32 y;
    s32 anim;
    s32 speed;
#ifndef VERSION_PROTO
    s32 textLine;
#endif
};

extern const struct TrophyItem gTrophyItems[10];
extern const s32 gCharSelectSprites[];
extern const s32 gCupTrophyFlags[8];
extern const s32 gGpCupPairs[8];
extern const s32 gCupOpponentLoops[8];
extern const s32 gCupOpponentLoopsWon[8];
extern const s32 gCupEmblemSprites[8];
extern const s8 gBossBySlot[8];

/* The boss of the cup and the trophy or the emblem next to the cups */
void cupsel_highlight_update(s32 cup)
{
    struct FeItem *boss;
    struct FeButton *trophy;
    s32 class, n;

    text_sprite_wave_off(gFe->cupRows[cup].name.sprite);
    if (gFe->cupOpponentShown) {
        class = 0;
        if (fe_get_mode_class() == 1)
            class = 1;
        boss = &gFe->cupPictures[1].text;
        if (spr_res_is_compressed(gCharSelectSprites[gBossBySlot[gGameMode.cup * 2 + class]])
            && !spr_res_is_loaded(gCharSelectSprites[gBossBySlot[gGameMode.cup * 2 + class]]))
            spr_res_load(gCharSelectSprites[gBossBySlot[gGameMode.cup * 2 + class]]);
        boss->sprite = spr_create(gCharSelectSprites[gBossBySlot[gGameMode.cup * 2 + class]]);
        spr_set_layer(boss->sprite, 25, 1);
        trophy = &gFe->cupPictures[0];
        if (is_unlocked(gCupTrophyFlags[gGameMode.cup * 2 + fe_get_mode_class()])) {
            n = gGpCupPairs[gGameMode.cup * 2 + gGameMode.gpClass];
            if (spr_res_is_compressed(gTrophyItems[n].sprite) && !spr_res_is_loaded(gTrophyItems[n].sprite))
                spr_res_load(gTrophyItems[n].sprite);
            trophy->text.sprite = spr_create(gTrophyItems[n].sprite);
            spr_set_palette(trophy->text.sprite, gSave.trophies[n]);
            spr_set_anim(boss->sprite, 2, 0);
            gFe->cupOpponentSpeed = 0x28;
            gFe->cupOpponentLoop = gCupOpponentLoopsWon[gGameMode.cup * 2 + class];
        } else {
            trophy->text.sprite = spr_create(gCupEmblemSprites[gGameMode.cup * 2 + class]);
            spr_set_anim(boss->sprite, 0, 0);
            gFe->cupOpponentSpeed = 0x60;
            gFe->cupOpponentLoop = gCupOpponentLoops[gGameMode.cup * 2 + class];
        }
        spr_set_layer(trophy->text.sprite, 25, 1);
    }
}
