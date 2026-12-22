/* The static Huffman codec: memory for the code, the counts and the tree */
#include "gba.h"

#define TREE_NODES 0x202

struct HuffFreq {
    u16 count;
    u16 unk2;
};

struct HuffNode {
    u16 children[2];
};

extern const u32 huff_code[] __asm__("huff_decode8");
extern const u32 huff_code_end[];
extern struct HuffFreq *gHuffFreqs;
extern struct HuffNode *gHuffTree;
extern u32 *gHuffFunc;

extern void *mem_alloc(s32 size, u8 flags);
extern void *mem_alloc_try(s32 size, u8 flags);

void huff_open(void)
{
    s32 size = (u8 *)huff_code_end - (u8 *)huff_code;

    gHuffFunc = mem_alloc(size, 4);
    gHuffFreqs = mem_alloc_try(sizeof(struct HuffFreq) * TREE_NODES, 4);
    if (!gHuffFreqs)
        gHuffFreqs = mem_alloc(sizeof(struct HuffFreq) * TREE_NODES, 0);
    gHuffTree = mem_alloc_try(sizeof(struct HuffNode) * TREE_NODES, 4);
    if (!gHuffTree)
        gHuffTree = mem_alloc(sizeof(struct HuffNode) * TREE_NODES, 0);
    if (gHuffFunc)
        CpuSet(huff_code, gHuffFunc, (size / 4 & 0x1FFFFF) | 0x04000000);
}
