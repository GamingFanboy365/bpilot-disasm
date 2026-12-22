/* Pieces: descriptions of sprites in a list, for the objects */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_piece.h"

/* Looks the number of frames up again after a change of the animation */
#define PIECE_COUNT_UPDATE(piece)                                                  \
    if ((piece)->anim != (piece)->countAnim) {                                     \
        (piece)->frameCount = sprite_res_frame_count((piece)->res, (piece)->anim); \
        (piece)->countAnim = (piece)->anim;                                        \
    }

void piece_init(struct Piece *piece, s16 res)
{
    gMemFillFunc(0, piece, sizeof(struct Piece));
    piece->sprite = NULL;
    piece->res = res;
    piece->palette = -1;
    piece->scaleX = 0x100;
    piece->scaleY = 0x100;
    piece->countAnim = -1;
    piece->layer = -1;
    piece->priority = gObjPriority;
    piece->clipLeft = -40;
    piece->clipRight = 40;
    piece->clipTop = -40;
    piece->clipBottom = 40;
}

s32 piece_frame_count(struct Piece *piece)
{
    PIECE_COUNT_UPDATE(piece);
    return piece->frameCount;
}

struct Piece *piece_add(struct Piece **list, s32 res, u8 memFlags)
{
    struct Piece *piece = heap_alloc(sizeof(struct Piece), memFlags | 8);

    piece_init(piece, res);
    piece_list_append(list, piece);
    return piece;
}

void piece_destroy(struct Piece **list, struct Piece *piece)
{
    piece_list_unlink(list, piece);
    heap_free(piece);
}

void piece_draw(struct Piece *piece, s32 x, s32 y, u32 flags)
{
    struct Sprite *spr = piece->sprite;

    if (!spr) {
        if (piece->palette == -1)
            spr = sprite_create_ptr(piece->res);
        else
            spr = sprite_create_p(piece->res, piece->palette);
    }
    if (spr) {
        sprite_set_palette_p(spr, piece->palette);
        sprite_set_scale_p(spr, (u16)piece->scaleX, (u16)piece->scaleY, piece->angle);
        sprite_set_layer_p(spr, (u16)piece->layer, piece->priority);
        sprite_set_anim_p(spr, piece->anim, piece->frame);
        flags |= piece->flags & 0xFF;
        if (flags & 1)
            x -= piece->offsetX;
        else
            x += piece->offsetX;
        if (flags & 2)
            y -= piece->offsetY;
        else
            y += piece->offsetY;
        sprite_set_pos_flags_p(spr, x, y, flags);
    }
    piece->sprite = spr;
}

void piece_free_sprite(struct Piece *piece)
{
    if (piece->sprite) {
        sprite_free_p(piece->sprite);
        piece->sprite = NULL;
    }
}

void piece_draw_clipped(struct Piece *piece, s32 x, s32 y, u32 flags)
{
    if ((flags & PIECEF_HIDDEN) || x + piece->clipLeft > 240)
        piece_free_sprite(piece);
    else if (x + piece->clipRight < 0 || y + piece->clipTop > 160 || y + piece->clipBottom < 0)
        piece_free_sprite(piece);
    else
        piece_draw(piece, x, y, flags);
}

void piece_list_free_sprites(struct Piece *piece)
{
    for (; piece; piece = piece->next) {
        if (piece->sprite) {
            sprite_free_p(piece->sprite);
            piece->sprite = NULL;
        }
    }
}

s32 piece_anim_once(struct Piece *piece, s32 speed)
{
    s32 count;
    s32 ended;

    PIECE_COUNT_UPDATE(piece);
    count = piece->frameCount;
    ended = 0;
    piece->frame += speed;
    if (speed >= 0) {
        if (piece->frame >= count << 8) {
            ended = 1;
            piece->frame -= speed;
        }
    } else if (piece->frame < 0) {
        ended = 1;
        piece->frame -= speed;
    }
    return ended;
}

s32 piece_anim_once_range(struct Piece *piece, s32 speed, s32 first, s32 last)
{
    s32 ended;

    PIECE_COUNT_UPDATE(piece);
    last++;
    ended = 0;
    piece->frame += speed;
    if (speed >= 0) {
        if (piece->frame >= last << 8) {
            ended = 1;
            piece->frame -= speed;
        }
    } else if (piece->frame < first << 8) {
        ended = 1;
        piece->frame -= speed;
    }
    return ended;
}

void piece_anim_loop_range(struct Piece *piece, s32 speed, s32 first, s32 last)
{
    PIECE_COUNT_UPDATE(piece);
    piece->frame += speed;
    if (speed >= 0) {
        while (piece->frame >> 8 > last)
            piece->frame -= (last - first + 1) << 8;
    } else {
        while (piece->frame >> 8 > first)
            piece->frame += (last - first + 1) << 8;
    }
}

void piece_anim_pingpong(struct Piece *piece, s32 speed)
{
    s32 count;

    PIECE_COUNT_UPDATE(piece);
    count = piece->frameCount;
    if (piece->flags & PIECEF_BACKWARDS)
        speed = -speed;
    piece->frame += speed;
    if (speed >= 0) {
        if (piece->frame >= count << 8) {
            piece->frame = ((count - 1) << 8) - speed;
            piece->flags ^= PIECEF_BACKWARDS;
        }
    } else if (piece->frame < 0) {
        piece->frame = 0x100 - speed;
        piece->flags ^= PIECEF_BACKWARDS;
    }
}

/* Back and forth between two frames; first > last: over the end of the animation */
void piece_anim_pingpong_range(struct Piece *piece, s32 speed, s32 first, s32 last)
{
    s32 count;
    s32 old;
    s32 mode;

    PIECE_COUNT_UPDATE(piece);
    count = piece->frameCount;
    mode = 0;
    if (first > last) {
        if (speed < 0) {
            s32 t = first;

            first = last;
            last = t;
        } else {
            mode = 1;
        }
    } else if (first < last && speed < 0) {
        mode = 2;
    }
    if (piece->flags & PIECEF_BACKWARDS)
        speed = -speed;
    last++;
    old = piece->frame;
    piece->frame += speed;
    if (mode != 0) {
        if (piece->frame >= count << 8)
            piece->frame -= count << 8;
        if (piece->frame < 0)
            piece->frame += count << 8;
    }
    if (speed >= 0) {
        if (mode == 2) {
            if (old < first << 8 && piece->frame >= first << 8) {
                piece->frame = ((first + 1) << 8) - speed;
                piece->flags ^= PIECEF_BACKWARDS;
            }
        }
        if (mode == 1) {
            if (old < last << 8 && piece->frame >= last << 8) {
                piece->frame = ((last - 1) << 8) - speed;
                piece->flags ^= PIECEF_BACKWARDS;
            }
        } else if (mode == 0) {
            if (piece->frame >= last << 8) {
                piece->frame = ((last - 1) << 8) - speed;
                piece->flags ^= PIECEF_BACKWARDS;
            }
        }
    } else {
        if (mode == 2) {
            if (old >= (last - 1) << 8 && piece->frame < (last - 1) << 8) {
                piece->frame = last << 8;
                piece->flags ^= PIECEF_BACKWARDS;
            }
        } else if (mode == 1) {
            if (old >= first << 8 && piece->frame < first << 8) {
                piece->frame = (first + 1) << 8;
                piece->flags ^= PIECEF_BACKWARDS;
            }
        } else if (mode == 0) {
            if (piece->frame < first << 8) {
                piece->frame = (first + 1) << 8;
                piece->flags ^= PIECEF_BACKWARDS;
            }
        }
    }
}

/* Plays a list of frames; 1 when it starts again */
s32 piece_seq_loop(struct Piece *piece, struct PieceSeq *seq, s32 speed)
{
    s32 ended = 0;
    s32 count;

    piece->seqPrev = piece->seqPos;
    piece->anim = seq->anim;
    count = seq->count;
    piece->frame = seq->frames[piece->seqPos >> 8] << 8;
    PIECE_COUNT_UPDATE(piece);
    piece->seqPos += speed;
    if (speed >= 0) {
        while (piece->seqPos >= count << 8) {
            piece->seqPos -= count << 8;
            ended = 1;
        }
    } else {
        while (piece->seqPos < 0) {
            piece->seqPos += count << 8;
            ended = 1;
        }
    }
    return ended;
}

s32 piece_seq_once(struct Piece *piece, struct PieceSeq *seq, s32 speed)
{
    s32 count, ended;

    piece->seqPrev = piece->seqPos;
    piece->anim = seq->anim;
    count = seq->count;
    ended = 0;
    if (speed >= 0) {
        if (piece->seqPos >= count << 8)
            ended = 1;
    } else if (piece->seqPos < 0) {
        ended = 1;
    }
    if (!ended) {
        piece->frame = seq->frames[piece->seqPos >> 8] << 8;
        piece->seqPos += speed;
        if (speed >= 0) {
            if (piece->seqPos >= count << 8) {
                ended = 1;
                piece->seqPos -= speed;
            }
        } else if (piece->seqPos < 0) {
            piece->seqPos -= speed;
            ended = 1;
        }
    }
    return ended;
}

void piece_multiseq_loop(struct Piece *piece, struct PieceAnimSeq *seq, s32 speed)
{
    s32 count;

    piece->seqPrev = piece->seqPos;
    count = seq->count;
    piece->anim = seq->anims[piece->seqPos >> 8];
    piece->frame = seq->frames[piece->seqPos >> 8] << 8;
    piece->seqPos += speed;
    if (speed >= 0) {
        while (piece->seqPos >= count << 8)
            piece->seqPos -= count << 8;
    } else {
        while (piece->seqPos < 0)
            piece->seqPos += count << 8;
    }
}

s32 piece_multiseq_once(struct Piece *piece, struct PieceAnimSeq *seq, s32 speed)
{
    s32 count, ended;

    piece->seqPrev = piece->seqPos;
    count = seq->count;
    ended = 0;
    if (speed >= 0) {
        if (piece->seqPos >= count << 8)
            ended = 1;
    } else if (piece->seqPos < 0) {
        ended = 1;
    }
    if (!ended) {
        piece->anim = seq->anims[piece->seqPos >> 8];
        piece->frame = seq->frames[piece->seqPos >> 8] << 8;
        piece->seqPos += speed;
        if (speed >= 0) {
            if (piece->seqPos >= count << 8) {
                ended = 1;
                piece->seqPos -= speed;
            }
        } else if (piece->seqPos < 0) {
            ended = 1;
            piece->seqPos -= speed;
        }
    }
    return ended;
}

void piece_anim_loop(struct Piece *piece, s32 speed)
{
    s32 count, frames;

    PIECE_COUNT_UPDATE(piece);
    frames = piece->frameCount;
    count = frames;
    piece->frame += speed;
    if (speed >= 0) {
        count = frames;
        while (piece->frame >= count << 8)
            piece->frame -= count << 8;
    } else {
        while (piece->frame < 0)
            piece->frame += count << 8;
    }
}
#endif
