/* EEPROM access: the save image with signature and checksum, and what is left of ghost saves */
#include "gba.h"
#include "heap.h"

#define EEPROM_BLOCKS(size) (((size) + 7) >> 3)
#define EEPROM_OK_WRITE 8
#define EEPROM_OK_READ 7

/* gSaveStatus */
#define SAVE_OK 0
#define SAVE_BAD_SIGNATURE 1
#define SAVE_NO_EEPROM 3
#define SAVE_BAD_CHECKSUM 4
#define SAVE_WRITE_FAILED 5
#define SAVE_ERASED 6

struct SaveHeader {
    u8 signature[6];
    u16 checksum;
};

extern s32 gSaveDataSize;          /* both in the ROM */
extern s32 gGhostSaveSize;         /* 0 */
extern const u8 gSaveMagic[];
extern u8 *gSaveBuf;
extern s32 gSaveStatus;
extern s16 gMusicPauseCount;
extern u16 gSaveBusy;

extern s32 strcmp(const u8 *a, const u8 *b);
extern u8 *strcpy_w(u8 *dst, u32 dstFlags, const u8 *src, u32 srcFlags);
extern void wait_vbl(void);
extern void audio_hw_stop(void);
/* Rounded up to blocks of 8 bytes; both return a value of gSaveStatus, or EEPROM_OK_* */
extern s32 eeprom_write_block(const u8 *src, s32 size, u16 block);
extern s32 eeprom_read_block(u8 *dst, s32 size, u16 block);

void save_buf_clear(void)
{
    u8 *p = gSaveBuf;
    s32 size = gSaveDataSize;
    s32 i;

    for (i = 0; i < size; i++)
        *p++ = 0xEE;
    for (i = 0; i < 6; i++)
        gSaveBuf[i] = 0;
    strcpy_w(gSaveBuf, 0, gSaveMagic, 0);
}

void save_irq_off(void)
{
    REG_IME = 0;
    gMusicPauseCount = 0x7FFF;
    gSaveBusy = 1;
    wait_vbl();
    audio_hw_stop();
}

void save_irq_on(void)
{
    gMusicPauseCount = 3;
    gSaveBusy = 0;
    REG_IME = 1;
}

u16 save_checksum(void *image)
{
    u16 *p = (u16 *)((u8 *)image + sizeof(struct SaveHeader));
    s32 n = (gSaveDataSize - (s32)sizeof(struct SaveHeader)) >> 1;
    u16 sum = 0;
    s32 i;

    for (i = 0; i < n; i++)
        sum += *p++;
    return sum;
}

s32 save_validate(void)
{
    u8 *image;
    u32 i;

    if (gSaveStatus == SAVE_NO_EEPROM)
        return SAVE_NO_EEPROM;
    if (gSaveStatus == EEPROM_OK_READ) {
        image = gSaveBuf;
        if (strcmp(image, gSaveMagic)) {
            for (i = 0; i < 5; i++)
                if (image[i] != 0xEE)
                    return SAVE_BAD_SIGNATURE;
            return SAVE_ERASED;
        }
        if (((struct SaveHeader *)image)->checksum != save_checksum(image))
            return SAVE_BAD_CHECKSUM;
    }
    return SAVE_OK;
}

void save_check(void)
{
    gSaveStatus = save_validate();
}

void wait_20_vbl(void)
{
    s32 i;

    for (i = 0; i < 20; i++)
        wait_vbl();
}

u16 ghost_checksum(void *image)
{
    u16 *p = (u16 *)((u8 *)image + sizeof(struct SaveHeader));
    s32 n = (gGhostSaveSize - (s32)sizeof(struct SaveHeader)) >> 1;
    u16 sum = 0;
    s32 i;

    for (i = 0; i < n; i++)
        sum += *p++;
    return sum;
}

void save_buf_alloc(void)
{
    s32 blocks = gSaveDataSize;

    blocks = EEPROM_BLOCKS(blocks);
    gSaveBuf = mem_alloc(blocks * 8, MEM_LOCKED | MEM_CLEAR);
}

/* Writes the pointer and what follows it instead of the buffer, but nothing calls this */
s32 save_erase(void)
{
    s32 n, words, i;
    u32 *p;
    u32 fill;

    save_irq_off();
    n = gGhostSaveSize;
    n = EEPROM_BLOCKS(n);
    p = (u32 *)gSaveBuf;
    fill = 0xEEEEEEEE;
    words = EEPROM_BLOCKS(gSaveDataSize) * 2;
    for (i = 0; i < words; i++)
        *p++ = fill;
    n = eeprom_write_block((u8 *)&gSaveBuf, gSaveDataSize, n * 3);
    save_irq_on();
    gSaveStatus = SAVE_ERASED;
    return n;
}

/* The ghosts would be stored in front of the save data */
s32 ghost_save(void *image, s32 slot)
{
    s32 blocks, result;

    save_irq_off();
    blocks = gGhostSaveSize;
    blocks = EEPROM_BLOCKS(blocks);
    ((struct SaveHeader *)image)->checksum = ghost_checksum(image);
    result = eeprom_write_block(image, gGhostSaveSize, blocks * slot);
    wait_20_vbl();
    save_irq_on();
    return result;
}

s32 save_write(void *image)
{
    s32 ghost, result;

    save_irq_off();
    ghost = gGhostSaveSize;
    ghost = EEPROM_BLOCKS(ghost);
    ((struct SaveHeader *)image)->checksum = save_checksum(image);
    result = eeprom_write_block(image, gSaveDataSize, ghost * 3);
    wait_20_vbl();
    save_irq_on();
    return result;
}

void save_read(void)
{
    save_irq_off();
    gSaveStatus = eeprom_read_block(gSaveBuf, gSaveDataSize, 0);
    save_irq_on();
}
