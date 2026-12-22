#ifndef VOXEL_ASSET_H
#define VOXEL_ASSET_H

#include "types.h"

/* types of assets; the table is in the order of the banks */
#define ASSET_PALETTE 0
#define ASSET_SPRITE 1
#define ASSET_LAYOUT 6
#define ASSET_COURSE 7
#define ASSET_TEXT 8

/* An asset starts with a word: compression in bits 4-7, size in the upper 24 bits */
extern u32 *asset_get_ptr(s32 type, s32 index);
extern void asset_load_to(void *dst, s32 type, s32 index, u32 *sizeOut);
extern void *asset_load(s32 type, s32 index, s32 memflags, u32 *sizeOut);
extern void *asset_load_or_ptr(s32 type, s32 index, s32 memflags, u32 *sizeOut);
extern void *asset_palette_load(s32 id, u32 *row, u32 *size);
extern void *asset_unpack(u32 *asset, s32 memflags, u32 *sizeOut);
extern s32 asset_get_compression(s32 type, s32 index);
extern u32 asset_get_size(s32 type, s32 index);

extern void text_blocks_clear(void);
extern void text_blocks_free(void);
extern void text_block_load(s32 id, s32 memflags);
extern u8 *text_get(s32 id, u32 *info);

#endif
