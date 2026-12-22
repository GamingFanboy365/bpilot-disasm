/* The two heaps of the voxel prototype: all of EWRAM, and what is left of IWRAM */
#ifdef VERSION_VOXEL
#include "voxel_heap.h"

#define EWRAM_FIRST ((struct VoxelHeapBlock *)0x02000000)
#define EWRAM_LAST ((struct VoxelHeapBlock *)0x0203FFF8)
#define IWRAM_FIRST ((struct VoxelHeapBlock *)0x03003B4C)
#define IWRAM_LAST ((struct VoxelHeapBlock *)0x030075F8)
#define NEXT(b) ((struct VoxelHeapBlock *)((u32 *)(b) + (b)->size))
#define PREV(b) ((struct VoxelHeapBlock *)((u32 *)(b) - (b)->prev))
#define CHECKSUM(b) ((b)->prev + (b)->size + (b)->flags + HEAP_MAGIC)

extern s32 gHeapBlockCount;

extern void heap_check(s32 unk0, s32 unk1, s32 what);
extern void heap_free_unlocked(struct VoxelHeapBlock *b);
extern void mem_fill32(u32 value, void *dst, s32 size);

void stub_08002D20(void)
{
}

void *heap_alloc(s32 size, u8 flags)
{
    return heap_alloc_block(size, flags);
}

void *mem_alloc(s32 size, u8 flags)
{
    return heap_alloc_block(size, flags);
}

s32 heap_block_check(void *p)
{
    struct VoxelHeapBlock *b = (struct VoxelHeapBlock *)p - 1;

    if ((CHECKSUM(b) & 0xFFFF) != b->checksum)
        return 0;
    return 1;
}

void heap_free_all_unlocked(void)
{
    heap_free_unlocked(EWRAM_FIRST);
    heap_free_unlocked(IWRAM_FIRST);
    gHeapBlockCount = 0;
}

s32 heap_free_total_iwram(void)
{
    struct VoxelHeapBlock *b = IWRAM_FIRST;
    s32 total = 0;
    s32 size;

    do {
        size = b->size << 2;
        if (!(b->flags & BLOCK_USED))
            total += size - 8;
        b = (struct VoxelHeapBlock *)((u8 *)b + size);
    } while (b->size);
    return total;
}

s32 heap_free_total_ewram(void)
{
    struct VoxelHeapBlock *b = EWRAM_FIRST;
    s32 total = 0;
    s32 size;

    do {
        size = b->size << 2;
        if (!(b->flags & BLOCK_USED))
            total += size - 8;
        b = (struct VoxelHeapBlock *)((u8 *)b + size);
    } while (b->size);
    return total;
}

s32 heap_largest_free(s32 flags)
{
    struct VoxelHeapBlock *b;
    s32 largest;
    s32 size;

    b = flags & MEM_IWRAM ? IWRAM_FIRST : EWRAM_FIRST;
    largest = 0;
    do {
        size = b->size * 4;
        if (!(b->flags & BLOCK_USED) && size - 8 >= largest)
            largest = size - 8;
        b = (struct VoxelHeapBlock *)((u8 *)b + size);
    } while (b->size);
    return largest;
}

void *mem_alloc_largest(s32 flags, s32 *size)
{
    *size = heap_largest_free(flags);
    return heap_alloc(*size, flags);
}

#endif
