/* OAM shadow, tile DMA queue */
#include "gba.h"
#include "sprite.h"

#define DMA_COPY32 0x84000000
#define OBJ_TILE(n) ((void *)(OBJ_VRAM + (n) * 32))

extern void LZ77UnCompVram(const void *src, void *dst);
extern void RLUnCompVram(const void *src, void *dst);

void oam_put32(u32 attr01, u32 attr2)
{
    gOamNext->attr01 = attr01;
    gOamNext->attr2 = attr2;
    gOamNext++;
}

/* Hides the entries that are left and starts again */
void oam_flush(void)
{
    struct OamEntry *p = gOamNext;
    struct OamEntry *end = gOamEnd;

    while (p < end) {
        p->attr01 = 0x200;
        p->attr2 = 0;
        p++;
    }
    gOamAffineCount = 1;
    gOamNext = gOamShadow;
}

s32 oam_affine_add(s16 pa, s16 pb, s16 pc, s16 pd)
{
    u16 *p;

    if (gOamAffineCount > 31)
        gOamAffineCount = 31;
    p = &gOamShadow[gOamAffineCount * 4].affine;
    p[0] = pa;
    p[4] = pb;
    p[8] = pc;
    p[12] = pd;
    gOamAffineCount++;
    return gOamAffineCount - 1;
}

void tile_dma_queue(const void *src, s32 tile, s32 size, s32 flags)
{
    if (gTileDmaCount < 64) {
        struct TileDma *p = &gTileDmaList[gTileDmaCount];

        p->flags = flags;
        p->src = src;
        p->size = size;
        p->tile = tile;
        gTileDmaCount++;
    }
}

void oam_dma_commit(void)
{
    s32 i;

    REG_DMA3->src = gOamShadow;
    REG_DMA3->dst = (void *)OAM;
    REG_DMA3->cnt = DMA_COPY32 | 0x400 / 4;
    REG_DMA3->cnt;
    for (i = 0; i < gTileDmaCount; i++) {
        const u8 *src = gTileDmaList[i].src;
        s32 tile = gTileDmaList[i].tile;
        s32 size = gTileDmaList[i].size;

        if (gTileDmaList[i].flags & 1) {
            switch ((u32)*src >> 4) {
            case 0:
                REG_DMA3->src = src + 4;
                REG_DMA3->dst = OBJ_TILE(tile);
                REG_DMA3->cnt = DMA_COPY32 | size / 4;
                REG_DMA3->cnt;
                break;
            case 1:
                LZ77UnCompVram(src, OBJ_TILE(tile));
                break;
            case 3:
                RLUnCompVram(src, OBJ_TILE(tile));
                break;
            }
        } else {
            REG_DMA3->src = src;
            REG_DMA3->dst = OBJ_TILE(tile);
            REG_DMA3->cnt = DMA_COPY32 | size / 4;
            REG_DMA3->cnt;
        }
    }
    gTileDmaCount = 0;
}

void oam_commit_cpu(void)
{
    s32 i;

    CpuSet(gOamShadow, (void *)OAM, CPU_32BIT | 0x400 / 4);
    for (i = 0; i < gTileDmaCount; i++) {
        const u8 *src = gTileDmaList[i].src;
        s32 tile = gTileDmaList[i].tile;
        s32 size = gTileDmaList[i].size;

        if (gTileDmaList[i].flags & 1) {
            switch ((u32)*src >> 4) {
            case 0:
                CpuSet(src + 4, OBJ_TILE(tile), size >> 1);
                break;
            case 1:
                LZ77UnCompVram(src, OBJ_TILE(tile));
                break;
            case 3:
                RLUnCompVram(src, OBJ_TILE(tile));
                break;
            }
        } else {
            CpuSet(src, OBJ_TILE(tile), size >> 1);
        }
    }
    gTileDmaCount = 0;
}

/* Queues the tiles of a frame */
void spr_queue_tiles(struct Sprite *spr, struct SprAnim *cur, struct SprFrame *curFrame)
{
    s32 tile;
    s32 count;
    s32 *src;

    if (spr->flags & SPRF_SHARED) {
        tile = gSharedTiles[spr->sharedIndex].tile;
        if (spr->flags & SPRF_MULTI) {
            struct SprAnim *anim = SPR_ANIM(spr->data, spr->anim);
            s32 n = spr->frame >> 8;
            struct SprFrame *frame = &anim->frames[n];
            u8 *base = (u8 *)anim + anim->frames[0].tiles;
            u8 *p;

            if (spr->flags & SPRF_TILES_RAW) {
                s32 i;

                p = base;
                for (i = 0; i < n; i++) {
                    u32 *head = (u32 *)((u8 *)anim + anim->frames[i].tiles);

                    p += *head >> 8;
                }
            } else {
                p = (u8 *)anim + frame->tiles;
            }
            tile += (u32)(p - base) / 32;
        }
    } else {
        tile = spr->tile;
    }
    src = (s32 *)((u8 *)cur + curFrame->tiles);
    if (!(spr->flags & SPRF_TILES_RAW)) {
        count = curFrame->tileSize;
        if (!(spr->flags & SPRF_SHARED_TILES))
            tile_dma_queue(src, tile, count, 0);
    } else {
        count = *src;
        tile_dma_queue(src, tile, count >> 8, 1);
    }
}
