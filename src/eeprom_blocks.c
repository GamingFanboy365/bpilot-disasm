/* EEPROM access: whole blocks of 8 bytes */
#include "types.h"

#define EEPROM_4K 4
#define EEPROM_BLOCKS(size) (((size) + 7) >> 3)
#define EEPROM_ERR_VERIFY 0x8000
#define EEPROM_ERR_80FF 0x80FF
#define EEPROM_ERR_TIMEOUT 0xC001

/* gSaveStatus */
#define SAVE_NO_EEPROM 3
#define SAVE_WRITE_FAILED 5
#define EEPROM_OK_READ 7
#define EEPROM_OK_WRITE 8

extern u16 IdentifyEeprom(u16 kbit);
extern u16 eeprom_program_verify(u16 block, const u8 *src);
extern u16 ReadEepromDword(u16 block, u8 *dst);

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
            case EEPROM_ERR_80FF:
                continue;
            case EEPROM_ERR_VERIFY:
                return SAVE_WRITE_FAILED;
            case EEPROM_ERR_TIMEOUT:
                return SAVE_NO_EEPROM;
            }
        }
    }
    return EEPROM_OK_WRITE;
}

s32 eeprom_read_block(u8 *dst, s32 size, u16 block)
{
    s32 i, n;
    s32 error;

    IdentifyEeprom(EEPROM_4K);
    n = EEPROM_BLOCKS(size);
    for (i = 0; i < n; i++) {
        error = ReadEepromDword(block + i, dst + i * 8);
        if (error) {
            if (error == EEPROM_ERR_80FF)
                continue;
            if (error == EEPROM_ERR_TIMEOUT)
                return SAVE_NO_EEPROM;
        }
    }
    return EEPROM_OK_READ;
}
