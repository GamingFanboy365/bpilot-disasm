#ifndef FE_OBJECT_H
#define FE_OBJECT_H

#include "piece.h"

/* The head all objects of the front end share; positions in 1/256 pixel */
#define FE_OBJECT_HEAD \
    s32 x;                      \
    s32 unk4;                   \
    s32 y;                      \
    u8 unkC[0x1C];              \
    struct Piece *pieces;       \
    u8 unk2C[0x10];             \
    s32 type;                   \
    s32 unk40;

/* Types 1 and 2: Cheato pages or points, rolling to a new value */
struct Counter {
    FE_OBJECT_HEAD
    void (*update)(struct Counter *obj);        /* 0x44 */
    s32 value;
    s32 target;
    s32 stopX;                  /* 0x50 */
    s32 timer;
    char *text;
    s32 stay;
};

/* Type 3: "sold", "not enough pages" and so on */
struct ShopNotice {
    FE_OBJECT_HEAD
    void (*update)(struct ShopNotice *obj);     /* 0x44 */
    s32 text;
    s32 startY;
    s32 targetY;                /* 0x50 */
    s32 timer;
    s32 stay;
};

extern void *feobj_create(s32 type, s32 flags, s32 x, s32 y);
extern void feobj_kill(void *obj);
extern struct Piece *feobj_add_piece(struct Piece **pieces, s32 a1, s32 a2);
extern void piece_delete(struct Piece **pieces, struct Piece *piece);

#endif
