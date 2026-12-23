/* Objects of the front end (Cheato pages, points, shop notices) and layouts of them */
#include "gba.h"
#include "feobj.h"

#define RES_SPRITE 1
#define RES_LAYOUT 6
#define MEM_CLEAR 8

struct FeLayout {
    s32 count;
    u16 *data;
    s32 size;                   /* of data */
    struct FeRecord *records;
};

extern struct FeLayout gFeLayout;
extern struct FeRecord *gFeLayoutRecord;
extern s32 gFeObjNextId;
extern u8 feobj_cull_list[];
extern u8 feobj_cull_list_end[];

extern void CpuSet(const void *src, void *dst, u32 control);
extern void piece_delete(struct Piece **list, struct Piece *piece);
extern void piece_draw_clipped(struct Piece *piece, s32 x, s32 y, u32 flags);
extern s32 piece_anim_once(struct Piece *piece, s32 speed);
extern s32 piece_anim_once_range(struct Piece *piece, s32 speed, s32 first, s32 last);
extern void piece_anim_loop(struct Piece *piece, s32 speed);
extern void piece_anim_loop_range(struct Piece *piece, s32 speed, s32 first, s32 last);
extern void piece_anim_pingpong(struct Piece *piece, s32 speed);
extern void piece_anim_pingpong_range(struct Piece *piece, s32 speed, s32 first, s32 last);
extern s32 piece_seq_loop(struct Piece *piece, struct PieceSeq *seq, s32 speed);
extern s32 piece_seq_once(struct Piece *piece, struct PieceSeq *seq, s32 speed);
extern void piece_seq_anim_loop(struct Piece *piece, struct PieceAnimSeq *seq, s32 speed);
extern s32 piece_seq_anim_once(struct Piece *piece, struct PieceAnimSeq *seq, s32 speed);

void felayout_free(void)
{
    mem_free(gFeLayout.data);
    gFeLayout.data = NULL;
    gFeLayout.records = NULL;
    gFeLayout.count = 0;
    gFeLayout.size = 0;
}

void felayout_load(s32 index)
{
    struct FeRecord *rec;
    s32 i, size;

    gFeLayout.data = res_load(RES_LAYOUT, index, 0, &gFeLayout.size);
    gFeLayout.records = (struct FeRecord *)(gFeLayout.data + 1);
    gFeLayout.count = *gFeLayout.data;
    gFeLayoutRecord = NULL;
    rec = gFeLayout.records;
    for (i = 0; i < gFeLayout.count; i++) {
        size = gFeObjTypes[rec->type].recordSize;
        if (!(rec->bits >> 3 & 1)) {
            gFeLayoutRecord = rec;
            if (rec->bits >> 8 & 1)
                feobj_create(rec->type, 0, rec->x, rec->y);
        }
        rec = (struct FeRecord *)((u8 *)rec + size);
    }
}

void field40_set(struct FeObj *obj, u8 value)
{
    obj->unk40 = value;
}

struct FeRecord *felayout_find(struct FeRecord *rec, s32 type)
{
    s32 i;

    for (i = 0; i < gFeLayout.count; i++) {
        if (rec->type == type)
            return rec;
        rec = (struct FeRecord *)((u8 *)rec + gFeObjTypes[rec->type].recordSize);
    }
    return NULL;
}

/* The copy in RAM is not used: its address is not kept */
void feobj_init(void)
{
    s32 size;

    gFeObjHead = NULL;
    gFeObjTail = NULL;
    size = feobj_cull_list_end - feobj_cull_list;
    CpuSet(feobj_cull_list, mem_alloc(size, 4), (size / 4 & 0x1FFFFF) | 0x04000000);
}

void feobj_draw_all(void)
{
    struct FeObj *obj;
    struct Piece *piece;
    s32 x, y;

    for (obj = gFeObjHead; obj; obj = obj->next) {
        x = obj->x >> 8;
        y = obj->y >> 8;
        for (piece = obj->pieces; piece; piece = piece->next)
            piece_draw_clipped(piece, x, y, obj->flags & 0xFF);
    }
}

void feobj_kill(struct FeObj *obj)
{
    obj->flags |= FEOBJF_KILL;
}

void feobj_destroy(struct FeObj *obj)
{
    struct FeObj **head, **tail;

    gFeObjTypes[obj->type].destroy(obj);
    if (obj->flags >> 8 & 1) {
        head = &gFeObjHead;
        tail = &gFeObjTail;
        if (*head == obj) {
            *head = obj->next;
            (*head)->prev = NULL;
        }
        if (*tail == obj) {
            *tail = obj->prev;
            (*tail)->next = NULL;
        }
        if (obj->prev)
            obj->prev->next = obj->next;
        if (obj->next)
            obj->next->prev = obj->prev;
    }
    if (obj->pieces) {
        while (obj->pieces->next)
            piece_delete(&obj->pieces, obj->pieces->next);
        piece_free_sprite(obj->pieces);
        mem_free(obj->pieces);
    }
    obj->type = -1;
    mem_free(obj);
}

void feobj_update_all(void)
{
    struct FeObj *obj, *next;

    for (obj = gFeObjHead; obj; obj = next) {
        gFeObjTypes[obj->type].update(obj);
        next = obj->next;
        if (obj->flags >> 11 & 1)
            feobj_destroy(obj);
    }
}

void feobj_destroy_all(void)
{
    struct FeObj *obj, *next;

    for (obj = gFeObjHead; obj; obj = next) {
        next = obj->next;
        obj->flags &= ~FEOBJF_UNK400;
        feobj_destroy(obj);
    }
}

s32 feobj_anim_once(struct FeObj *obj, s32 speed)
{
    return piece_anim_once(obj->pieces, speed);
}

s32 feobj_anim_once_range(struct FeObj *obj, s32 speed, s32 first, s32 last)
{
    return piece_anim_once_range(obj->pieces, speed, first, last);
}

void feobj_anim_loop(struct FeObj *obj, s32 speed)
{
    piece_anim_loop(obj->pieces, speed);
}

void feobj_anim_loop_range(struct FeObj *obj, s32 speed, s32 first, s32 last)
{
    piece_anim_loop_range(obj->pieces, speed, first, last);
}

void feobj_anim_pingpong(struct FeObj *obj, s32 speed)
{
    piece_anim_pingpong(obj->pieces, speed);
}

void feobj_anim_pingpong_range(struct FeObj *obj, s32 speed, s32 first, s32 last)
{
    piece_anim_pingpong_range(obj->pieces, speed, first, last);
}

s32 feobj_anim_frame_count(struct FeObj *obj)
{
    u8 *res = res_get(RES_SPRITE, obj->pieces->res);
    u32 compression = *res >> 4;
    struct SprData *data = NULL;
    struct SprAnim *anim;

    switch (compression) {
    case 0:
    case 4:
        data = (struct SprData *)(res + 4);
        break;
    case 1:
    case 2:
    case 3:
        data = spr_res_find(obj->pieces->res);
        break;
    }
    anim = SPR_ANIM(data, obj->pieces->anim);
    return anim->frameCount;
}

void feobj_seq_loop(struct FeObj *obj, struct PieceSeq *seq, s32 speed)
{
    piece_seq_loop(obj->pieces, seq, speed);
}

s32 feobj_seq_once(struct FeObj *obj, struct PieceSeq *seq, s32 speed)
{
    return piece_seq_once(obj->pieces, seq, speed);
}

void feobj_seq_anim_loop(struct FeObj *obj, struct PieceAnimSeq *seq, s32 speed)
{
    piece_seq_anim_loop(obj->pieces, seq, speed);
}

s32 feobj_seq_anim_once(struct FeObj *obj, struct PieceAnimSeq *seq, s32 speed)
{
    return piece_seq_anim_once(obj->pieces, seq, speed);
}
