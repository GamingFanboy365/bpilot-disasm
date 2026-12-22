/* Loading resources: whatever the compression, the caller gets plain data */
#include "gba.h"
#include "heap.h"
#include "resource.h"

/* Bits 4-7 of the first word of a resource. 1 to 3 are the formats of the BIOS */
#define COMP_NONE 0
#define COMP_LZ77 1
#define COMP_HUFFMAN 2
#define COMP_RUNLENGTH 3
#define COMP_NONE2 4
#define COMP_HUFF 5             /* huff_unpack8, huff_unpack16 */
#define COMP_CODEC1 6

/* The table of the texts that are the same in all languages comes after those of the languages */
#ifdef VERSION_USA
#define TEXT_COMMON 1
#else
#define TEXT_COMMON 5
#endif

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

#define RES_COMPRESSION(res) ((*(res) << 24) >> 28)
#define RES_SIZE(res) (*(res) >> 8)
#define ALIGN4(size) ((size) + 3 & ~3)

/* The buffers of the decoders do not count as blocks */
#define HUFF_CLOSE() (huff_close(), gHeapBlockCount -= 3)
#define CODEC1_CLOSE() (codec1_close(), gHeapBlockCount -= 2)

/* The cases of the compressed formats, into a new block of the heap */
#define UNPACK_CASES \
    case COMP_LZ77: \
        data = mem_alloc(size + 4, memflags); \
        LZ77UnCompWram(res, data); \
        break; \
    case COMP_HUFFMAN: \
        data = mem_alloc(size + 4, memflags); \
        HuffUnComp(res, data); \
        break; \
    case COMP_RUNLENGTH: \
        data = mem_alloc(size + 0x84, memflags); \
        RLUnCompWram(res, data); \
        break; \
    case COMP_HUFF: \
        huff_open(); \
        data = mem_alloc(size + 4, memflags); \
        huff_unpack8(res + 1, data); \
        HUFF_CLOSE(); \
        break; \
    case COMP_CODEC1: \
        codec1_open(); \
        data = mem_alloc(size + 4, memflags); \
        codec1_unpack8(res + 1, data); \
        CODEC1_CLOSE(); \
        break;

/* For video memory: writes 16 bits at a time */
void res_load_to(void *dst, s32 type, s32 index, u32 *sizeOut)
{
    u32 *res = res_get(type, index);
    u32 size = RES_SIZE(res);

    size = ALIGN4(size);
    switch (RES_COMPRESSION(res)) {
    case COMP_NONE:
    case COMP_NONE2:
        CpuSet(res + 1, dst, (size / 4 & 0x1FFFFF) | CPU_32BIT);
        break;
    case COMP_LZ77:
        LZ77UnCompVram(res, dst);
        break;
    case COMP_HUFFMAN:
        HuffUnComp(res, dst);
        break;
    case COMP_RUNLENGTH:
        RLUnCompVram(res, dst);
        break;
    case COMP_HUFF:
        huff_open();
        huff_unpack16(res + 1, dst);
        HUFF_CLOSE();
        break;
    case COMP_CODEC1:
        codec1_open();
        codec1_unpack16(res + 1, dst);
        CODEC1_CLOSE();
        break;
    }
    if (sizeOut)
        *sizeOut = size;
}

void *res_load(s32 type, s32 index, s32 memflags, u32 *sizeOut)
{
    u32 *res = res_get(type, index);
    u32 size = RES_SIZE(res);
    void *data;

    size = ALIGN4(size);
    data = NULL;
    switch (RES_COMPRESSION(res)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = mem_alloc(size + 4, memflags);
        CpuSet(res + 1, data, (size / 4 & 0x1FFFFF) | CPU_32BIT);
        break;
    UNPACK_CASES
    }
    if (sizeOut)
        *sizeOut = size;
    return data;
}

/* A resource that is not compressed stays in the ROM */
void *res_load_or_ptr(s32 type, s32 index, s32 memflags, u32 *sizeOut)
{
    u32 *res = res_get(type, index);
    u32 size = RES_SIZE(res);
    void *data;

    size = ALIGN4(size);
    data = NULL;
    switch (RES_COMPRESSION(res)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = res + 1;
        break;
    UNPACK_CASES
    }
    if (sizeOut)
        *sizeOut = size;
    return data;
}

void *res_unpack(u32 *res, s32 memflags, u32 *sizeOut)
{
    u32 size = RES_SIZE(res);
    void *data;

    size = ALIGN4(size);
    data = NULL;
    switch (RES_COMPRESSION(res)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = mem_alloc(size + 4, memflags);
        CpuSet(res + 1, data, (size / 4 & 0x1FFFFF) | CPU_32BIT);
        break;
    UNPACK_CASES
    }
    if (sizeOut)
        *sizeOut = size;
    return data;
}

/* The block with a text; there is always a free place */
void text_block_load(s32 id, s32 memflags)
{
    struct TextBlock *block = NULL;
    struct TextTable *table;
    struct TextRange *range;
    u8 *blocks;
    u32 *res;
    u32 size;
    void *data;
    s32 i;
    s32 count;

    for (i = 0; i < 4; i++) {
        if (gTextBlocks[i].id == -1) {
            block = &gTextBlocks[i];
            break;
        }
    }
    block->id = id;
    if (id >= 10000) {
        table = (struct TextTable *)res_get(RES_TEXT, TEXT_COMMON);
        id -= 10000;
    } else {
        table = (struct TextTable *)res_get(RES_TEXT, gLanguage);
    }
    count = table->count;
    range = (struct TextRange *)((u8 *)table + (id * sizeof(struct TextRange) + 4));
    blocks = (u8 *)table + (count * sizeof(struct TextRange) + 4);
    block->first = range->first;
    block->last = range->last;
    res = (u32 *)(blocks + range->offset);
    size = RES_SIZE(res);
    size = ALIGN4(size);
    data = NULL;
    switch (RES_COMPRESSION(res)) {
    case COMP_NONE:
    case COMP_NONE2:
        data = res + 1;
        break;
    UNPACK_CASES
    }
    block->data = data;
}
