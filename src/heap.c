/* The heap: blocks in a row, each with a checked header */
#include "heap.h"

#define FIRST_BLOCK ((struct HeapBlock *)gHeap)
#define LAST_BLOCK ((struct HeapBlock *)(gHeap + HEAP_SIZE - 8))
#define NEXT(b) ((struct HeapBlock *)((u32 *)(b) + (b)->size))
#define PREV(b) ((struct HeapBlock *)((u32 *)(b) - (b)->prev))
#define CHECKSUM(b) ((b)->prev + (b)->size + (b)->flags + HEAP_MAGIC)

void heap_init(void)
{
    struct HeapBlock *b = FIRST_BLOCK;

    b->prev = 0;
    b->size = (HEAP_SIZE - 8) / 4;
    b->flags = 0;
    b->checksum = CHECKSUM(b);
    b = LAST_BLOCK;
    b->prev = (HEAP_SIZE - 8) / 4;
    b->size = 0;
    b->flags = BLOCK_LOCKED | BLOCK_USED;
    b->checksum = CHECKSUM(b);
}

void heap_check(void)
{
}

void *mem_alloc_try(s32 size, u8 flags)
{
    return heap_alloc(size, flags);
}

void *mem_alloc(s32 size, u8 flags)
{
    return heap_alloc(size, flags);
}

void mem_unlock(void *p)
{
    struct HeapBlock *b = (struct HeapBlock *)p - 1;

    if ((CHECKSUM(b) & 0xFFFF) == b->checksum) {
        b->flags &= ~BLOCK_LOCKED;
        b->checksum = CHECKSUM(b);
    }
}

void mem_lock(void *p)
{
    struct HeapBlock *b = (struct HeapBlock *)p - 1;

    if ((CHECKSUM(b) & 0xFFFF) == b->checksum) {
        b->flags |= BLOCK_LOCKED;
        b->checksum = CHECKSUM(b);
    }
}

/* Marks the block free and merges it with free neighbours */
s32 mem_free(void *p)
{
    struct HeapBlock *b = (struct HeapBlock *)p - 1;
    struct HeapBlock *prev, *next;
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
    b->size = size;
    b->flags = 0;
    b->checksum = CHECKSUM(b);
    next = NEXT(b);
    next->prev = size;
    next->checksum = CHECKSUM(next);
    return 1;
}

s32 mem_size(void *p)
{
    struct HeapBlock *b = (struct HeapBlock *)p - 1;

    if ((CHECKSUM(b) & 0xFFFF) == b->checksum)
        return 1;
    return 0;
}

void heap_free_unlocked(void)
{
    struct HeapBlock *b = FIRST_BLOCK;
    struct HeapBlock *next;

    do {
        next = NEXT(b);
        if (!(b->flags & BLOCK_USED) || !(b->flags >> 1 & 1)) {
            b->flags = 0;
            b->checksum = CHECKSUM(b);
            if (!(next->flags & BLOCK_USED) || !(next->flags >> 1 & 1)) {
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
    gHeapBlockCount = 0;
}

s32 heap_free_total(void)
{
    struct HeapBlock *b = FIRST_BLOCK;
    s32 total = 0;
    s32 size;

    do {
        size = b->size * 4;
        if (!(b->flags & BLOCK_USED))
            total += size - 8;
        b = (struct HeapBlock *)((u8 *)b + size);
    } while (b->size);
    return total;
}

s32 heap_largest_free(void)
{
    struct HeapBlock *b = FIRST_BLOCK;
    s32 largest = 0;
    s32 size;

    do {
        size = b->size * 4;
        if (!(b->flags & BLOCK_USED) && size - 8 >= largest)
            largest = size - 8;
        b = (struct HeapBlock *)((u8 *)b + size);
    } while (b->size);
    return largest;
}

void *mem_alloc_largest(s32 flags, s32 *size)
{
    *size = heap_largest_free();
    return mem_alloc(*size, flags);
}
