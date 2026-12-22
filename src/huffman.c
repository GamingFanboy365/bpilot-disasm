/*
 * The two Huffman codecs: adaptive (codec 1) and static. The decoders are ARM
 * code in ROM, copied to RAM while a codec is open.
 */
#include "gba.h"

#define END_OF_DATA 0x100
#define ESCAPE 0x101
#define ADAPTIVE_NODES 515
#define LEAF 0x8000

#define TREE_NODES 0x202
#define NO_NODE 0x201

struct AdaptiveNode {
    u32 count;
    s16 parent;
    s16 child;                  /* first of two, or LEAF | symbol */
};

struct AdaptiveHuff {
    u32 unk0;
    s32 nodeCount;
    s16 leaves[258];            /* node of each symbol, -1 none yet */
    struct AdaptiveNode nodes[ADAPTIVE_NODES];
};

struct HuffFreq {
    u16 count;
    u16 unk2;
};

struct HuffNode {
    u16 children[2];
};

typedef void (*AdaptiveDecoder)(const void *src, void *dst);
typedef void (*HuffDecoder)(const void *src, void *dst, s32 root);

#ifdef VERSION_VOXEL
#define mem_alloc_try heap_alloc
#define mem_free heap_free
#define gCodec1State gHuffAdaptiveState
#define gCodec1Code gCodec1Func
#define mem_alloc heap_alloc
#endif

/* The ARM code, as words. The start of a block is a label of its own, at the address of its
   first decoder: the compiler did not know that they are the same. */
extern const u32 huff_adaptive_code[] __asm__("huff_adaptive_decode8");
extern const u32 huff_code[] __asm__("huff_decode8");
extern const u32 huff_adaptive_decode8[];
extern const u32 huff_adaptive_decode16[];
extern const u32 huff_adaptive_code_end[];
extern const u32 huff_decode8[];
extern const u32 huff_decode16[];

extern u32 *gCodec1Code;
extern struct AdaptiveHuff *gCodec1State;
extern struct HuffFreq *gHuffFreqs;
extern struct HuffNode *gHuffTree;
extern u32 *gHuffFunc;

extern void *mem_alloc(s32 size, u8 flags);
extern void *mem_alloc_try(s32 size, u8 flags);
extern void mem_free(void *p);

void codec1_open(void)
{
    s32 size = (u32)huff_adaptive_code_end - (u32)huff_adaptive_code;

    gCodec1Code = mem_alloc(size, 4);
    gCodec1State = mem_alloc_try(sizeof(struct AdaptiveHuff), 4);
    if (!gCodec1State)
        gCodec1State = mem_alloc(sizeof(struct AdaptiveHuff), 0);
    if (gCodec1Code)
        CpuSet(huff_adaptive_code, gCodec1Code, CPU_32BIT | (size / 4 & 0x1FFFFF));
}

void codec1_unpack8(const void *src, void *dst)
{
    AdaptiveDecoder decode;

    if (!gCodec1Code)
        decode = (AdaptiveDecoder)(huff_adaptive_code + ((u32)huff_adaptive_decode8 - (u32)huff_adaptive_code) / 4);
    else
        decode = (AdaptiveDecoder)(gCodec1Code + ((u32)huff_adaptive_decode8 - (u32)huff_adaptive_code) / 4);
    decode(src, dst);
}

void codec1_unpack16(const void *src, void *dst)
{
    AdaptiveDecoder decode;

    if (!gCodec1Code)
        decode = (AdaptiveDecoder)(huff_adaptive_code + ((u32)huff_adaptive_decode16 - (u32)huff_adaptive_code) / 4);
    else
        decode = (AdaptiveDecoder)(gCodec1Code + ((u32)huff_adaptive_decode16 - (u32)huff_adaptive_code) / 4);
    decode(src, dst);
}

void codec1_close(void)
{
    if (gCodec1Code)
        mem_free(gCodec1Code);
    mem_free(gCodec1State);
    gCodec1Code = NULL;
    gCodec1State = NULL;
}

/* A root with two leaves, for the end mark and the escape before a new symbol */
void huff_adaptive_init(struct AdaptiveHuff *h)
{
    s32 i;

    h->nodes[0].child = 1;
    h->nodes[0].count = 2;
    h->nodes[0].parent = -1;
    h->nodes[1].child = LEAF | END_OF_DATA;
    h->nodes[1].count = 1;
    h->nodes[1].parent = 0;
    h->leaves[END_OF_DATA] = 1;
    h->nodes[2].child = LEAF | ESCAPE;
    h->nodes[2].count = 1;
    h->nodes[2].parent = 0;
    h->leaves[ESCAPE] = 2;
    h->nodeCount = 3;
    for (i = 0; i < 256; i++)
        h->leaves[i] = -1;
}

/* Halves the counts and builds the tree again */
void huff_adaptive_rebuild(struct AdaptiveHuff *h)
{
    s32 i, j, k, m;
    u32 count;

    j = h->nodeCount - 1;
    for (i = j; i >= 0; i--) {
        if (h->nodes[i].child < 0) {
            h->nodes[j] = h->nodes[i];
            h->nodes[j].count = (h->nodes[j].count + 1) >> 1;
            j--;
        }
    }
    for (i = h->nodeCount - 2; j >= 0; i -= 2, j--) {
        k = i + 1;
        count = h->nodes[j].count = h->nodes[i].count + h->nodes[k].count;
        h->nodes[j].child &= 0x7FFF;
        for (k = j + 1; count < h->nodes[k].count; k++)
            ;
        k--;
        for (m = j; m < k; m++)
            h->nodes[m] = h->nodes[m + 1];
        h->nodes[k].count = count;
        h->nodes[k].child = i;
    }
    for (i = h->nodeCount - 1; i >= 0; i--) {
        u16 child = h->nodes[i].child;

        if (child & LEAF)
            h->leaves[child & 0x7FFF] = i;
        else
            h->nodes[child].parent = h->nodes[child + 1].parent = i;
    }
}

/* Joins the two rarest nodes until one is left -> the root */
s32 huff_build_tree(void)
{
    s32 n, i, min, min2;
    struct HuffFreq *p;

    gHuffFreqs[NO_NODE].count = 0xFFFF;
    n = 0x101;
    while (1) {
        min = NO_NODE;
        min2 = NO_NODE;
        p = gHuffFreqs;
        for (i = 0; i < n; i++, p++) {
            if (p->count) {
                if (p->count < gHuffFreqs[min].count) {
                    min2 = min;
                    min = i;
                } else if (p->count < gHuffFreqs[min2].count) {
                    min2 = i;
                }
            }
        }
        if (min2 == NO_NODE)
            break;
        gHuffFreqs[n].count = gHuffFreqs[min].count + gHuffFreqs[min2].count;
        gHuffFreqs[min].count = 0;
        gHuffFreqs[min2].count = 0;
        gHuffTree[n].children[0] = min;
        gHuffTree[n].children[1] = min2;
        n++;
    }
    return n - 1;
}

void huff_close(void)
{
    if (gHuffFunc)
        mem_free(gHuffFunc);
    mem_free(gHuffTree);
    mem_free(gHuffFreqs);
    gHuffTree = NULL;
    gHuffFunc = NULL;
    gHuffFreqs = NULL;
}

/* Runs of {first symbol, last symbol, counts}; -> the packed data after them */
const u8 *huff_read_freqs(const u8 *data)
{
    const u8 *src;
    u32 zero = 0;
    s32 first, last;
    struct HuffFreq *p, *end;

    CpuFastSet(&zero, gHuffFreqs, CPU_FILL | 0x100);
    src = data;
    first = *src++;
    last = *src++;
    while (1) {
        p = &gHuffFreqs[first];
        end = &gHuffFreqs[last];
        while (p <= end) {
            p->count = *src++;
            p++;
        }
        first = *src++;
        last = *src++;
        if (first == 0)
            break;
    }
    src--;
    while ((u32)src & 3)
        src++;
    gHuffFreqs[END_OF_DATA].count = 1;
    return src;
}

void huff_unpack16(const u8 *src, void *dst)
{
    HuffDecoder decode;
    s32 root;
    const u8 *data;

    data = huff_read_freqs(src);
    root = huff_build_tree();
    if (!gHuffFunc)
        decode = (HuffDecoder)(huff_code + ((u32)huff_decode16 - (u32)huff_code) / 4);
    else
        decode = (HuffDecoder)(gHuffFunc + ((u32)huff_decode16 - (u32)huff_code) / 4);
    decode(data, dst, root);
}

void huff_unpack8(const u8 *src, void *dst)
{
    HuffDecoder decode;
    s32 root;
    const u8 *data;

    data = huff_read_freqs(src);
    root = huff_build_tree();
    if (!gHuffFunc)
        decode = (HuffDecoder)(huff_code + ((u32)huff_decode8 - (u32)huff_code) / 4);
    else
        decode = (HuffDecoder)(gHuffFunc + ((u32)huff_decode8 - (u32)huff_code) / 4);
    decode(data, dst, root);
}
