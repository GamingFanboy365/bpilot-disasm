/* The box with the text of a speech */
#include "types.h"

struct DialogText {
    u8 unk0[8];
    s32 x;
    s32 y;
    u8 unk10[0x10];
    s32 text;                   /* 0x20 */
    u8 unk24[4];
    s32 font;
};

struct Dialog {
    u8 unk0[0xC];
    s32 x;
    s32 y;
    s32 width;
    s32 height;
    struct DialogText *text;    /* 0x1C */
};

struct SpeechBox {
    struct Dialog *dialog;
    s32 voice;
    s32 speaker;
    s32 voiceDelay;
    s32 lastSound;
};

extern struct Dialog *dialog_create(s32 text, s32 x, s32 y, s32 width, s32 height, s32 a5, s32 a6);
extern void text_center_in_box(s32 font, s32 text, s32 x, s32 width, s32 y, s32 height, s32 *textX, s32 *textY);

void speech_box_place(struct SpeechBox *box)
{
    struct Dialog *dialog = box->dialog;
    s32 x, y;

    text_center_in_box(dialog->text->font, dialog->text->text, dialog->x, dialog->width, dialog->y, dialog->height, &x, &y);
    dialog->text->x = x;
    dialog->text->y = y;
}

void speech_box_create(struct SpeechBox *box, s32 a1, s32 text, s32 a3)
{
    box->speaker = a1;
    box->dialog = dialog_create(text, 8, 232, 80, 152, 0, a3);
#ifndef VERSION_PROTO
    box->voiceDelay = 0;
    box->lastSound = -1;
#endif
    speech_box_place(box);
}
