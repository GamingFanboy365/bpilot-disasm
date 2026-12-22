/* Save data: the 0x1D4 bytes of the EEPROM and what the game works with; the random seeds */
#include "frontend.h"

struct SaveRacer {
    u8 character;               /* two nibbles: character, unk1 */
    u8 slots;                   /* two nibbles: slot, unk4 */
    u8 unk2;
    u8 unk3;
};

struct SaveImage {
    char signature[6];
    u16 checksum;
    u8 unlockFlags[22];         /* 8 */
    u8 defaultName[3];          /* 0x1E */
    u8 noticeFlags;
    s16 sfxVolume;
    s16 musicVolume;
    u8 language;                /* 0x26 */
    u8 unk27;
    u8 trophies[10];            /* 0x28 */
    u8 places[10];              /* 0x32: trophy and rosette place */
    u8 jiggies[16];             /* 0x3C: Bottles and Grunty */
    u16 cheatoPages;            /* 0x4C */
    u16 raceRecords[16][2];     /* 0x4E */
    u8 raceRecordNames[16][2][3];
    u16 lapRecords[16][2];      /* 0xEE */
    u8 lapRecordNames[16][2][3];
    u8 highestCourse;           /* 0x18E */
    u8 unk18F;
    u8 unk190;
    u8 unk191;
    u8 unk192;
    u8 unk193;
    struct SaveRacer racers[8]; /* 0x194 */
    u8 unk1B4[16];              /* 0x1B4: course order */
    u8 unk1C4[8];
    u8 unk1CC[8];
};

extern struct SaveImage *gSaveBuf;
extern u32 gSaveStatus;
extern u8 gLanguage;

extern void save_buf_clear(void);
extern s32 save_write(struct SaveImage *image);
extern void save_read(void);
extern void save_check(void);
extern void hdma_lock(s32 slot);
extern void hdma_unlock(s32 slot);
extern void frame_wait(void);
extern void text_blocks_free(void);
extern void text_language_load(s32 when);

void rand_seed_save(void)
{
    gSave.randSeedLink = rand_sync_get();
    rand_sync_seed(gSave.randSeed);
}

void rand_seed_restore(void)
{
    gSave.randSeed = rand_sync_get();
    rand_sync_seed(gSave.randSeedLink);
}

s32 save_store(void)
{
    struct SaveImage *image = gSaveBuf;

    save_buf_clear();
    save_pack();
    return save_write(image);
}

/* The same with the H-blank effects stopped */
s32 save_store_safe(void)
{
    s32 status;

    hdma_lock(0);
    hdma_lock(1);
    frame_wait();
    status = save_store();
    hdma_unlock(0);
    hdma_unlock(1);
    frame_wait();
    if (status == 8)
        gSave.loaded = 1;
    return status;
}

void save_load_or_init(void)
{
    save_read();
    save_check();
    switch (gSaveStatus) {
    case 1:
    case 3:
    case 4:
    case 6:
        save_defaults();
        save_store();
        break;
    }
    if (gSave.loaded) {
        gSave.loaded = 0;
        save_unpack();
    }
}

void save_pack(void)
{
    struct SaveImage *image = gSaveBuf;
    s32 i, j;

    for (i = 0; i < 22; i++)
        image->unlockFlags[i] = gSave.unlockFlags[i];
    for (i = 0; i < 3; i++)
        image->defaultName[i] = gSave.defaultName[i];
    image->noticeFlags = gSave.noticeFlags;
    image->sfxVolume = gSave.sfxVolume;
    image->musicVolume = gSave.musicVolume;
    image->language = gLanguage;
    for (i = 0; i < 10; i++) {
        image->trophies[i] = gSave.trophies[i];
        image->places[i] = gSave.trophyPlaces[i] << 4;
        image->places[i] |= gSave.rosettePlaces[i] & 0xF;
    }
    for (i = 0; i < 16; i++) {
        image->jiggies[i] = gSave.jiggies[i * 2] << 4;
        image->jiggies[i] |= gSave.jiggies[i * 2 + 1] & 0xF;
        image->raceRecords[i][0] = gSave.raceRecords[i * 2];
        image->raceRecords[i][1] = gSave.raceRecords[i * 2 + 1];
        image->lapRecords[i][0] = gSave.lapRecords[i * 2];
        image->lapRecords[i][1] = gSave.lapRecords[i * 2 + 1];
        for (j = 0; j < 3; j++) {
            image->raceRecordNames[i][0][j] = gSave.raceRecordNames[i * 6 + j];
            image->raceRecordNames[i][1][j] = gSave.raceRecordNames[i * 6 + 3 + j];
            image->lapRecordNames[i][0][j] = gSave.lapRecordNames[i * 6 + j];
            image->lapRecordNames[i][1][j] = gSave.lapRecordNames[i * 6 + 3 + j];
        }
    }
    image->cheatoPages = gSave.cheatoPages;
    image->highestCourse = gSave.highestCourse;
    image->unk18F = gSave.cheatoVisit;
    image->unk190 = gSave.gpCharacter;
    image->unk191 = gSave.gpCup;
    image->unk192 = gSave.gpTrack;
    image->unk193 = gSave.gpClass;
    for (i = 0; i < 8; i++) {
        image->racers[i].character = gSave.racers[i].character << 4;
        image->racers[i].character |= gSave.racers[i].unk1 & 0xF;
        image->racers[i].slots = gSave.racers[i].slot << 4;
        image->racers[i].slots |= gSave.racers[i].place & 0xF;
        image->racers[i].unk2 = gSave.racers[i].unk3;
        image->unk1C4[i] = gSave.gpPoints[i];
    }
    for (i = 0; i < 16; i++)
        image->unk1B4[i] = gSave.courseOrder[i];
}

void save_unpack(void)
{
    struct SaveImage *image = gSaveBuf;
    s32 i, j;

    for (i = 0; i < 22; i++)
        gSave.unlockFlags[i] = image->unlockFlags[i];
    for (i = 0; i < 3; i++)
        gSave.defaultName[i] = image->defaultName[i];
    gSave.noticeFlags = image->noticeFlags;
    gSave.sfxVolume = image->sfxVolume;
    gSave.musicVolume = image->musicVolume;
    gLanguage = image->language;
    text_blocks_free();
    text_language_load(1);
    for (i = 0; i < 10; i++) {
        gSave.trophies[i] = image->trophies[i];
        gSave.trophyPlaces[i] = image->places[i] >> 4;
        gSave.rosettePlaces[i] = image->places[i] & 0xF;
    }
    for (i = 0; i < 16; i++) {
        gSave.jiggies[i * 2] = image->jiggies[i] >> 4;
        gSave.jiggies[i * 2 + 1] = image->jiggies[i] & 0xF;
        gSave.raceRecords[i * 2] = image->raceRecords[i][0];
        gSave.raceRecords[i * 2 + 1] = image->raceRecords[i][1];
        gSave.lapRecords[i * 2] = image->lapRecords[i][0];
        gSave.lapRecords[i * 2 + 1] = image->lapRecords[i][1];
        for (j = 0; j < 3; j++) {
            gSave.raceRecordNames[i * 6 + j] = image->raceRecordNames[i][0][j];
            gSave.raceRecordNames[i * 6 + 3 + j] = image->raceRecordNames[i][1][j];
            gSave.lapRecordNames[i * 6 + j] = image->lapRecordNames[i][0][j];
            gSave.lapRecordNames[i * 6 + 3 + j] = image->lapRecordNames[i][1][j];
        }
    }
    gSave.cheatoPages = image->cheatoPages;
    gSave.highestCourse = image->highestCourse;
    gSave.cheatoVisit = image->unk18F;
    gSave.gpCharacter = image->unk190;
    gSave.gpCup = image->unk191;
    gSave.gpTrack = image->unk192;
    gSave.gpClass = image->unk193;
    for (i = 0; i < 8; i++) {
        gSave.racers[i].character = image->racers[i].character >> 4;
        gSave.racers[i].unk1 = image->racers[i].character & 0xF;
        gSave.racers[i].slot = image->racers[i].slots >> 4;
        gSave.racers[i].place = image->racers[i].slots & 0xF;
        gSave.racers[i].unk3 = image->racers[i].unk2;
        gSave.gpPoints[i] = image->unk1C4[i];
    }
    for (i = 0; i < 16; i++)
        gSave.courseOrder[i] = image->unk1B4[i];
}
