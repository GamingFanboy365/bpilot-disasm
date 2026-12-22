/* Resources by type and number, texts */
#include "heap.h"
#include "resource.h"

/* The table of the texts that are the same in all languages comes after those of the languages */
#ifdef VERSION_USA
#define TEXT_COMMON 1
#else
#define TEXT_COMMON 5
#endif

struct TextBlock {
    u16 first;
    u16 last;
    s32 id;                 /* -1: free */
    u8 *data;
};

struct TextRange {
    u16 first;
    u16 last;
    u32 offset;
};

struct TextTable {
    s32 count;
    struct TextRange ranges[1];
};

extern u32 gResTables[11];
extern u8 gResData[];
extern struct TextBlock gTextBlocks[4];
extern s8 gLanguage;

extern void text_blocks_clear(void);

u32 *res_get(s32 type, s32 index)
{
    u32 *table = (u32 *)(gResData + gResTables[type]);

    return (u32 *)(gResData + table[index + 1]);
}

/* An entry below 0 is a row of a palette with 256 colours: number in bits 8-23, row in bits 0-7 */
void *res_palette_load(s32 id, u32 *row, u32 *size)
{
    u32 *table = gResTables;            /* RES_PALETTE is the first type */
    s32 entry, index;
    u32 r;

    table = (u32 *)(gResData + *table);
    entry = table[id + 1];
    if (entry < 0) {
        index = (u32)(entry << 8) >> 16;
        r = entry & 0xFF;
    } else {
        index = id;
        r = 0;
    }
    *row = r;
    return res_load_or_ptr(RES_PALETTE, index, 0, size);
}

void text_blocks_clear(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        gTextBlocks[i].id = -1;
        gTextBlocks[i].data = NULL;
        gTextBlocks[i].last = 0;
        gTextBlocks[i].first = -1;
    }
}

void text_blocks_free(void)
{
    s32 i;

    for (i = 0; i < 4; i++)
        if (gTextBlocks[i].id != -1)
            mem_free_checked(gTextBlocks[i].data);
    text_blocks_clear();
}

void text_block_unload(s32 id)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (gTextBlocks[i].id == id) {
            mem_free_checked(gTextBlocks[i].data);
            gTextBlocks[i].id = -1;
            gTextBlocks[i].data = NULL;
            gTextBlocks[i].last = 0;
            gTextBlocks[i].first = -1;
            break;
        }
    }
}

/* The block must be loaded. Texts from 10000 are the same in all languages */
u8 *text_get(s32 id, u32 *info)
{
    struct TextBlock *block = gTextBlocks;
    struct TextTable *table;
    u32 *p;

    while (id < block->first || id > block->last)
        block++;
    if (id >= 10000) {
        table = (struct TextTable *)res_get(RES_TEXT, TEXT_COMMON);
        id -= 10000;
    } else {
        table = (struct TextTable *)res_get(RES_TEXT, gLanguage);
    }
    /* a u16 per text follows the ranges: its place in the block, in words */
    table = (struct TextTable *)&table->ranges[table->count];
    p = (u32 *)block->data + ((u16 *)table)[id];
    if (info)
        *info = *p;
    return (u8 *)(p + 1);
}

s32 res_get_compression(s32 type, s32 index)
{
    return *(u8 *)res_get(type, index) >> 4;
}

u32 res_get_size(s32 type, s32 index)
{
    return *res_get(type, index) >> 8;
}
