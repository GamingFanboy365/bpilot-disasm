/* Calls of the audio driver from Thumb code */
#include "types.h"

extern void audio_init(void);
extern void audio_vsync_asm(void);
extern void audio_asmprocess(void);
extern s32 music_current(void);
extern void music_play(s32 song);

void audio_init_veneer(void)
{
    audio_init();
}

void audio_vsync_veneer(void)
{
    audio_vsync_asm();
}

void audio_process_veneer(void)
{
    audio_asmprocess();
}

void music_play_if_new(s32 song)
{
    if (music_current() != song)
        music_play(song);
}
