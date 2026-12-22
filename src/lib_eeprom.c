/* Nintendo's EEPROM library ("EEPROM_V124", voxel prototype "EEPROM_V122") */
#include "types.h"

#define REG_WAITCNT (*(vu16 *)0x04000204)
#define REG_IE (*(vu16 *)0x04000200)
#define REG_IF (*(vu16 *)0x04000202)
#define REG_IME (*(vu16 *)0x04000208)
#define REG_VCOUNT (*(vu16 *)0x04000006)
#define REG_DMA3SAD (*(vu32 *)0x040000D4)
#define REG_DMA3DAD (*(vu32 *)0x040000D8)
#define REG_DMA3CNT (*(vu32 *)0x040000DC)
#define REG_DMA3CNT_H (*(vu16 *)0x040000DE)
#define EEPROM_PORT ((vu16 *)0x0D000000)

#define EEPROM_ERR_VERIFY 0x8000
#define EEPROM_ERR_BLOCK 0x80FF
#define EEPROM_ERR_TIMEOUT 0xC001
#define SCANLINES 228
#define WRITE_LINES 136         /* longest time for one block */

struct EepromConfig {
    u32 size;
    u16 blocks;
    u16 waitState;
    u8 addressBits;
};

extern const struct EepromConfig *gEepromConfig;
extern const struct EepromConfig gEeprom512Config;
extern const struct EepromConfig gEeprom8kConfig;

u16 IdentifyEeprom(u16 kbit)
{
    u16 error = 0;

    if (kbit == 4) {
        gEepromConfig = &gEeprom512Config;
    } else if (kbit == 64) {
        gEepromConfig = &gEeprom8kConfig;
    } else {
        gEepromConfig = &gEeprom512Config;
        error = 1;
    }
    return error;
}

#ifdef VERSION_VOXEL
#define REG_TIMERS 0x04000100

extern u8 gEepromTimerNum;
extern vu16 gEepromTimeout;
extern vu8 gEepromTimedOut;
extern vu16 *gEepromTimerReg;
extern u16 gEepromSavedIme;

void eeprom_timer_intr(void)
{
    if (gEepromTimeout != 0) {
        s32 left = gEepromTimeout - 1;

        gEepromTimeout = left;
        if ((u16)left == 0)
            gEepromTimedOut = 1;
    }
}

/* Picks the timer that limits the time of a write; intr gets its interrupt routine */
u16 SetEepromTimerIntr(u8 timer, void (**intr)(void))
{
    if (timer >= 4)
        return 1;
    gEepromTimerNum = timer;
    gEepromTimerReg = (vu16 *)(gEepromTimerNum * 4 + REG_TIMERS);
    *intr = eeprom_timer_intr;
    return 0;
}

/* limit: number of overflows, start value, control bits */
void eeprom_timer_start(const u16 *limit)
{
    gEepromSavedIme = REG_IME;
    REG_IME = 0;
    gEepromTimerReg[1] = 0;
    REG_IF = 8 << gEepromTimerNum;
    REG_IE |= 8 << gEepromTimerNum;
    gEepromTimedOut = 0;
    gEepromTimeout = *limit++;
    *gEepromTimerReg++ = *limit++;
    *gEepromTimerReg-- = *limit++;
    REG_IME = 1;
}

void eeprom_timer_stop(void)
{
    REG_IME = 0;
    *gEepromTimerReg++ = 0;
    *gEepromTimerReg-- = 0;
    REG_IE &= ~(8 << gEepromTimerNum);
    REG_IME = gEepromSavedIme;
}
#endif

void eeprom_dma3_transmit(const void *src, volatile void *dst, u16 count)
{
    u16 ime = REG_IME;

    REG_IME = 0;
    REG_WAITCNT = (REG_WAITCNT & 0xF8FF) | gEepromConfig->waitState;
    REG_DMA3SAD = (u32)src;
    REG_DMA3DAD = (u32)dst;
    REG_DMA3CNT = count | 0x80000000;
    while (REG_DMA3CNT_H & 0x8000)
        ;
    REG_IME = ime;
}

/* The bits go through the port one at a time, the highest first; 4 empty ones come before the data */
u16 ReadEepromDword(u16 block, u16 *data)
{
    u16 bits[68];
    u16 *p;
    u8 i, j;
    u16 value;

    if (block >= gEepromConfig->blocks)
        return EEPROM_ERR_BLOCK;
    p = bits;
    (u8 *)p += (gEepromConfig->addressBits << 1) + 1;       /* 2 in two steps: it does not match in one */
    (u8 *)p += 1;
    for (i = 0; i < gEepromConfig->addressBits; i++) {
        *p-- = block;
        block >>= 1;
    }
    *p-- = 1;
    *p = 1;
    eeprom_dma3_transmit(bits, EEPROM_PORT, gEepromConfig->addressBits + 3);
    eeprom_dma3_transmit((const void *)EEPROM_PORT, bits, 68);
    p = bits + 4;
    data += 3;
    for (i = 0; i < 4; i++) {
        value = 0;
        for (j = 0; j < 16; j++) {
            value <<= 1;
            value |= *p++ & 1;
        }
        *data-- = value;
    }
    return 0;
}

#ifdef VERSION_VOXEL
extern const u16 gEepromWriteTimeout[6];

u16 ProgramEepromDword(u16 block, const u16 *data)
{
    u16 bits[82];
    vu16 *port;
    u16 *p;
    u16 value, error;
    u8 i, j;

    if (block >= gEepromConfig->blocks)
        return EEPROM_ERR_BLOCK;
    p = bits;
    (u8 *)p += (gEepromConfig->addressBits << 1) + 131;
    (u8 *)p += 1;
    *p-- = 0;
    for (i = 0; i < 4; i++) {
        value = *data++;
        for (j = 0; j < 16; j++) {
            *p-- = value;
            value >>= 1;
        }
    }
    for (i = 0; i < gEepromConfig->addressBits; i++) {
        *p-- = block;
        block >>= 1;
    }
    *p-- = 0;
    *p = 1;
    eeprom_dma3_transmit(bits, EEPROM_PORT, gEepromConfig->addressBits + 67);
    eeprom_timer_start(gEepromWriteTimeout);
    error = 0;
    do {
        port = EEPROM_PORT;
        if (*port & 1)
            goto done;
    } while (!gEepromTimedOut);
    if (!(*port & 1))
        error = EEPROM_ERR_TIMEOUT;
done:
    eeprom_timer_stop();
    return error;
}
#else
u16 ProgramEepromDword(u16 block, const u16 *data, u8 waitAll);

u16 eeprom_program_dword(u16 block, const u16 *data)
{
    return ProgramEepromDword(block, data, 1);
}

/* waitAll: stop when the chip is ready, otherwise wait for the longest time in any case */
u16 ProgramEepromDword(u16 block, const u16 *data, u8 waitAll)
{
    u16 bits[82];
    vu16 ready;
    vu16 last;
    vu16 now;
    vu32 lines;
    u16 *p;
    u16 value, error;
    u8 i, j;

    if (block >= gEepromConfig->blocks)
        return EEPROM_ERR_BLOCK;
    p = bits;
    (u8 *)p += (gEepromConfig->addressBits << 1) + 131;
    (u8 *)p += 1;
    *p-- = 0;
    for (i = 0; i < 4; i++) {
        value = *data++;
        for (j = 0; j < 16; j++) {
            *p-- = value;
            value >>= 1;
        }
    }
    for (i = 0; i < gEepromConfig->addressBits; i++) {
        *p-- = block;
        block >>= 1;
    }
    *p-- = 0;
    *p = 1;
    eeprom_dma3_transmit(bits, EEPROM_PORT, gEepromConfig->addressBits + 67);
    error = 0;
    ready = 0;
    last = REG_VCOUNT;
    lines = 0;
    for (;;) {
        if (ready == 0 && *EEPROM_PORT & 1) {
            ready++;
            if (!waitAll)
                break;
        }
        now = REG_VCOUNT;
        if (now != last) {
            if (now > last)
                lines += now - last;
            else
                lines += now + (SCANLINES - last);
            if (lines > WRITE_LINES) {
                if (ready == 0 && !(*EEPROM_PORT & 1))
                    error = EEPROM_ERR_TIMEOUT;
                break;
            }
            last = now;
        }
    }
    return error;
}
#endif

u16 VerifyEepromDword(u16 block, const u16 *data)
{
    u16 read[4];
    u16 *p;
    u8 i;
    u16 error = 0;

    if (block >= gEepromConfig->blocks)
        return EEPROM_ERR_BLOCK;
    ReadEepromDword(block, read);
    p = read;
    for (i = 0; i < 4; i++) {
        if (*data++ != *p++) {
            error = EEPROM_ERR_VERIFY;
            break;
        }
    }
    return error;
}

#ifdef VERSION_VOXEL
#define eeprom_program_dword ProgramEepromDword
#endif

/* Three attempts */
u16 eeprom_program_verify(u16 block, const u16 *data)
{
    u8 i;
    u16 error;

    for (i = 0; i < 3; i++) {
        error = eeprom_program_dword(block, data);
        if (error == 0) {
            error = VerifyEepromDword(block, data);
            if (error == 0)
                break;
        }
    }
    return error;
}
