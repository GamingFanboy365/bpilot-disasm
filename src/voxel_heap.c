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

extern void heap_check(s32 unk0, s32 unk1, s32 what);
extern void heap_free_unlocked(struct VoxelHeapBlock *b);
extern void mem_fill32(u32 value, void *dst, s32 size);

void heap_init(void)
{
    struct VoxelHeapBlock *b = EWRAM_FIRST;
    s32 size;

    b->prev = 0;
    b->size = ((u8 *)EWRAM_LAST - (u8 *)EWRAM_FIRST) / 4;
    b->flags = 0;
    b->checksum = CHECKSUM(b);
    b = NEXT(b);
    b->prev = ((u8 *)EWRAM_LAST - (u8 *)EWRAM_FIRST) / 4;
    b->size = 0;
    b->flags = BLOCK_LOCKED | BLOCK_USED;
    b->checksum = CHECKSUM(b);
    b = IWRAM_FIRST;
    b->prev = 0;
    b->size = (u32 *)IWRAM_LAST - (u32 *)b;
    b->flags = 0;
    b->checksum = CHECKSUM(b);
    size = b->size;
    b = NEXT(b);
    b->prev = size;
    b->size = 0;
    b->flags = BLOCK_LOCKED | BLOCK_USED;
    b->checksum = CHECKSUM(b);
    heap_check(0, 0, 2);
}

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

/* Marks the block free and merges it with free neighbours */
s32 heap_free(void *p)
{
    struct VoxelHeapBlock *b = (struct VoxelHeapBlock *)p - 1;
    struct VoxelHeapBlock *prev, *next;
    s32 size;

    if ((CHECKSUM(b) & 0xFFFF) != b->checksum)
        return 0;
    prev = PREV(b);
    next = NEXT(b);
    if (prev != b && !(prev->flags & BLOCK_USED)) {
        if (!(next->flags & BLOCK_USED)) {
            size = prev->size + b->size + next->size;
            next->checksum = 0;
        } else {
            size = prev->size + b->size;
        }
        b->checksum = 0;
        b = prev;
    } else if (!(next->flags & BLOCK_USED)) {
        size = b->size + next->size;
        next->checksum = 0;
    } else {
        size = b->size;
    }
    b->flags = 0;
    b->size = size;
    b->checksum = CHECKSUM(b);
    next = NEXT(b);
    next->prev = size;
    next->checksum = CHECKSUM(next);
    heap_check(0, 0, 1);
    return 1;
}

s32 heap_block_check(void *p)
{
    struct VoxelHeapBlock *b = (struct VoxelHeapBlock *)p - 1;

    if ((CHECKSUM(b) & 0xFFFF) != b->checksum)
        return 0;
    return 1;
}

void heap_free_unlocked(struct VoxelHeapBlock *b)
{
    struct VoxelHeapBlock *next;

    do {
        next = NEXT(b);
        if (!(b->flags & BLOCK_USED) || !(b->flags & BLOCK_LOCKED)) {
            b->flags = 0;
            b->checksum = CHECKSUM(b);
            if (!(next->flags & BLOCK_USED) || !(next->flags & BLOCK_LOCKED)) {
                b->size += next->size;
                b->checksum = CHECKSUM(b);
                next->flags = 0;
                next = NEXT(b);
                next->prev = b->size;
                next->checksum = CHECKSUM(next);
            } else {
                b->checksum = CHECKSUM(b);
                b = next;
            }
        } else {
            b = next;
        }
    } while (b->size);
}

void heap_free_all_unlocked(void)
{
    heap_free_unlocked(EWRAM_FIRST);
    heap_free_unlocked(IWRAM_FIRST);
    gHeapBlockCount = 0;
}

s32 mem_free_checked(void *p)
{
    if (((u32)p >= 0x02000000 && (u32)p < 0x02040000) || (p >= (void *)0x03003B4C && p < (void *)0x03007600)) {
        heap_free(p);
        return 1;
    }
    return 0;
}

s32 heap_free_total_iwram(void)
{
    struct VoxelHeapBlock *b = IWRAM_FIRST;
    s32 total = 0;
    s32 size;

    do {
        size = b->size * 4;
        if (!(b->flags & BLOCK_USED))
            total = total - 8 + size;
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
        size = b->size * 4;
        if (!(b->flags & BLOCK_USED))
            total = total - 8 + size;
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
