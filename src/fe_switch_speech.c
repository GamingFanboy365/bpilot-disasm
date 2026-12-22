/* The box with the text of a speech, and the voice of the speaker */
#include "gba.h"
#include "textbox.h"

struct Keys {
    vu16 held;
    vu16 pressed;
    u8 unk4[0x1A];
    u16 playerHeld[4];          /* 0x1E */
    u16 playerPressed[4];       /* 0x26 */
};

struct SpeechBox {
    struct TextBox *dialog;
    s32 voice;                  /* handle of the sound */
    s32 speaker;
    s32 voiceDelay;
    s32 lastSound;
};

extern struct Keys gKeysHeld;
extern u8 gLinkMode;
extern u32 gFrameCounter;

extern s32 rand(s32 n);
extern s32 rand_range(s32 lo, s32 hi);
extern s32 snd_play(s32 sound, s32 volume, s32 pitch);
extern s32 snd_is_playing(s32 handle);
extern void audio_halt_fx(s32 handle);
extern void speech_box_place(struct SpeechBox *box);
extern void spr_free_p(struct Sprite *spr);
extern s32 mem_free(void *p);

/* Returns 1 when the speech is over; with fadeOut the box is gone then, too */
s32 speech_box_update(struct SpeechBox *box, s32 fadeIn, s32 fadeOut)
{
    struct TextBox *dialog = box->dialog;
    s32 level;
    s32 done;
#ifndef VERSION_PROTO
    s32 sound;
    s32 lo, hi;
#endif
    u16 keys;

    dialog->changed = 0;
    if (dialog->oldState != dialog->state) {
        dialog->changed = 1;
        dialog->oldState = dialog->state;
    }
    switch (dialog->state) {
    case 0:
        if (fadeIn) {
            if (gFrameCounter & 1) {
                level = dialog->blend & 0x1F;
                if (level == 8) {
                    dialog->state = 1;
                } else {
                    level++;
                    dialog->blend = ((16 - level) << 8) | level;
                    REG_BLDALPHA = dialog->blend;
                }
            }
        } else {
            dialog->state = 1;
        }
        break;
    case 1:
        done = 0;
        if (gLinkMode)
            keys = gKeysHeld.playerPressed[0];
        else
            keys = gKeysHeld.pressed;
        if (TEXTOBJ_UPDATE(dialog->text, keys, 0)) {
            dialog->text = NULL;
            done = 1;
        } else if (dialog->text->spr == NULL) {
            speech_box_place(box);
        }
        if (keys & 8) {
            if (dialog->text) {
                if (dialog->text->spr) {
                    spr_free_p(dialog->text->spr);
                    dialog->text->spr = NULL;
                }
                textbox_free(dialog->text);
                dialog->text = NULL;
            }
            done = 1;
        }
        /* reads from address 1 when the text is gone */
#ifdef VERSION_PROTO
        if (!dialog->text->pageDone && !snd_is_playing(box->voice)) {
            switch (box->speaker) {
            case 0:
                box->voice = snd_play(rand(3) + 0x10F, 200, 0xC000);
                break;
            case 1:
                box->voice = snd_play(rand(4) + 0x112, 200, 0x10000);
                break;
            case 3:
                box->voice = snd_play(rand(2) + 0x122, 200, 0x10000);
                break;
            case 2:
                box->voice = snd_play(rand(4) + 0x125, 200, 0x10000);
                break;
            default:
                box->voice = -1;
                break;
            }
        }
#else
        if (!dialog->text->pageDone) {
            if (box->voiceDelay) {
                box->voiceDelay--;
            } else {
                audio_halt_fx(box->voice);
                sound = box->lastSound;
                switch (box->speaker) {
                case 1:
                    box->voiceDelay = rand_range(15, 35);
                    while (box->lastSound == sound)
                        sound = rand(4) + 0x112;
                    box->lastSound = sound;
                    lo = 0xF800;
                    hi = 0x11000;
                    break;
                case 2:
                case 3:
                    box->voiceDelay = rand_range(15, 35);
                    while (box->lastSound == sound)
                        sound = rand(3) + 0x125;
                    box->lastSound = sound;
                    lo = 0xF800;
                    hi = 0x11000;
                    break;
                case 0:
                    box->voiceDelay = rand_range(10, 30);
                    while (box->lastSound == sound)
                        sound = rand(3) + 0x10F;
                    box->lastSound = sound;
                    lo = 0xF800;
                    hi = 0x11000;
                    break;
                case 4:
                    box->voiceDelay = rand_range(15, 30);
                    sound = 0x136;
                    box->lastSound = sound;
                    lo = 0xF000;
                    hi = 0x12000;
                    break;
                default:
                    box->voice = -1;
                    lo = 0x10000;
                    hi = 0x10000;
                    break;
                }
                box->voice = snd_play(sound, 200, rand_range(lo, hi));
            }
        }
#endif
        if (done) {
            if (fadeOut) {
                dialog->state = 2;
            } else {
                box->dialog = NULL;
                return 1;
            }
        }
        break;
    case 2:
        if (gFrameCounter & 1) {
            s32 level = *(u16 *)0x04000052;

            level &= 0x1F;
            if (level == 0) {
                win_erase(dialog->frame);
                mem_free(dialog);
                box->dialog = NULL;
                return 1;
            }
            level--;
            dialog->blend = ((16 - level) << 8) | level;
            REG_BLDALPHA = dialog->blend;
        }
        break;
    }
    return 0;
}
