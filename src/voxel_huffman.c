/* Huffman codecs: the functions that differ from huffman.c */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"

#define END_OF_DATA 0x100
#define ESCAPE 0x101
#define ADAPTIVE_NODES 515
#define LEAF 0x8000

#define TREE_NODES 0x202
#define NO_NODE 0x201

struct AdaptiveNode {
    u32 count;
    s16 parent;
    u16 child;                  /* first of two, or LEAF | symbol */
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

extern const u32 huff_adaptive_decode8[];
extern const u32 huff_decode8[];
extern const u32 huff_adaptive_code_end[];
extern const u32 gHuffCodeEnd[];

extern u32 *gCodec1Func;
extern struct AdaptiveHuff *gHuffAdaptiveState;
extern struct HuffFreq *gHuffFreqs;
extern struct HuffNode *gHuffTree;
extern u32 *gHuffFunc;

void codec1_open(void)
{
    s32 size = (u32)huff_adaptive_code_end - (u32)huff_adaptive_decode8;

    gCodec1Func = heap_alloc(size, MEM_IWRAM);
    gHuffAdaptiveState = mem_alloc(sizeof(struct AdaptiveHuff), MEM_IWRAM);
    if (!gHuffAdaptiveState)
        gHuffAdaptiveState = heap_alloc(sizeof(struct AdaptiveHuff), 0);
    if (gCodec1Func)
        CpuSet(huff_adaptive_decode8, gCodec1Func, CPU_32BIT | (size / 4 & 0x1FFFFF));
}

void huff_open(void)
{
    s32 size = (u32)gHuffCodeEnd - (u32)huff_decode8;

    gHuffFunc = heap_alloc(size, MEM_IWRAM);
    gHuffFreqs = mem_alloc(TREE_NODES * sizeof(struct HuffFreq), MEM_IWRAM);
    if (!gHuffFreqs)
        gHuffFreqs = heap_alloc(TREE_NODES * sizeof(struct HuffFreq), 0);
    gHuffTree = mem_alloc(TREE_NODES * sizeof(struct HuffNode), MEM_IWRAM);
    if (!gHuffTree)
        gHuffTree = heap_alloc(TREE_NODES * sizeof(struct HuffNode), 0);
    if (gHuffFunc)
        CpuSet(huff_decode8, gHuffFunc, CPU_32BIT | (size / 4 & 0x1FFFFF));
}

/* Joins the two rarest nodes until one is left -> the root */
s32 huff_build_tree(void)
{
    s32 n, i, min, min2;
    struct HuffFreq *p;

    gHuffFreqs[NO_NODE].count = 0xFFFF;
    for (n = 0x101; ; n++) {
        min = NO_NODE;
        min2 = NO_NODE;
        p = gHuffFreqs;
        for (i = 0; i < n; p++, i++) {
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
    }
    n--;
    return n;
}

/* Halves the counts and builds the tree again */
void huff_adaptive_rebuild(struct AdaptiveHuff *h)
{
    s32 i, j, k, m;
    u32 count;
    u16 child;

    j = h->nodeCount - 1;
    for (i = j; i >= 0; i--) {
        child = h->nodes[i].child;
        if (child & LEAF) {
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
        child = h->nodes[i].child;
        if (child & LEAF)
            h->leaves[child & 0x7FFF] = i;
        else
            h->nodes[child].parent = h->nodes[child + 1].parent = i;
    }
}

#endif
