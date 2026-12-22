#ifndef RESOURCE_H
#define RESOURCE_H

#include "types.h"

#define RES_PALETTE 0
#define RES_SPRITE 1
#define RES_LAYOUT 6
#define RES_TEXT 8

/* A resource starts with a word: compression in bits 4-7, size in the upper 24 bits */
extern u32 *res_get(s32 type, s32 index);
extern void *res_load(s32 type, s32 index, s32 memflags, u32 *size);
extern void *res_load_or_ptr(s32 type, s32 index, s32 memflags, u32 *size);
extern void *res_palette_load(s32 id, u32 *row, u32 *size);

#endif
