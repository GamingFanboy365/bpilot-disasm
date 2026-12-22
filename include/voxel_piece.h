#ifndef VOXEL_PIECE_H
#define VOXEL_PIECE_H

#include "voxel_sprite.h"

/* Description of a sprite in a list, for the objects of the front end; the sprite itself exists only while it is visible */
struct Piece {
    u8 priority;
    u8 angle;
    u8 anim;
    u8 countAnim;               /* animation that frameCount belongs to, -1 none */
    s16 frame;                  /* 8.8 */
    s16 frameCount;
    s16 scaleX;
    s16 scaleY;
    s16 offsetX;
    s16 offsetY;
    s16 clipTop;                /* box that must touch the screen */
    s16 clipBottom;
    s16 clipLeft;
    s16 clipRight;
    s16 layer;
    s16 res;
    s16 palette;                /* -1: the one of the resource */
    s16 unk1E;
    s32 seqPos;                 /* 24.8, piece_seq_* */
    s32 seqPrev;
    u32 flags;
    struct Sprite *sprite;
    struct Piece *next;
    struct Piece *prev;
};

/* piece_seq_loop, piece_seq_once */
struct PieceSeq {
    u16 anim;
    s16 count;
    const u8 *frames;
};

/* piece_multiseq_loop, piece_multiseq_once */
struct PieceAnimSeq {
    s16 count;
    const u8 *frames;
    const u8 *anims;
};

#define PIECEF_HIDDEN 0x40
#define PIECEF_BACKWARDS 0x100

void piece_init(struct Piece *piece, s16 res);
void piece_list_append(struct Piece **list, struct Piece *piece);
void piece_list_unlink(struct Piece **list, struct Piece *piece);
void piece_draw(struct Piece *piece, s32 x, s32 y, u32 flags);
void piece_free_sprite(struct Piece *piece);

#endif
