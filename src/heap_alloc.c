/* The heap: getting a block and giving back its end */
#include "heap.h"

#define FIRST_BLOCK ((struct HeapBlock *)gHeap)
#define LAST_BLOCK ((struct HeapBlock *)(gHeap + HEAP_SIZE - 8))
#define NEXT(b) ((struct HeapBlock *)((u32 *)(b) + (b)->size))
#define CHECKSUM(b) ((b)->prev + (b)->size + (b)->flags + HEAP_MAGIC)

/* The smallest free block that fits. Big ones are looked for from the end of the heap and cut from the end of
   the free block. A rest under 256 bytes stays with the block: MEM_SPLIT is cleared, so its test never succeeds */
void *heap_alloc(s32 size, u8 flags)
{
    s32 split;
    struct HeapBlock *b, *best, *rest;
    s32 blockSize, need;

    size = (size + 3) & ~3;
    flags &= ~MEM_SPLIT;
    best = NULL;
    if (size > 0x7FFF) {
        s32 bestSize, whole;

        split = flags >> 2;
        b = LAST_BLOCK;
        bestSize = 0x40000;
        need = size + sizeof(struct HeapBlock);
        while ((blockSize = b->prev) != 0) {
            blockSize *= 4;
            b = (struct HeapBlock *)((u8 *)b - blockSize);
            if (!(b->flags & BLOCK_USED) && need <= blockSize && blockSize < bestSize) {
                bestSize = blockSize;
                best = b;
            }
        }
        if (best) {
            blockSize = best->size * 4;
            whole = 0;
            if (split & 1) {
                if (blockSize <= size + sizeof(struct HeapBlock) + 4)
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
            if (flags & MEM_CLEAR)
                mem_fill32(0, b + 1, size);
            gHeapBlockCount++;
            return b + 1;
        }
    } else {
        s32 bestSize, whole;

        split = flags >> 2;
        b = FIRST_BLOCK;
        bestSize = 0x40000;
        need = size + sizeof(struct HeapBlock);
        while ((blockSize = b->size) != 0) {
            blockSize *= 4;
            if (!(b->flags & BLOCK_USED) && need <= blockSize && blockSize < bestSize) {
                bestSize = blockSize;
                best = b;
            }
            b = (struct HeapBlock *)((u8 *)b + blockSize);
        }
        if (best) {
            blockSize = best->size * 4;
            whole = 0;
            if (split & 1) {
                if (blockSize <= size + sizeof(struct HeapBlock) + 4)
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
            if (flags & MEM_CLEAR)
                mem_fill32(0, best + 1, size);
            gHeapBlockCount++;
            return best + 1;
        }
    }
    return NULL;
}

/* Gives back what lies behind end */
void mem_shrink(void *p, void *end)
{
    struct HeapBlock *b = (struct HeapBlock *)p - 1;
    struct HeapBlock *next, *after, *rest;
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
        struct HeapBlock *last;

        last = (struct HeapBlock *)((u8 *)b + size);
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
