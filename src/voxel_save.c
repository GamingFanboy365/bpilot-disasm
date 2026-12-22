/* EEPROM access of the voxel prototype; the ghosts are not saved, their size is 0 */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"

#define EEPROM_BLOCKS(size) (((size) + 7) >> 3)

enum SaveStatus {
    SAVE_OK,
    SAVE_BAD_SIGNATURE,
    SAVE_NO_EEPROM = 3,
    SAVE_BAD_CHECKSUM,
    SAVE_WRITE_FAILED,
    SAVE_ERASED,
    EEPROM_OK_READ,
    EEPROM_OK_WRITE,
    SAVE_UNKNOWN = 0xFF
};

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
extern enum SaveStatus gSaveStatus[];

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

s32 save_validate(void)
{
    u8 *image;
    u32 i;

    switch (gSaveStatus[0]) {
    case 0:
    case SAVE_BAD_SIGNATURE:
    case SAVE_BAD_CHECKSUM:
    case SAVE_WRITE_FAILED:
    case SAVE_ERASED:
    case EEPROM_OK_WRITE:
    case SAVE_UNKNOWN:
        return SAVE_OK;
    case EEPROM_OK_READ:
        image = gSaveBuf;
        if (strcmp(image, gSaveMagic)) {
            for (i = 0; i < 5; i++) {
                if (image[i] != 0xEE)
                    return SAVE_BAD_SIGNATURE;
            }
            return SAVE_ERASED;
        }
        if (save_checksum(image) != ((struct SaveHeader *)image)->checksum)
            return SAVE_BAD_CHECKSUM;
        break;
    case SAVE_NO_EEPROM:
        return SAVE_NO_EEPROM;
    }
    return SAVE_OK;
}

s32 eeprom_write_block(const u8 *src, s32 size, u16 block)
{
    s32 i, n;
    s32 error;

    IdentifyEeprom(EEPROM_4K);
    n = EEPROM_BLOCKS(size);
    for (i = 0; i < n; i++) {
        error = eeprom_program_verify(block + i, src + i * 8);
        if (error) {
            switch (error) {
            case EEPROM_ERR_TIMEOUT:
                return SAVE_NO_EEPROM;
            case EEPROM_ERR_VERIFY:
                return SAVE_WRITE_FAILED;
            case EEPROM_ERR_80FF:
                break;
            }
        }
    }
    return EEPROM_OK_WRITE;
}

s32 eeprom_read_block(u8 *dst, s32 size, u16 block)
{
    s32 i, n;
    u32 error;
    u8 *p = dst;

    IdentifyEeprom(EEPROM_4K);
    n = EEPROM_BLOCKS(size);
    for (i = 0; i < n; i++) {
        p = dst + i * 8;
        error = ReadEepromDword(block + i, dst + i * 8);
        if (!error)
            continue;
        switch (error) {
        case EEPROM_ERR_80FF:
            break;
        case EEPROM_ERR_TIMEOUT:
            return SAVE_NO_EEPROM;
        }
    }
    return EEPROM_OK_READ;
}
#endif
