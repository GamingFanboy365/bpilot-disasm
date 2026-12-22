/* Sprite frames, ARM code in IWRAM */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"

/* Frames wanted by the sprites of a picture; with the two caches a binary tree by address */
struct RsprQueue {
    /* 000 */ s32 count;
    /* 004 */ const u16 *frames[64];
    /* 104 */ s32 nextTile;
};

/* order of the OAM entries */
struct OamLink {
    u8 entry;
    u8 unk1[3];
};

struct Oam {
    u16 attr[3];
    u16 affine;
};

extern struct RsprQueue gRsprQueue[3];
extern struct OamLink *gRsprBuffer1;
extern struct Oam *gRsprBuffer2;
extern u16 gRsprCache1[64];     /* tile of a frame in the queue */
extern u8 gRsprCache2[64];      /* the lower address */
extern u8 gRsprCache3[64];      /* the higher address */
extern s32 gRsprFirstTile;

/* returns the number of tiles */
s32 rspr_unpack_frame_vram(const u16 *frame, s32 tile)
{
    const u16 *src = frame;
    u8 *dst = (u8 *)(OBJ_VRAM | tile << 5);
    u16 header = *src++;
    s32 tiles, size;
    u32 code, value;

    if (!(header >> 15)) {
        code = frame[1];
        src++;
        if (code == 0) {
            tiles = header & 0x3FF;
        } else {
            for (;;) {
                if (code & 0x80) {
                    code = (code & 0x7F) + 1;
                    size = code * 2;
                    iwram_copy16(src, dst, size);
                    src = (const u16 *)((const u8 *)src + size);
                } else {
                    value = code >> 8;
                    code = (code & 0x7F) + 1;
                    size = code * 2;
                    iwram_fill16(value | value << 8, dst, size);
                }
                dst += size;
                code = *src++;
                if (code == 0) {
                    tiles = header & 0x3FF;
                    break;
                }
            }
        }
    } else {
        tiles = header & 0x3FF;
        iwram_copy16(src, dst, tiles * 32);
    }
    return tiles;
}

void rspr_upload_frames(void)
{
    struct Oam *entries = gRsprBuffer2 + gShowBuffer * 128;
    struct OamLink *link = gRsprBuffer1 + gShowBuffer * 128;
    struct RsprQueue *queue;
    struct Oam *src;
    u16 *affine, *dst;
    s32 i, tile;

    dst = (u16 *)OAM;
    i = 128;
    while (i--) {
        src = &entries[link->entry];
        link++;
        *(u32 *)dst = *(u32 *)src;
        dst += 2;
        *dst = src->attr[2];
        dst += 2;
    }
    affine = &entries->affine;
    dst = (u16 *)(OAM + 6);
    i = 32;
    while (i--) {
        dst[0] = affine[0];
        dst[4] = affine[4];
        dst[8] = affine[8];
        dst[12] = affine[12];
        affine += 16;
        dst += 16;
    }
    queue = &gRsprQueue[gShowBuffer];
    tile = gRsprFirstTile;
    for (i = 0; i < queue->count; i++)
        tile += rspr_unpack_frame_vram(queue->frames[i], tile);
}

/* returns the first tile the frame will have */
s32 rspr_queue_frame(const u8 *file, s32 frame)
{
    struct RsprQueue *queue = &gRsprQueue[gDrawBuffer];
    const u16 *table = (const u16 *)(file + *(const u16 *)file);
    const u16 *gfx = (const u16 *)((const u8 *)table + table[frame] * 16);
    const u16 *entry;
    s32 i, parent, slot;

    if (queue->count > 0) {
        i = 0;
        do {
            entry = queue->frames[i];
            parent = i;
            if (entry == gfx)
                return gRsprCache1[i];
            if (entry < gfx)
                i = gRsprCache2[i];
            else
                i = gRsprCache3[i];
        } while (i != 0);
        if (entry < gfx)
            gRsprCache2[parent] = queue->count;
        else
            gRsprCache3[parent] = queue->count;
    }
    slot = queue->count++;
    queue->frames[slot] = gfx;
    gRsprCache1[slot] = queue->nextTile;
    gRsprCache2[slot] = gRsprCache3[slot] = 0;
    queue->nextTile += gfx[0] & 0x3FF;
    return gRsprCache1[slot];
}

const u16 *rspr_frame_info(const u8 *file, s32 frame)
{
    const u8 *table = file + ((const u16 *)file)[1];

    return (const u16 *)(((const u16 *)table)[frame] + table);
}
