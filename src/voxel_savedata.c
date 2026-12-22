/* Save data: the 0x1D4 bytes of the save memory and what the game works with */
#ifdef VERSION_VOXEL
#include "voxel_frontend.h"

struct SaveRacer {
    u8 character;               /* two nibbles: character, plane */
    u8 slots;                   /* two nibbles: slot, rank */
    u8 input;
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
    u8 linkWeapons;
    u8 invertY;
    u8 unk29;
    u8 trophies[10];            /* 0x2A */
    u8 places[10];              /* 0x34: trophy and rosette place */
    u8 jiggies[16];             /* 0x3E: Bottles and Grunty */
    u16 cheatoPages;            /* 0x4E */
    u16 raceRecords[16][2];     /* 0x50 */
    u8 raceRecordNames[16][2][3];
    u16 lapRecords[16][2];      /* 0xF0 */
    u8 lapRecordNames[16][2][3];
    u8 cheatoVisit;             /* 0x190 */
    u8 character;               /* 0x191-0x1D0: the Grand Prix that was left */
    u8 cup;
    u8 track;
    u8 gpClass;
    u8 unk195[3];
    struct SaveRacer racers[8]; /* 0x198 */
    u8 plane;                   /* 0x1B8 */
    u8 courseOrder[16];
    u8 points[8];               /* 0x1C9 */
};

extern struct SaveImage *gSaveBuf;
extern u32 gSaveStatus;
extern u8 gLanguage;

extern s32 save_store(void);
extern void save_read(void);
extern void save_check(void);
extern void save_pack(void);
extern void save_unpack(void);
extern void text_blocks_free(void);
extern void text_language_load(s32 when);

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
    case 5:
    case 7:
    case 8:
    case 0xFF:
        break;
    }
    if (gSaveData.loaded) {
        gSaveData.loaded = 0;
        save_unpack();
    }
}

void save_pack(void)
{
    struct SaveImage *image = gSaveBuf;
    s32 i, j;

    for (i = 0; i < 22; i++)
        image->unlockFlags[i] = gSaveData.unlockFlags[i];
    for (i = 0; i < 3; i++)
        image->defaultName[i] = gSaveData.defaultName[i];
    image->noticeFlags = gSaveData.noticeFlags;
    image->sfxVolume = gSaveData.sfxVolume;
    image->musicVolume = gSaveData.musicVolume;
    image->language = gLanguage;
    image->linkWeapons = gSaveData.linkWeapons;
    image->invertY = gSaveData.invertY;
    for (i = 0; i < 10; i++) {
        image->trophies[i] = gSaveData.trophies[i];
        image->places[i] = gSaveData.trophyPlaces[i] << 4;
        image->places[i] |= gSaveData.rosettePlaces[i] & 0xF;
    }
    for (i = 0; i < 16; i++) {
        image->jiggies[i] = gSaveData.jiggies[i][0] << 4;
        image->jiggies[i] |= gSaveData.jiggies[i][1] & 0xF;
        image->raceRecords[i][0] = gSaveData.raceRecords[i][0];
        image->raceRecords[i][1] = gSaveData.raceRecords[i][1];
        image->lapRecords[i][0] = gSaveData.lapRecords[i][0];
        image->lapRecords[i][1] = gSaveData.lapRecords[i][1];
        for (j = 0; j < 3; j++) {
            image->raceRecordNames[i][0][j] = gSaveData.raceRecordNames[i][0][j];
            image->raceRecordNames[i][1][j] = gSaveData.raceRecordNames[i][1][j];
            image->lapRecordNames[i][0][j] = gSaveData.lapRecordNames[i][0][j];
            image->lapRecordNames[i][1][j] = gSaveData.lapRecordNames[i][1][j];
        }
    }
    image->cheatoPages = gSaveData.cheatoPages;
    image->cheatoVisit = gSaveData.cheatoVisit;
    image->character = gSaveData.character;
    image->cup = gSaveData.cup;
    image->track = gSaveData.track;
    image->gpClass = gSaveData.gpClass;
    image->plane = gSaveData.plane;
    for (i = 0; i < 8; i++) {
        image->racers[i].character = gSaveData.racers[i].character << 4;
        image->racers[i].character |= gSaveData.racers[i].plane & 0xF;
        image->racers[i].slots = gSaveData.racers[i].slot << 4;
        image->racers[i].slots |= gSaveData.racers[i].rank & 0xF;
        image->racers[i].input = gSaveData.racers[i].input;
        image->points[i] = gSaveData.points[i];
    }
    for (i = 0; i < 16; i++)
        image->courseOrder[i] = gSaveData.courseOrder[i];
}

void save_unpack(void)
{
    struct SaveImage *image = gSaveBuf;
    s32 i, j;

    for (i = 0; i < 22; i++)
        gSaveData.unlockFlags[i] = image->unlockFlags[i];
    for (i = 0; i < 3; i++)
        gSaveData.defaultName[i] = image->defaultName[i];
    gSaveData.noticeFlags = image->noticeFlags;
    gSaveData.sfxVolume = image->sfxVolume;
    gSaveData.musicVolume = image->musicVolume;
    gLanguage = image->language;
    text_blocks_free();
    text_language_load(0);
    gSaveData.linkWeapons = image->linkWeapons;
    gSaveData.invertY = image->invertY;
    for (i = 0; i < 10; i++) {
        gSaveData.trophies[i] = image->trophies[i];
        gSaveData.trophyPlaces[i] = image->places[i] >> 4;
        gSaveData.rosettePlaces[i] = image->places[i] & 0xF;
    }
    for (i = 0; i < 16; i++) {
        gSaveData.jiggies[i][0] = image->jiggies[i] >> 4;
        gSaveData.jiggies[i][1] = image->jiggies[i] & 0xF;
        gSaveData.raceRecords[i][0] = image->raceRecords[i][0];
        gSaveData.raceRecords[i][1] = image->raceRecords[i][1];
        gSaveData.lapRecords[i][0] = image->lapRecords[i][0];
        gSaveData.lapRecords[i][1] = image->lapRecords[i][1];
        for (j = 0; j < 3; j++) {
            gSaveData.raceRecordNames[i][0][j] = image->raceRecordNames[i][0][j];
            gSaveData.raceRecordNames[i][1][j] = image->raceRecordNames[i][1][j];
            gSaveData.lapRecordNames[i][0][j] = image->lapRecordNames[i][0][j];
            gSaveData.lapRecordNames[i][1][j] = image->lapRecordNames[i][1][j];
        }
    }
    gSaveData.cheatoPages = image->cheatoPages;
    gSaveData.cheatoVisit = image->cheatoVisit;
    gSaveData.character = image->character;
    gSaveData.cup = image->cup;
    gSaveData.track = image->track;
    gSaveData.gpClass = image->gpClass;
    gSaveData.plane = image->plane;
    for (i = 0; i < 8; i++) {
        gSaveData.racers[i].character = image->racers[i].character >> 4;
        gSaveData.racers[i].plane = image->racers[i].character & 0xF;
        gSaveData.racers[i].slot = image->racers[i].slots >> 4;
        gSaveData.racers[i].rank = image->racers[i].slots & 0xF;
        gSaveData.racers[i].input = image->racers[i].input;
        gSaveData.points[i] = image->points[i];
    }
    for (i = 0; i < 16; i++)
        gSaveData.courseOrder[i] = image->courseOrder[i];
}

#endif
