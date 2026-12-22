/* The credits: a script of texts and courses to fly over */
#include "frontend.h"
#include "link.h"
#include "scene.h"

struct CreditsStep {
    u16 command;
    s32 args[4];
};
extern const struct CreditsStep gCreditsScript[];
extern void credits_bg2_shift(void);
extern void credits_end(void);

void credits_script_update(void)
{
    const struct CreditsStep *step;
    s32 next = 0;

    credits_bg2_shift();
    if (gKeysHeld.held & 9) {
        credits_end();
        return;
    }
    switch (gGameMode.unkF6) {
    case 0:
        if (gGameMode.unkF4)
            gGameMode.unkF4--;
        else
            next = 1;
        break;
    case 1:
        gScene->brightness += 8;
        if ((s16)gScene->brightness > 0xFF) {
            gScene->brightness = 0x100;
            gGameMode.unkF6 = 2;
        }
        spr_set_pos(gGameMode.unkEE, gGameMode.unkF0, gGameMode.unkF2, 0);
        break;
    case 2:
        if (gGameMode.unkF4)
            gGameMode.unkF4--;
        else
            gGameMode.unkF6 = 3;
        spr_set_pos(gGameMode.unkEE, gGameMode.unkF0, gGameMode.unkF2, 0);
        break;
    case 3:
        gScene->brightness -= 8;
        if ((s16)gScene->brightness <= 0) {
            gScene->brightness = 0;
            gGameMode.unkF6 = 0;
        }
        spr_set_pos(gGameMode.unkEE, gGameMode.unkF0, gGameMode.unkF2, 0);
        break;
    }
    if (next) {
        step = &gCreditsScript[gGameMode.unkF8];
        switch (step->command) {
        case 0:
            break;
        case 1:
            gGameMode.unkF6 = 0;
            gGameMode.unkF4 = step->args[0];
            break;
        case 5:
            credits_end();
            break;
        case 3:
            gScene->brightness = 0;
            gGameMode.unkF6 = 1;
            gGameMode.unkEE = text_sprite_create(step->args[0], 1);
            spr_set_layer(gGameMode.unkEE, 0, 0);
            spr_set_pos(gGameMode.unkEE, 0, 0, 0x40);
            gGameMode.unkF0 = step->args[1] - gTextWidth / 2;
            gGameMode.unkF2 = step->args[2] - gTextHeight / 2;
            gGameMode.unkF4 = step->args[3];
            gScene->flags |= 0x10;
            break;
        case 2:
            gGameMode.unkF6 = 0;
            gGameMode.unkF4 = 0;
            gGameMode.creditsShift ^= 1;
            break;
        case 4:
            gScene->exit = 2;
            gCoursePage = step->args[0];
            if (step->args[1])
                gGameMode.creditsShiftChange = 1;
            gScene->flags &= ~0x10;
            gScene->brightness = 0x100;
            scene_set_state(5);
            break;
        }
        gGameMode.unkF8++;
    }
}
