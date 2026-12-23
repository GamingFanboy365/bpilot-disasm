#ifndef FEOBJ_H
#define FEOBJ_H

#include "piece.h"

/* Record of a layout (resource type 6) */
struct FeRecord {
    u16 bits;                   /* 0-2 ?, 3 and 8 must be set for the object to be created */
    s16 type;
    s16 x;                      /* pixels */
    s16 y;
};

/* What all objects of the front end start with; positions are pixels * 256 */
struct FeObj {
    s32 x;
    s32 z;
    s32 y;
    u8 unkC[0x10];
    u16 id;
    u8 unk1E[2];
    u32 flags;                  /* bits 0-7 for piece_draw_clipped */
    u8 unk24[4];                /* viewMargin in the voxel prototype; feobj_cull_list, left over from there, reads it */
    struct Piece *pieces;
    struct FeRecord *record;
    struct FeObj *next;
    struct FeObj *prev;
    u8 unk38[4];
    s32 type;                   /* -1: destroyed */
    u8 unk40;                   /* set by field40_set, which nothing calls */
};

#define FEOBJF_LISTED 0x100
#define FEOBJF_UNK400 0x400
#define FEOBJF_KILL 0x800       /* destroyed by the next feobj_update_all */

struct FeObjType {
    s32 id;
    s16 sprite;                 /* -1: none */
    void (*init)(struct FeObj *obj);
    void (*update)(struct FeObj *obj);
    void (*destroy)(struct FeObj *obj);
    u8 recordSize;
    u16 size;
};

extern const struct FeObjType gFeObjTypes[4];
extern struct FeObj *gFeObjHead;
extern struct FeObj *gFeObjTail;

extern struct FeObj *feobj_create(s32 type, u32 memflags, s32 x, s32 y);
extern void feobj_destroy(struct FeObj *obj);
extern struct Piece *feobj_add_piece(struct Piece **list, s32 res, s32 a2);

#endif
