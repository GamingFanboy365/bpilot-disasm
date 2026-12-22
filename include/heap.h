#ifndef HEAP_H
#define HEAP_H

#include "types.h"

#define HEAP_SIZE 0x23000

/* Sizes count in words and include the header */
struct HeapBlock {
    u16 prev;           /* size of the block before */
    u16 size;           /* 0 in the last header */
    u16 flags;
    u16 checksum;       /* sum of the other three + HEAP_MAGIC */
};

#define HEAP_MAGIC 0xABAB
#define BLOCK_USED 1
#define BLOCK_LOCKED 2          /* heap_free_unlocked keeps it */

/* flags of mem_alloc */
#define MEM_LOCKED 2
#define MEM_SPLIT 4             /* split off the rest even if it is small */
#define MEM_CLEAR 8

extern u8 gHeap[HEAP_SIZE];
extern s32 gHeapBlockCount;

extern void *heap_alloc(s32 size, u8 flags);
extern void *mem_alloc_try(s32 size, u8 flags);
extern void *mem_alloc(s32 size, u8 flags);
extern s32 mem_free(void *p);
extern s32 mem_free_checked(void *p);
extern s32 heap_largest_free(void);
extern void mem_fill32(u32 value, void *dst, s32 size);

#endif
