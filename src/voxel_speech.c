/* The box with the text of a speech, with its voices */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_sprite.h"
#include "voxel_text.h"

struct SpeechBox {
    struct TextBox *box;
    s32 voice;                  /* sound handle, -1 none */
    s32 speaker;
};

struct LinkKeys {
    u16 held;
    u16 pressed;
    u8 unk4[0x1A];
    u16 playerHeld[4];
    u16 playerPressed[4];
};

#define gLinkKeys (*(struct LinkKeys *)&gJoyHeld)
#define KEY_START 8
#define REG_BLDALPHA_RAM (*(u16 *)0x04000052)

extern struct TextBox *dialog_create(s32 text, s32 left, s32 top, s32 right, s32 bottom, s32 a5, s32 a6);
extern void speech_box_place(struct SpeechBox *speech);
extern s32 snd_is_playing(s32 handle);
extern s32 snd_play(s32 id, s32 volume, s32 pitch);
extern s32 rand(s32 n);

void speech_box_create(struct SpeechBox *speech, s32 speaker, s32 text, s32 font)
{
    speech->speaker = speaker;
    speech->box = dialog_create(text, 8, 232, 80, 152, 1, font);
    speech_box_place(speech);
}

/* One of the noises of the speaker, when the last one is over */
void speech_voice_play(struct SpeechBox *speech)
{
    if (snd_is_playing(speech->voice))
        return;
    switch (speech->speaker) {
    case 0:
        speech->voice = snd_play(rand(3) + 31, 200, 0xC000);
        break;
    case 2:
        speech->voice = snd_play(rand(4) + 54, 200, 0x10000);
        break;
    case 3:
        speech->voice = snd_play(rand(2) + 51, 200, 0x10000);
        break;
    case 1:
        speech->voice = snd_play(rand(4) + 34, 200, 0x10000);
        break;
    default:
        speech->voice = -1;
        break;
    }
}

/* 1: the speech is over. START ends it at once; the text is then gone when pageDone is read */
s32 speech_text_update(struct SpeechBox *speech, s32 fadeIn, s32 fadeOut)
{
    struct TextBox *box = speech->box;
    s32 done;
    u16 keys;

    box->changed = 0;
    if (box->oldState != box->state) {
        box->changed = 1;
        box->oldState = box->state;
    }
    switch (box->state) {
    case 0:
        if (fadeIn) {
            if (gFrameCount & 1) {
                u32 eva = box->blend;

                eva &= 0x1F;
                if (eva == 8) {
                    box->state = 1;
                } else {
                    eva++;
                    box->blend = (16 - eva) << 8 | eva;
                    REG_BLDALPHA = box->blend;
                }
            }
        } else {
            box->state = 1;
        }
        break;
    case 1:
        done = 0;
        if (gLinkActive)
            keys = gLinkKeys.playerPressed[0];
        else
            keys = gJoyHeld.pressed;
        if (textobj_update(box->text, keys)) {
            box->text = NULL;
            done = 1;
        } else if (box->text->spr == NULL) {
            speech_box_place(speech);
        }
        if (keys & KEY_START) {
            if (box->text) {
                if (box->text->spr) {
                    sprite_free_p(box->text->spr);
                    box->text->spr = NULL;
                }
                textobj_free(box->text);
                box->text = NULL;
            }
            done = 1;
        }
        if (!box->text->pageDone)
            speech_voice_play(speech);
        if (done) {
            if (fadeOut) {
                box->state = 2;
            } else {
                speech->box = NULL;
                return 1;
            }
        }
        break;
    case 2:
        if (gFrameCount & 1) {
            u32 eva = REG_BLDALPHA_RAM;

            eva &= 0x1F;
            if (eva == 0) {
                win_erase(box->frame);
                heap_free(box);
                speech->box = NULL;
                return 1;
            }
            eva--;
            box->blend = (16 - eva) << 8 | eva;
            REG_BLDALPHA = box->blend;
        }
        break;
    }
    return 0;
}
#endif
