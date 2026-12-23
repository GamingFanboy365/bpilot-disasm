/* Palettes: shadow buffers, fades, brightness, OBJ palette slots */
#include "gba.h"
#include "heap.h"
#include "resource.h"
#include "palette.h"

struct BgSystemHead {
    u8 unk0[8];
    u16 palette;
};

extern struct BgSystemHead *gBgSystem;

extern s32 div(s32 denom, s32 num);

void pal_shadow_init(void)
{
    gPalBgShadow = mem_alloc(0x200, MEM_CLEAR | MEM_LOCKED);
    gPalBgOut = mem_alloc(0x200, MEM_CLEAR | MEM_LOCKED);
    gPalObjShadow = mem_alloc(0x200, MEM_CLEAR | MEM_LOCKED);
    gPalObjOut = mem_alloc(0x200, MEM_CLEAR | MEM_LOCKED);
    gPalBgChanged = 0;
}

s32 pal_sprite_nofade_test(s32 id)
{
    return gPalNoFade[id / 8] & 1 << (id & 7);
}

void pal_nofade_set(s32 id)
{
    s32 i;

    gPalNoFade[id / 8] |= 1 << (id & 7);
    for (i = 0; i < 16; i++)
        if (gPalObjRefs[i] && gPalObjIds[i] == id)
            gPalObjFlags[i] |= PAL_OBJ_NOFADE | PAL_OBJ_RESCALE;
}

void pal_nofade_clear(s32 id)
{
    s32 i;

    gPalNoFade[id / 8] &= ~(1 << (id & 7));
    for (i = 0; i < 16; i++)
        if (gPalObjRefs[i] && gPalObjIds[i] == id)
            gPalObjFlags[i] = (gPalObjFlags[i] | PAL_OBJ_RESCALE) & ~PAL_OBJ_NOFADE;
}

void pal_nofade_set_all(void)
{
    s32 i;

    for (i = 0; i < 21; i++)
        gPalNoFade[i] = 0xFF;
    for (i = 0; i < 16; i++)
        if (gPalObjRefs[i])
            gPalObjFlags[i] |= PAL_OBJ_NOFADE | PAL_OBJ_RESCALE;
}

void pal_nofade_clear_all(void)
{
    s32 i;

    for (i = 0; i < 21; i++)
        gPalNoFade[i] = 0;
    for (i = 0; i < 16; i++)
        gPalObjFlags[i] &= ~PAL_OBJ_NOFADE;
}

/* t = 0: a, t = 0x100: b */
void pal_blend(const u16 *a, const u16 *b, u16 *dst, s32 t, u32 count)
{
    s32 r0, g0, b0, r1, g1, b1;

    while (count--) {
        r0 = *a;
        g0 = r0 >> 5;
        b0 = r0 >> 10;
        r0 &= 0x1F;
        g0 &= 0x1F;
        b0 &= 0x1F;
        r1 = *b;
        g1 = r1 >> 5;
        b1 = r1 >> 10;
        r1 &= 0x1F;
        g1 &= 0x1F;
        b1 &= 0x1F;
        r0 += (r1 - r0) * t >> 8;
        g0 += (g1 - g0) * t >> 8;
        b0 += (b1 - b0) * t >> 8;
        *dst = b0 << 10 | g0 << 5 | r0;
        a++;
        b++;
        dst++;
    }
}

s32 palfade_apply(s32 progress)
{
    s32 i, step, n;
    u16 *dst, *a, *b;

    gPalFade->progress = progress;
    if (progress >> 8 == gPalFade->applied >> 8)
        return 0;
    gPalFade->applied = progress;
    progress >>= 8;
    if (gPalFade->reversed)
        progress = 0x100 - progress;
    if (!gPalFade->stepCount) {
        dst = gPalBgShadow;
        a = gPalFade->source;
        b = gPalFade->target;
        n = 15;                     /* colour 0 stays */
        a++;
        b++;
        dst++;
        for (i = 0; i < 16; i++) {
            if (gPalFade->rowMask >> i & 1)
                pal_blend(a, b, dst, progress, n);
            a += n;
            b += n;
            dst += n;
            n = 16;
        }
        gPalBgDirty = 0xFFFF;
        gPalBgChanged = 1;
    } else {
        step = progress * gPalFade->stepCount >> 8;
        if (gPalFade->step != step) {
            if (step == gPalFade->stepCount)
                gPalBgSource = gPalFade->target;
            else
                gPalBgSource = gPalFade->steps + step * 0x100;
            gPalFade->step = step;
            gPalBgDirty = 0xFFFF;
            gPalBgChanged = 1;
        }
    }
    if (gPalFade->progress == 0x10000)
        return 1;
    return 0;
}

s32 palfade_step(s32 speed)
{
    gPalFade->progress += speed;
    if (gPalFade->progress > 0x10000)
        gPalFade->progress = 0x10000;
    return palfade_apply(gPalFade->progress);
}

/* Two halfwords per colour: before and after the brightness */
void pal_bg_save(u16 *buf, s32 first, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        buf[0] = gPalBgShadow[first];
        buf[1] = gPalBgOut[first];
        first++;
        buf += 2;
    }
}

void pal_bg_restore(const u16 *buf, s32 first, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        gPalBgShadow[first] = buf[0];
        gPalBgOut[first] = buf[1];
        buf += 2;
        first++;
    }
}

/* Moves the colours first to last by one, in both buffers */
void pal_rotate(u16 *a, u16 *b, s32 first, s32 last, s32 dir)
{
    u16 *p, *q;
    s32 saved[2];
    s32 i;

    if (dir == 1) {
        p = a + last;
        q = b + last;
        saved[0] = *p;
        saved[1] = *q;
        for (i = 0; i < last - first; i++) {
            *p = p[-1];
            *q = q[-1];
            p--;
            q--;
        }
        a[first] = saved[0];
        b[first] = saved[1];
    } else {
        p = a + first;
        q = b + first;
        saved[0] = *p;
        saved[1] = *q;
        for (i = 0; i < last - first; i++) {
            *p = p[1];
            *q = q[1];
            p++;
            q++;
        }
        a[last] = saved[0];
        b[last] = saved[1];
    }
}

void pal_bg_rotate(s32 first, s32 last, s32 dir)
{
    pal_rotate(gPalBgShadow, gPalBgOut, first, last, dir);
    gPalBgDirty |= 1 << (first >> 4);
    gPalBgDirty |= 1 << (last >> 4);
}

void pal_obj_rotate(s32 slot, s32 first, s32 last, s32 dir)
{
    s32 from = slot * 16 + first;
    s32 to = slot * 16 + last;

    pal_rotate(gPalObjShadow, gPalObjOut, from, to, dir);
    gPalObjFlags[slot] |= PAL_OBJ_DIRTY;
}

s32 pal_obj_find(s32 id)
{
    s32 i;

    for (i = 0; i < 16; i++)
        if (gPalObjIds[i] == id)
            return i;
    return -1;
}

s32 palobj_blend_init(struct PalObjBlend *p, s32 from, s32 to)
{
    p->slot = pal_obj_find(from);
    p->from = from;
    p->to = to;
    p->applied = -1;
    CpuSet(res_get(RES_PALETTE, to), p->target, 16);
    CpuSet(res_get(RES_PALETTE, from), p->source, 16);
    return 1;
}

void palobj_blend_finish(struct PalObjBlend *p)
{
    s32 slot = pal_obj_find(p->from);

    if (slot != -1)
        CpuSet(p->target, gPalObjShadow + slot * 8, 16);    /* a palette is 16 colours */
}

/* Returns 1 when the blend is over or neither palette is loaded */
s32 palobj_blend_apply(struct PalObjBlend *p, s32 progress)
{
    s32 slot;

    if (p->slot == -1) {
        p->slot = pal_obj_find(p->from);
        if (p->slot == -1) {
            p->slot = pal_obj_find(p->to);
            if (p->slot == -1)
                return 1;
        }
    } else if (gPalObjIds[p->slot] != p->from) {
        slot = pal_obj_find(p->from);
        if (slot == -1) {
            slot = pal_obj_find(p->to);
            if (slot == -1)
                return 1;
        }
        p->slot = slot;
    }
    p->progress = progress;
    if (progress >> 8 != p->applied >> 8) {
        p->applied = progress;
        pal_blend(p->source, p->target, gPalObjOut + p->slot * 16, progress >> 8, 16);
        gPalObjFlags[p->slot] |= PAL_OBJ_DIRTY;
        if (p->progress == 0x10000) {
            palobj_blend_finish(p);
            return 1;
        }
    }
    return 0;
}

s32 palobj_blend_step(struct PalObjBlend *p, s32 speed)
{
    p->progress += speed;
    if (p->progress > 0x10000)
        p->progress = 0x10000;
    return palobj_blend_apply(p, p->progress);
}

void pal_obj_mark_dirty(void)
{
    s32 i;

    for (i = 0; i < 16; i++)
        if (gPalObjRefs[i] && !TEST_BIT(gPalObjFlags[i], 1))
            gPalObjFlags[i] |= PAL_OBJ_RESCALE;
}

void pal_obj_mark_all_dirty(void)
{
    s32 i;

    for (i = 0; i < 16; i++)
        if (TEST_BIT(gPalObjFlags[i], 1))
            gPalObjFlags[i] |= PAL_OBJ_RESCALE;
}

void pal_obj_scale(s32 r, s32 g, s32 b, s32 slot)
{
    pal_scale_rgb(gPalObjShadow + slot * 16, gPalObjOut + slot * 16, 16, r, g, b);
}

void pal_obj_set_brightness(s32 level)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (TEST_BIT(gPalObjFlags[i], 0)) {
            if (TEST_BIT(gPalObjFlags[i], 1)) {
                pal_obj_scale(0x100, 0x100, 0x100, i);
                gPalObjFlags[i] |= PAL_OBJ_DIRTY;
            } else {
                pal_obj_scale(level, level, level, i);
                gPalObjFlags[i] |= PAL_OBJ_DIRTY;
            }
            gPalObjFlags[i] &= ~PAL_OBJ_RESCALE;
        }
    }
}

void pal_obj_set_rgb(s32 r, s32 g, s32 b)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (TEST_BIT(gPalObjFlags[i], 0)) {
            if (TEST_BIT(gPalObjFlags[i], 1)) {
                pal_obj_scale(0x100, 0x100, 0x100, i);
                gPalObjFlags[i] |= PAL_OBJ_DIRTY;
            } else {
                pal_obj_scale(r, g, b, i);
                gPalObjFlags[i] |= PAL_OBJ_DIRTY;
            }
            gPalObjFlags[i] &= ~PAL_OBJ_RESCALE;
        }
    }
}

void pal_bg_scale(s32 r, s32 g, s32 b, u16 mask)
{
    u16 *src = gPalBgSource;
    u16 *dst = gPalBgOut;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (!(mask >> i & 1))
            pal_scale_rgb(src, dst, 16, r, g, b);
        src += 16;
        dst += 16;
    }
}

void pal_bg_set_rgb(s32 r, s32 g, s32 b, u16 mask)
{
    pal_bg_scale(r, g, b, mask);
    gPalBgDirty = 0xFFFF;
}

void pal_bg_set_brightness(s32 level, u16 mask)
{
    pal_bg_scale(level, level, level, mask);
    gPalBgDirty = 0xFFFF;
}

void rgb_to_pal15(const s32 *src, u16 *dst, u32 count)
{
    s32 r, g, b;

    while (count--) {
        r = *src;
        g = r >> 8;
        b = r >> 16;
        g &= 0xFF;
        b &= 0xFF;
        r &= 0x1F;
        *dst = b << 10 | g << 5 | r;
        src++;
        dst++;
    }
}

void rgb_to_pal15_scaled(const s32 *src, u16 *dst, u32 count, s32 rs, s32 gs, s32 bs)
{
    s32 r, g, b, scaledG, scaledB;

    while (count--) {
        r = *src;
        g = r >> 8;
        b = r >> 16;
        g &= 0xFF;
        b &= 0xFF;
        r &= 0x1F;
        r = r * rs >> 8;
        scaledG = g * gs >> 8;
        scaledB = b * bs >> 8;
        *dst = scaledB << 10 | scaledG << 5 | r;
        src++;
        dst++;
    }
}

void pal15_scale_rgb(const u16 *src, u16 *dst, u32 count, s32 rs, s32 gs, s32 bs)
{
    s32 r, g, b, scaledG, scaledB;

    while (count--) {
        r = *src;
        g = r >> 5;
        b = r >> 10;
        r &= 0x1F;
        g &= 0x1F;
        b &= 0x1F;
        r = r * rs >> 8;
        scaledG = g * gs >> 8;
        scaledB = b * bs >> 8;
        *dst = scaledB << 10 | scaledG << 5 | r;
        src++;
        dst++;
    }
}

void pal15_to_rgb(const u16 *src, s32 *dst, u32 count)
{
    s32 r, g, b;

    while (count--) {
        r = *src;
        g = r >> 5;
        b = r >> 10;
        r &= 0x1F;
        g &= 0x1F;
        b &= 0x1F;
        *dst = b << 16 | g << 8 | r;
        src++;
        dst++;
    }
}

void rgb_to_grey15(const s32 *src, u16 *dst, u32 count)
{
    s32 r, g, b, grey;

    while (count--) {
        r = *src;
        g = r >> 8;
        b = r >> 16;
        g &= 0xFF;
        b &= 0xFF;
        r &= 0x1F;
        grey = (r + b + g) * 0x55 >> 8;
        *dst = grey << 10 | grey << 5 | grey;
        src++;
        dst++;
    }
}

void pal_to_grey(const u16 *src, u16 *dst, u32 count)
{
    s32 r, g, b, grey;

    while (count--) {
        r = *src;
        g = r >> 5;
        b = r >> 10;
        r &= 0x1F;
        g &= 0x1F;
        b &= 0x1F;
        grey = (r + b + g) * 0x55 >> 8;
        *dst = grey << 10 | grey << 5 | grey;
        src++;
        dst++;
    }
}

void pal_obj_add(s32 slot, s32 amount)
{
    u16 *src = gPalObjShadow + slot * 16;
    u16 *dst = gPalObjOut + slot * 16;
    s32 i, r, g, b;

    for (i = 0; i < 16; i++) {
        r = *src;
        g = r >> 5;
        b = r >> 10;
        r &= 0x1F;
        g &= 0x1F;
        b &= 0x1F;
        r += amount;
        g += amount;
        b += amount;
        if (r > 0x1F)
            r = 0x1F;
        else if (r < 0)
            r = 0;
        if (g > 0x1F)
            g = 0x1F;
        else if (g < 0)
            g = 0;
        if (b > 0x1F)
            b = 0x1F;
        else if (b < 0)
            b = 0;
        *dst = b << 10 | g << 5 | r;
        src++;
        dst++;
    }
    gPalObjFlags[slot] |= PAL_OBJ_DIRTY;
}

void pal_obj_load(s32 slot, s32 id)
{
    CpuSet(res_get(RES_PALETTE, id), gPalObjShadow + slot * 16, 16);
}

void pal_bg_grey_toggle(s32 grey)
{
    if (grey)
        pal_to_grey(gPalBgShadow, gPalBgOut, 0x100);
    else
        CpuSet(gPalBgShadow, gPalBgOut, 0x100);
    gPalBgDirty = 0xFFFF;
}

/* From the last palette to the first */
void pal_bg_upload(void)
{
    u16 *src = gPalBgOut;
    u16 *dst;
    s32 mask;

    src += 0x100;
    dst = (u16 *)(PLTT + 0x200);
    mask = gPalBgDirty << 16;
    if (gLinkSafeDma) {
        while (mask) {
            src -= 16;
            dst -= 16;
            if (mask < 0)
                CpuSet(src, dst, 16);
            mask <<= 1;
        }
    } else {
        while (mask) {
            src -= 16;
            dst -= 16;
            if (mask < 0) {
                REG_DMA3->src = src;
                REG_DMA3->dst = dst;
                REG_DMA3->cnt = 0x80000010;
                REG_DMA3->cnt;
            }
            mask <<= 1;
        }
    }
    gPalBgDirty = 0;
}

void pal_obj_upload(void)
{
    u16 *src = gPalObjOut;
    u16 *dst = (u16 *)(PLTT + 0x200);
    s32 i;

    for (i = 0; i < 16; i++) {
        if (TEST_BIT(gPalObjFlags[i], 2)) {
            CpuSet(src, dst, 16);
            gPalObjFlags[i] &= ~PAL_OBJ_DIRTY;
        }
        src += 16;
        dst += 16;
    }
}

s32 pal_obj_ref(s32 id)
{
    s32 slot = -1;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gPalObjIds[i] == id) {
            gPalObjRefs[i]++;
            return i;
        }
        if (slot == -1 && gPalObjIds[i] == -1)
            slot = i;
    }
    if (slot == -1)
        return -1;
    gPalObjIds[slot] = id;
    gPalObjRefs[slot] = 1;
    gPalObjFlags[slot] = PAL_OBJ_RESCALE;
    if (pal_sprite_nofade_test(id))
        gPalObjFlags[slot] = PAL_OBJ_NOFADE | PAL_OBJ_RESCALE;
    pal_obj_load(slot, id);
    return slot;
}

void pal_obj_unref(s32 slot)
{
    gPalObjRefs[slot]--;
    if (gPalObjRefs[slot] == 0)
        gPalObjIds[slot] = -1;
}

void pal_obj_unref_id(s32 id)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gPalObjIds[i] == id) {
            pal_obj_unref(i);
            return;
        }
    }
}

void brightness_update(struct Brightness *p)
{
    s32 r, g, b;

    p->flags &= ~(1 << BRIGHT_CHANGED);
    if (p->level != p->levelShown) {
        p->levelShown = p->level;
        p->flags |= 1 << BRIGHT_CHANGED;
    }
    if (TEST_BIT(p->flags, BRIGHT_PER_COLOR)) {
        r = p->level * p->red >> 8;
        g = p->level * p->green >> 8;
        b = p->level * p->blue >> 8;
    } else {
        b = r = g = p->level;
    }
    if (TEST_BIT(p->flags, BRIGHT_CHANGED)) {
        pal_obj_mark_dirty();
        if (!TEST_BIT(p->flags, BRIGHT_OBJ_ONLY))
            pal_bg_set_rgb(r, g, b, p->bgMask);
    } else if (gPalBgChanged) {
        pal_bg_set_rgb(r, g, b, p->bgMask);
    }
    pal_obj_set_rgb(r, g, b);
    gPalBgChanged = 0;
}

void pal_obj_mark_used_dirty(void)
{
    s32 i;

    for (i = 0; i < 16; i++)
        if (gPalObjRefs[i] && !TEST_BIT(gPalObjFlags[i], 1))
            gPalObjFlags[i] |= PAL_OBJ_RESCALE;
}

void pal_res_unpack(s32 id, u16 *dst)
{
    u32 size, row;
    u16 *p = res_palette_load(id, &row, &size);

    CpuSet(p + row * 0x100, dst, 0x100);
    if (mem_free_checked(p))
        gHeapBlockCount--;
}

void pal_bg_load(s32 id)
{
    pal_res_unpack(id, gPalBgShadow);
    gPalBgSource = gPalBgShadow;
}

void palfade_start(s32 id)
{
    if (!gPalFade) {
        gPalFade = mem_alloc(sizeof(struct PalFade), MEM_CLEAR);
        gPalFade->from = gBgSystem->palette;
        CpuSet(gPalBgShadow, gPalFade->source, 0x100);
        pal_res_unpack(id, gPalFade->target);
    } else {
        if (gPalFade->to != id) {
            if (gPalFade->from == id) {
                gPalFade->reversed ^= 1;
            } else {
                CpuSet(gPalFade->target, gPalFade->source, 0x100);
                pal_res_unpack(id, gPalFade->target);
                gPalFade->progress = 0;
            }
        }
        gPalFade->from = gPalFade->to;
    }
    gPalFade->rowMask = 0xFFFF;
    gPalFade->to = id;
    gPalFade->applied = -1;
    gPalFade->progress = 0;
    gPalFade->stepCount = 0;
}

void palfade_build_steps(const u16 *from, const u16 *to, u16 *dst, s32 steps, s32 all)
{
    s32 count = 16;
    s32 t, dt, i;

    if (all)
        count = 0x100;
    dt = div(steps, 0x100);
    t = 0;
    for (i = 0; i < steps; i++) {
        pal_blend(from, to, dst, t, count);
        dst += count;
        t += dt;
    }
}

void palfade_start_steps(s32 id, s32 steps)
{
    if (!gPalFade) {
        gPalFade = mem_alloc(sizeof(struct PalFade), MEM_CLEAR);
        gPalFade->from = gBgSystem->palette;
        CpuSet(gPalBgShadow, gPalFade->source, 0x100);
        pal_res_unpack(id, gPalFade->target);
        gPalFade->steps = mem_alloc(steps * 0x200, 0);
        gPalFade->stepCount = steps;
        palfade_build_steps(gPalFade->source, gPalFade->target, gPalFade->steps, steps, 1);
    } else {
        if (gPalFade->from == id) {
            gPalFade->reversed ^= 1;
        } else {
            CpuSet(gPalFade->target, gPalFade->source, 0x100);
            pal_res_unpack(id, gPalFade->target);
            palfade_build_steps(gPalFade->source, gPalFade->target, gPalFade->steps, steps, 1);
            gPalFade->progress = 0;
        }
        gPalFade->from = gPalFade->to;
    }
    gPalFade->rowMask = 0xFFFF;
    gPalFade->to = id;
    gPalFade->applied = -1;
    gPalFade->progress = 0;
}
