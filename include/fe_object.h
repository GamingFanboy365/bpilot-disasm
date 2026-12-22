#ifndef FE_OBJECT_H
#define FE_OBJECT_H

#include "types.h"

/* A sprite of an object, in a list */
struct Piece {
    u8 visible;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    u16 unk4;
    u8 unk6[6];
    s16 x;                      /* 0xC */
    s16 y;
    s16 unk10;
    s16 unk12;
    s16 unk14;
    s16 unk16;
    s16 unk18;
    u8 unk1A[6];
    s32 unk20;
    u8 unk24[8];
    struct Sprite *sprite;      /* 0x2C */
    struct Piece *next;
};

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
