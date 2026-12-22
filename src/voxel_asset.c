/* Loading assets: whatever the compression, the caller gets plain data */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"
#include "voxel_asset.h"

/* Bits 4-7 of the first word of a resource. 1 to 3 are the formats of the BIOS */
#define COMP_NONE 0
#define COMP_LZ77 1
#define COMP_HUFFMAN 2
#define COMP_RUNLENGTH 3
#define COMP_NONE2 4
#define COMP_HUFF 5             /* huff_unpack8, huff_unpack16 */
#define COMP_CODEC1 6

/* The table of the texts that are the same in all languages */
#define TEXT_COMMON 1

struct TextBlock {
    u16 first;
    u16 last;
    s32 id;                     /* -1: free */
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

extern struct TextBlock gTextBlocks[4];
extern s8 gLanguage;
extern s32 gAssetBanks[11];             /* offset of the bank of each type */
extern u8 gAssetData[];

extern void LZ77UnCompWram(const void *src, void *dst);
extern void LZ77UnCompVram(const void *src, void *dst);
extern void HuffUnComp(const void *src, void *dst);
extern void RLUnCompWram(const void *src, void *dst);
extern void RLUnCompVram(const void *src, void *dst);
extern void huff_open(void);
extern void huff_close(void);
extern void huff_unpack8(const void *src, void *dst);
extern void huff_unpack16(const void *src, void *dst);
extern void codec1_open(void);
extern void codec1_close(void);
extern void codec1_unpack8(const void *src, void *dst);
extern void codec1_unpack16(const void *src, void *dst);

#define ASSET_COMPRESSION(asset) ((*(asset) & 0xFF) >> 4)
#define ASSET_SIZE(asset) (*(asset) >> 8)
#define ALIGN4(size) ((size) + 3 & ~3)

/* The buffers of the decoders do not count as blocks */
#define HUFF_CLOSE() (huff_close(), gHeapBlockCount -= 3)
#define CODEC1_CLOSE() (codec1_close(), gHeapBlockCount -= 2)

/* The cases of the compressed formats, into a new block of the heap */
#define UNPACK_CASES \
    case COMP_LZ77: \
        data = heap_alloc(size + 4, memflags); \
        LZ77UnCompWram(asset, data); \
        break; \
    case COMP_HUFFMAN: \
        data = heap_alloc(size + 4, memflags); \
        HuffUnComp(asset, data); \
        break; \
    case COMP_RUNLENGTH: \
        data = heap_alloc(size + 0x84, memflags); \
        RLUnCompWram(asset, data); \
        break; \
    case COMP_HUFF: \
        huff_open(); \
        data = heap_alloc(size + 4, memflags); \
        huff_unpack8(asset + 1, data); \
        HUFF_CLOSE(); \
        break; \
    case COMP_CODEC1: \
        codec1_open(); \
        data = heap_alloc(size + 4, memflags); \
        codec1_unpack8(asset + 1, data); \
        CODEC1_CLOSE(); \
        break;

u32 *asset_get_ptr(s32 type, s32 index)
{
    u32 *table = gAssetBanks;

    table = (u32 *)(gAssetData + table[type]);

    return (u32 *)(gAssetData + table[index + 1]);
}

/* For video memory: writes 16 bits at a time */
void asset_load_to(void *dst, s32 type, s32 index, u32 *sizeOut)
{
    u32 *asset = asset_get_ptr(type, index);
    u32 size = ASSET_SIZE(asset);

    size = ALIGN4(size);
    switch (ASSET_COMPRESSION(asset)) {
    case COMP_NONE:
    case COMP_NONE2:
        CpuSet(asset + 1, dst, (size / 4 & 0x1FFFFF) | CPU_32BIT);
        break;
    case COMP_LZ77:
        LZ77UnCompVram(asset, dst);
        break;
    case COMP_HUFFMAN:
        HuffUnComp(asset, dst);
        break;
    case COMP_RUNLENGTH:
        RLUnCompVram(asset, dst);
        break;
    case COMP_HUFF:
        huff_open();
        huff_unpack16(asset + 1, dst);
        HUFF_CLOSE();
        break;
    case COMP_CODEC1:
        codec1_open();
        codec1_unpack16(asset + 1, dst);
        CODEC1_CLOSE();
        break;
    }
    if (sizeOut)
        *sizeOut = size;
}

void *asset_load(s32 type, s32 index, s32 memflags, u32 *sizeOut)
{
    u32 *asset = asset_get_ptr(type, index);
    u32 size = ASSET_SIZE(asset);
    void *data;

    size = ALIGN4(size);
    data = NULL;
    switch (ASSET_COMPRESSION(asset)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = heap_alloc(size + 4, memflags);
        CpuSet(asset + 1, data, (size / 4 & 0x1FFFFF) | CPU_32BIT);
        break;
    UNPACK_CASES
    }
    if (sizeOut)
        *sizeOut = size;
    return data;
}

/* A resource that is not compressed stays in the ROM */
void *asset_load_or_ptr(s32 type, s32 index, s32 memflags, u32 *sizeOut)
{
    u32 *asset = asset_get_ptr(type, index);
    u32 size = ASSET_SIZE(asset);
    void *data;

    size = ALIGN4(size);
    data = NULL;
    switch (ASSET_COMPRESSION(asset)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = asset + 1;
        break;
    UNPACK_CASES
    }
    if (sizeOut)
        *sizeOut = size;
    return data;
}

/* An entry below 0 is a row of a palette with 256 colours: number in bits 8-23, row in bits 0-7 */
void *asset_palette_load(s32 id, u32 *row, u32 *size)
{
    u32 *table = gAssetBanks;            /* ASSET_PALETTE is the first type */
    s32 entry, index;
    u32 r;

    table = (u32 *)(gAssetData + *table);
    entry = table[id + 1];
    if (entry < 0) {
        index = (u32)(entry << 8) >> 16;
        r = entry & 0xFF;
    } else {
        index = id;
        r = 0;
    }
    *row = r;
    return asset_load_or_ptr(ASSET_PALETTE, index, 0, size);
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

/* The block with a text; there is always a free place */
void text_block_load(s32 id, s32 memflags)
{
    struct TextBlock *block = NULL;
    struct TextTable *table;
    struct TextRange *range;
    u8 *blocks;
    u32 *asset;
    u32 size;
    void *data;
    s32 i;
    s32 count;
    u32 compression;

    for (i = 0; i < 4; i++) {
        if (gTextBlocks[i].id == -1) {
            block = &gTextBlocks[i];
            break;
        }
    }
    block->id = id;
    if (id >= 10000) {
        table = (struct TextTable *)asset_get_ptr(ASSET_TEXT, TEXT_COMMON);
        id -= 10000;
    } else {
        table = (struct TextTable *)asset_get_ptr(ASSET_TEXT, gLanguage);
    }
    count = table->count;
    range = (struct TextRange *)((u8 *)table + (id * sizeof(struct TextRange) + 4));
    blocks = (u8 *)table + (count * sizeof(struct TextRange) + 4);
    block->first = range->first;
    block->last = range->last;
    asset = (u32 *)(blocks + range->offset);
    size = ASSET_SIZE(asset);
    size = ALIGN4(size);
    compression = ASSET_COMPRESSION(asset);
    data = NULL;
    switch (compression) {
    case COMP_NONE:
    case COMP_NONE2:
        data = asset + 1;
        break;
    UNPACK_CASES
    }
    block->data = data;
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
        table = (struct TextTable *)asset_get_ptr(ASSET_TEXT, TEXT_COMMON);
        id -= 10000;
    } else {
        table = (struct TextTable *)asset_get_ptr(ASSET_TEXT, gLanguage);
    }
    /* a u16 per text follows the ranges: its place in the block, in words */
    table = (struct TextTable *)&table->ranges[table->count];
    p = (u32 *)block->data + ((u16 *)table)[id];
    if (info)
        *info = *p;
    p++;
    return (u8 *)p;
}

s32 asset_get_compression(s32 type, s32 index)
{
    return *(u8 *)asset_get_ptr(type, index) >> 4;
}

u32 asset_get_size(s32 type, s32 index)
{
    return *asset_get_ptr(type, index) >> 8;
}

void *asset_unpack(u32 *asset, s32 memflags, u32 *sizeOut)
{
    u32 size = ASSET_SIZE(asset);
    void *data;

    size = ALIGN4(size);
    data = NULL;
    switch (ASSET_COMPRESSION(asset)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = heap_alloc(size + 4, memflags);
        CpuSet(asset + 1, data, (size / 4 & 0x1FFFFF) | CPU_32BIT);
        break;
    UNPACK_CASES
    }
    if (sizeOut)
        *sizeOut = size;
    return data;
}
#endif
