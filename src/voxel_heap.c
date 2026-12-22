/* The two heaps of the voxel prototype: all of EWRAM, and what is left of IWRAM */
#ifdef VERSION_VOXEL
#include "voxel_heap.h"

#define EWRAM_FIRST ((struct VoxelHeapBlock *)0x02000000)
#define EWRAM_LAST ((struct VoxelHeapBlock *)0x0203FFF8)
#define IWRAM_FIRST gHeapIwram
#define IWRAM_LAST ((struct VoxelHeapBlock *)0x030075F8)
#define NEXT(b) ((struct VoxelHeapBlock *)((u32 *)(b) + (b)->size))
#define PREV(b) ((struct VoxelHeapBlock *)((u32 *)(b) - (b)->prev))
#define CHECKSUM(b) ((b)->prev + (b)->size + (b)->flags + HEAP_MAGIC)

extern s32 gHeapBlockCount;
extern struct VoxelHeapBlock gHeapIwram[];     /* the linker puts it behind the variables */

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
    b->size = (u32 *)IWRAM_LAST - (u32 *)IWRAM_FIRST;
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

/* Marks the block free and merges it with free neighbours */
s32 heap_free(void *p)
{
    struct VoxelHeapBlock *b = p;
    struct VoxelHeapBlock *prev, *next;
    s32 size;

    b--;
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

static inline u32 block_used(struct VoxelHeapBlock *b)
{
    return b->flags & BLOCK_USED;
}

static inline u32 block_locked(struct VoxelHeapBlock *b)
{
    return b->flags & BLOCK_LOCKED;
}

void heap_free_unlocked(struct VoxelHeapBlock *b)
{
    struct VoxelHeapBlock *next;

    do {
        next = NEXT(b);
        if (!block_used(b) || !block_locked(b)) {
            b->flags = 0;
            b->checksum = CHECKSUM(b);
            if (!block_used(next) || !block_locked(next)) {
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

s32 mem_free_checked(void *p)
{
    if (((u32)p >= 0x02000000 && (u32)p < 0x02040000) || (p >= (void *)IWRAM_FIRST && p < (void *)0x03007600)) {
        heap_free(p);
        return 1;
    }
    return 0;
}

/* Gives back what lies behind end */
void mem_shrink(void *p, void *end)
{
    struct VoxelHeapBlock *b = (struct VoxelHeapBlock *)p - 1;
    struct VoxelHeapBlock *next, *after, *rest;
    s32 size, left;

    size = (u8 *)end - (u8 *)p;
    size = (size + 3) & ~3;
    size += 8;
    left = b->size * 4 - size;

    if (left == 0)
        return;
    next = NEXT(b);
    if (next != b && !(next->flags & BLOCK_USED)) {
        after = NEXT(next);
        if (after != next) {
            after->prev += left >> 2;
            after->checksum = CHECKSUM(after);
        }
        b->size -= left >> 2;
        b->checksum = CHECKSUM(b);
        rest = NEXT(b);
        rest->flags = next->flags;
        rest->prev = size >> 2;
        rest->size = next->size + (left >> 2);
        rest->checksum = CHECKSUM(rest);
        next->flags = 0;
        next->prev = 0;
        next->size = 0;
        next->checksum = 0;
    } else {
        struct VoxelHeapBlock *last;

        last = (struct VoxelHeapBlock *)((u8 *)b + size);
        last->flags = b->flags & ~BLOCK_USED;
        left >>= 2;
        last->size = left;
        size >>= 2;
        last->prev = size;
        last->checksum = CHECKSUM(last);
        if (next != b) {
            next->prev = left;
            next->checksum = CHECKSUM(next);
        }
        b->size = size;
        b->checksum = CHECKSUM(b);
    }
}

/* The smallest free block that fits; big ones are cut from its end. A rest under 256 bytes (EWRAM) or 4 (IWRAM) stays with the block */
void *heap_alloc_block(s32 size, u8 flags)
{
    struct VoxelHeapBlock *b, *best, *rest;
    s32 blockSize, need;

    size = (size + 3) & ~3;
    best = NULL;
    if (size > 0x7FFF) {
        s32 bestSize, whole;

        b = flags & MEM_IWRAM ? IWRAM_LAST : EWRAM_LAST;
        bestSize = 0x40000;
        need = size + sizeof(struct VoxelHeapBlock);
        while ((blockSize = b->prev) != 0) {
            blockSize *= 4;
            b = (struct VoxelHeapBlock *)((u8 *)b - blockSize);
            if (!(b->flags & BLOCK_USED) && need <= blockSize && blockSize < bestSize) {
                bestSize = blockSize;
                best = b;
            }
        }
        if (best) {
            blockSize = best->size * 4;
            whole = 0;
            if (flags & MEM_IWRAM) {
                if (blockSize <= size + sizeof(struct VoxelHeapBlock) + 4)
                    whole = 1;
            } else {
                if ((u32)blockSize <= size + 0x100)
                    whole = 1;
            }
            if (whole) {
                best->flags = (flags & MEM_LOCKED) | BLOCK_USED;
                b = best;
            } else {
                best->size -= (size + 8) >> 2;
                b = NEXT(best);
                b->prev = best->size;
                b->size = (blockSize >> 2) - b->prev;
                b->flags = (flags & MEM_LOCKED) | BLOCK_USED;
                b->checksum = CHECKSUM(b);
                rest = NEXT(b);
                rest->prev = b->size;
                rest->checksum = CHECKSUM(rest);
            }
            best->checksum = CHECKSUM(best);
            heap_check(0, 0, 0);
            if (flags & MEM_CLEAR)
                mem_fill32(0, b + 1, size);
            gHeapBlockCount++;
            return b + 1;
        }
    } else {
        s32 bestSize, whole;

        b = flags & MEM_IWRAM ? IWRAM_FIRST : EWRAM_FIRST;
        bestSize = 0x40000;
        need = size + sizeof(struct VoxelHeapBlock);
        while ((blockSize = b->size) != 0) {
            blockSize *= 4;
            if (!(b->flags & BLOCK_USED) && need <= blockSize && blockSize < bestSize) {
                bestSize = blockSize;
                best = b;
            }
            b = (struct VoxelHeapBlock *)((u8 *)b + blockSize);
        }
        if (best) {
            blockSize = best->size * 4;
            whole = 0;
            if (flags & MEM_IWRAM) {
                if (blockSize <= size + sizeof(struct VoxelHeapBlock) + 4)
                    whole = 1;
            } else {
                if ((u32)blockSize <= size + 0x100)
                    whole = 1;
            }
            if (whole) {
                best->flags = (flags & MEM_LOCKED) | BLOCK_USED;
            } else {
                best->size = (size + 8) >> 2;
                best->flags = (flags & MEM_LOCKED) | BLOCK_USED;
                b = NEXT(best);
                b->prev = best->size;
                b->size = (blockSize >> 2) - b->prev;
                b->flags = 0;
                b->checksum = CHECKSUM(b);
                rest = NEXT(b);
                rest->prev = b->size;
                rest->checksum = CHECKSUM(rest);
            }
            best->checksum = CHECKSUM(best);
            heap_check(0, 0, 0);
            if (flags & MEM_CLEAR)
                mem_fill32(0, best + 1, size);
            gHeapBlockCount++;
            return best + 1;
        }
    }
    return NULL;
}
#endif
