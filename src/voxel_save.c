/* EEPROM access of the voxel prototype; the ghosts are not saved, their size is 0 */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"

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

#define EEPROM_4K 0x40
#define EEPROM_ERR_VERIFY 0x8000
#define EEPROM_ERR_80FF 0x80FF
#define EEPROM_ERR_TIMEOUT 0xC001

struct SaveHeader {
    u8 signature[6];
    u16 checksum;
};

extern const s32 gSaveDataSize;
extern const s32 gGhostDataSize;
extern const u8 gSaveMagic[];
extern u8 *gSaveBuf;
extern u32 gSaveStatus[];

extern s32 strcmp(const u8 *a, const u8 *b);
extern void save_irq_off(void);
extern void save_irq_on(void);
extern u16 save_checksum(void *image);
extern u16 ghost_checksum(void *image);
extern void wait_20_vbl(void);
extern s32 eeprom_write_block(const u8 *src, s32 size, u16 block);
extern s32 eeprom_read_block(u8 *dst, s32 size, u16 block);
extern u16 IdentifyEeprom(u16 kbit);
extern u16 eeprom_program_verify(u16 block, const u8 *src);
extern u16 ReadEepromDword(u16 block, u8 *dst);

s32 save_write(void *image)
{
    s32 blocks, result;

    save_irq_off();
    blocks = gGhostDataSize;
    blocks = EEPROM_BLOCKS(blocks);
    ((struct SaveHeader *)image)->checksum = save_checksum(image);
    result = eeprom_write_block(image, gSaveDataSize, blocks * 3);
    wait_20_vbl();
    save_irq_on();
    return result;
}

s32 ghost_save(void *ghost, s32 slot)
{
    s32 blocks, result;

    save_irq_off();
    blocks = gGhostDataSize;
    blocks = EEPROM_BLOCKS(blocks);
    ((struct SaveHeader *)ghost)->checksum = ghost_checksum(ghost);
    result = eeprom_write_block(ghost, gGhostDataSize, blocks * slot);
    wait_20_vbl();
    save_irq_on();
    return result;
}

void save_buf_alloc(void)
{
    s32 blocks = EEPROM_BLOCKS(gSaveDataSize);

    gSaveBuf = heap_alloc(blocks * 8, 0x0A);
}

u16 ghost_checksum(void *image)
{
    u16 *p = (u16 *)((u8 *)image + sizeof(struct SaveHeader));
    s32 n = (gGhostDataSize - (s32)sizeof(struct SaveHeader)) >> 1;
    u16 sum = 0;
    s32 i;

    for (i = 0; i < n; i++)
        sum += *p++;
    return sum;
}

/* Writes the pointer and what follows it instead of the buffer; the caller has the save cleared */
s32 save_erase(void)
{
    s32 slot = 0;
    s32 blocks, words, i, result;
    u32 *p;
    u32 fill;

    save_irq_off();
    blocks = gGhostDataSize;
    blocks = EEPROM_BLOCKS(blocks);
    p = (u32 *)gSaveBuf;
    fill = 0xEEEEEEEE;
    words = EEPROM_BLOCKS(gSaveDataSize) * 2;
    for (i = 0; i < words; i++)
        *p++ = fill;
    result = eeprom_write_block((u8 *)&gSaveBuf, gSaveDataSize, blocks * 3);
    save_irq_on();
    gSaveStatus[slot] = SAVE_ERASED;
    return result;
}

#endif
