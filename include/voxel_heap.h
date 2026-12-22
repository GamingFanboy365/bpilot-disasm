#ifndef VOXEL_HEAP_H
#define VOXEL_HEAP_H

#include "types.h"

/* Sizes count in words and include the header */
struct VoxelHeapBlock {
    u16 prev;                   /* size of the block before */
    u16 size;                   /* 0 in the last header */
    u16 flags;
    u16 checksum;               /* sum of the other three + HEAP_MAGIC */
};

#define HEAP_MAGIC 0xABAB
#define BLOCK_USED 1
#define BLOCK_LOCKED 2          /* heap_free_unlocked keeps it */

/* flags of heap_alloc */
#define MEM_LOCKED 2
#define MEM_IWRAM 4
#define MEM_CLEAR 8

extern s32 gHeapBlockCount;

extern void *heap_alloc(s32 size, u8 flags);
extern void *mem_alloc(s32 size, u8 flags);
extern void *heap_alloc_block(s32 size, u8 flags);
extern s32 heap_free(void *p);
extern s32 mem_free_checked(void *p);
extern void heap_check(s32 unk0, s32 unk1, s32 what);
extern s32 heap_largest_free(s32 flags);

#endif
