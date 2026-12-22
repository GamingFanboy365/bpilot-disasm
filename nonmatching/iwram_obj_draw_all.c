/* Draws the objects, ARM code in IWRAM.
   DRAFT, does not match: the ROM's high products use registers that only an inline-asm smull gives. */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"
#include "game.h"

#define OAM_COUNT 128
#define AFFINE_COUNT 32

struct Oam {
    u16 attr[3];
    u16 affine;
};

struct Particle {
    s32 x, y, z;
    s32 vx, vy, vz;
    s32 life;                   /* 0: free */
    u32 flags;                  /* bits 0-3 colour, 4-7 size */
};

/* part of a frame */
struct Part {
    u16 attr0;                  /* low byte: signed y */
    u16 attr1;                  /* low byte: signed x */
    u16 tile;
};

/* head of a sprite file */
struct SpriteFile {
    u16 unk0[2];
    u16 smaller;                /* offset / 16 of the same pictures at half the size, or 0 */
    u16 unk6[4];
    s16 centerX;
    s16 centerY;
    s16 halfWidth;
    s16 halfHeight;
};

extern const s32 gReciprocalTable[];
extern const u8 gObjHalfHeights[16];        /* by shape and size */
extern const u8 gObjHalfWidths[16];
extern const u8 gSpriteViewFrames[128][65];
extern const u16 gUnk_08287CE0[];           /* palette of the particles */
extern struct Particle *gParticles;
extern u32 *gRsprBuffer1;                   /* order of the OAM entries */
extern struct Oam *gRsprBuffer2;
extern u32 gRaceTicks;
extern s32 isqrt(s32 x) MATH_CODE;
extern s16 ram_atan2(s32 x, s32 y) MATH_CODE;


static inline s32 abs(s32 x)
{
    return x < 0 ? -x : x;
}

static inline s32 part_shape(const struct Part *part)
{
    return part->attr0 >> 14 << 2 | part->attr1 >> 14;
}

/* merge sort from the bottom up; the entry number is in the low byte */
static inline void links_sort(u32 *links, u32 count)
{
    u32 buffer[OAM_COUNT];
    u32 *src = links, *dst = buffer, *swap;
    u32 size, out, i, j, n1, n2, a, b;

    for (size = 1; size < count; size *= 2) {
        out = 0;
        while (out < count) {
            n1 = size;
            if (out + size > count)
                n1 = count - out;
            i = out;
            j = out + n1;
            n2 = size;
            if (j + size > count)
                n2 = count - j;
            a = src[i++];
            b = src[j++];
            while (n1 != 0 && n2 != 0) {
                if (a <= b) {
                    dst[out++] = a;
                    n1--;
                    a = src[i++];
                } else {
                    dst[out++] = b;
                    n2--;
                    b = src[j++];
                }
            }
            while (n1 != 0) {
                dst[out++] = a;
                n1--;
                a = src[i++];
            }
            while (n2 != 0) {
                dst[out++] = b;
                n2--;
                b = src[j++];
            }
        }
        swap = src;
        src = dst;
        dst = swap;
    }
    if (src == buffer)
        mem_copy32(buffer, links, count * 4);
}

void obj_draw_all(void)
{
    struct Object *obj;
    struct Oam *oam = gRsprBuffer2 + gDrawBuffer * OAM_COUNT;
    u32 *links = gRsprBuffer1 + gDrawBuffer * OAM_COUNT;
    u32 count = 0, affine = 0;
    struct Sprite *sprite;
    const struct SpriteFile *file;
    const struct Part *part;
    const u16 *info;
    struct Oam *entry;
    struct Particle *p;
    u32 index, order;
    s32 view[3][4];             /* world to camera, 20.12 */
    s32 pos[3];
    s32 local[3];
    s32 cam[3];
    s32 turned[3][3];           /* the same as seen by an object off the centre of the screen */
    s32 rot[3][3];
    s32 body[3][3];             /* object to world */
    s32 sinY, cosY, sinP, cosP, sinR, cosR;
    s32 cameraX, cameraZ, viewX, viewZ;
    s32 x, y, i, n, frame, shape, scale, scaleY, average, inverse, flip, tile;
    s32 screenX, screenY, width, height, dx, dy, angle;
    s32 a, b, c, upX, upY, front, side, length;
    u16 flags;

    /* objects with a position on the screen */
    for (obj = gObjDrawList; obj != NULL; obj = obj->drawNext) {
        pos[0] = obj->x;
        pos[1] = obj->y;
        pos[2] = obj->z;
        for (index = obj->sprite; index != NO_SPRITE && count < OAM_COUNT && affine < AFFINE_COUNT;
             index = gSpriteNext[index]) {
            sprite = &gSprites[index];
            flags = sprite->flags;
            file = (const struct SpriteFile *)sprite->gfx;
            if (file == NULL)
                continue;
            x = sprite->x + (pos[0] >> 8);
            y = sprite->y + (pos[1] >> 8);
            dx = abs(file->centerX + x - 120);
            dy = abs(file->centerY + y - 80);
            if (!(dx < file->halfWidth + 120 && dy < file->halfHeight + 80))
                continue;
            flip = (flags >> 4) & 1 ? 0x1000 : 0;
            if ((flags >> 5) & 1)
                flip |= 0x2000;
            scale = sprite->scale;
            scaleY = sprite->scaleY;
            if (scaleY == 0)
                scaleY = scale;
            average = (scale + scaleY) >> 1;
            frame = (u16)sprite->anim;
            if (sprite->anim < 0)
                frame = (u16)gAnims[frame & 0x7FFF].frame;
            tile = pal_slot_get(sprite->palette) << 12;
            tile += (u16)rspr_queue_frame(sprite->gfx, frame);
            info = rspr_frame_info(sprite->gfx, frame);
            n = *info++;
            part = (const struct Part *)info;
            if (count + n > OAM_COUNT)
                break;
            if (average == 0x100) {
                while (n--) {
                    shape = part_shape(part);
                    entry = &oam[count];
                    entry->attr[0] = ((y + (s8)part->attr0 - gObjHalfHeights[shape]) & 0xFF)
                                   | part->attr0 >> 8 << 8;
                    entry->attr[1] = ((part->attr1 ^ flip) & 0xFE00)
                                   | ((x + (s8)part->attr1 - gObjHalfWidths[shape]) & 0x1FF);
                    entry->attr[2] = part->tile + tile;
                    links[count] = count;
                    count++;
                    part++;
                }
                continue;
            }
            if (average > 0x100) {
                while (n--) {
                    shape = part_shape(part);
                    entry = &oam[count];
                    entry->attr[0] = (part->attr0 & ~0xFF)
                                   | ((y + (scaleY * (s8)part->attr0 >> 8) - gObjHalfHeights[shape] * 2) & 0xFF)
                                   | 0x300;
                    entry->attr[1] = affine << 9 | (part->attr1 & 0xFE00)
                                   | ((x + (scale * (s8)part->attr1 >> 8) - gObjHalfWidths[shape] * 2) & 0x1FF);
                    entry->attr[2] = part->tile + tile;
                    links[count] = count;
                    count++;
                    part++;
                }
            } else {
                while (n--) {
                    shape = part_shape(part);
                    entry = &oam[count];
                    entry->attr[0] = (part->attr0 & ~0xFF)
                                   | ((y + (scaleY * (s8)part->attr0 >> 8) - gObjHalfHeights[shape]) & 0xFF)
                                   | 0x100;
                    entry->attr[1] = affine << 9 | (part->attr1 & 0xFE00)
                                   | ((x + (scale * (s8)part->attr1 >> 8) - gObjHalfWidths[shape]) & 0x1FF);
                    entry->attr[2] = part->tile + tile;
                    links[count] = count;
                    count++;
                    part++;
                }
            }
            a = (u32)gReciprocalTable[scale] >> 16;
            b = (u32)gReciprocalTable[scaleY] >> 16;
            oam[affine * 4].affine = flags & 0x10 ? -a : a;
            oam[affine * 4 + 2].affine = 0;
            oam[affine * 4 + 1].affine = 0;
            oam[affine * 4 + 3].affine = (flags >> 5) & 1 ? -b : b;
            affine++;
        }
    }

    /* the camera */
    sinP = (s16)sin_fx(gCamera->yaw);
    cosP = (s16)cos_fx(gCamera->yaw);
    sinY = (s16)sin_fx(gCamera->pitch);
    cosY = (s16)cos_fx(gCamera->pitch);
    cameraX = gCamera->x;
    cameraZ = gCamera->z;
    view[0][0] = cosY >> 4;
    view[0][1] = 0;
    view[0][2] = -sinY >> 4;
    view[1][0] = sinY * sinP >> 16;
    view[1][1] = cosP >> 4;
    view[1][2] = cosY * sinP >> 16;
    view[2][0] = sinY * cosP >> 16;
    view[2][1] = -sinP >> 4;
    view[2][2] = cosY * cosP >> 16;
    view[0][3] = -((cameraX * view[0][0] + cameraZ * view[0][2]) >> 8);
    view[1][3] = -((cameraX * view[1][0] + gCamera->y * view[1][1] + cameraZ * view[1][2]) >> 8);
    view[2][3] = -((cameraX * view[2][0] + gCamera->y * view[2][1] + cameraZ * view[2][2]) >> 8);
    viewX = cameraX + sinY * 29;
    viewZ = cameraZ + cosY * 29;

    /* objects of the world */
    for (obj = gObjDrawList2; obj != NULL; obj = obj->drawNext) {
        pos[0] = obj->x;
        pos[1] = obj->y;
        pos[2] = obj->z;
        if (abs(pos[0] - viewX) >= 0x20000 || abs(pos[2] - viewZ) >= 0x20000)
            continue;
        for (index = obj->sprite; index != NO_SPRITE && count < OAM_COUNT && affine < AFFINE_COUNT;
             index = gSpriteNext[index]) {
            sprite = &gSprites[index];
            file = (const struct SpriteFile *)sprite->gfx;
            flags = sprite->flags;
            if (file == NULL)
                continue;
            if ((flags & 0x100) && (gRaceTicks & 1))        /* blinks */
                continue;
            if (bit_get(flags, SPRITE_SHADOW) && (gRaceFlags & 0x2000))
                continue;
            local[0] = pos[0] + (sprite->x << 8);
            local[1] = pos[1] + (sprite->y << 8);
            local[2] = pos[2] + ((s16)sprite->unk4 << 8);
            if (bit_get(flags, SPRITE_SHADOW))
                local[1] = 0;
            cam[2] = view[2][3] + ((local[0] * view[2][0] + local[1] * view[2][1] + local[2] * view[2][2]) >> 8);
            if (cam[2] <= 0x1000 || cam[2] >= 0x40000)
                continue;
            cam[0] = (view[0][3] << 4) + ((local[0] * view[0][0] + local[2] * view[0][2]) >> 4);
            cam[1] = (view[1][3] << 4)
                   + ((local[0] * view[1][0] + local[1] * view[1][1] + local[2] * view[1][2]) >> 4);
            inverse = gReciprocalTable[cam[2] >> 4];
            scale = mul_high(sprite->scale << 12, inverse);
            if (scale >= 0x200)
                continue;
            order = cam[2] & ~0xFF;
            dx = mul_high(cam[0], inverse);
            dy = mul_high(cam[1], inverse);
            screenX = 120 - dx;
            screenY = 80 - dy;
            width = file->halfWidth * scale >> 8;
            height = file->halfHeight * scale >> 8;
            x = abs((file->centerX * scale >> 8) - dx);
            y = abs((file->centerY * scale >> 8) - dy);
            if ((width <= 2 && height <= 2) || width + 120 <= x || height + 80 <= y)
                continue;
            while (scale < 0xC0 && file->smaller != 0) {
                scale *= 2;
                file = (const struct SpriteFile *)((const u8 *)file + file->smaller * 16);
            }
            inverse = (u32)gReciprocalTable[scale] >> 8;

            if (flags & 2) {
                /* a body with a picture for every direction it can be seen from. The camera's
                   matrix turned to the object, z the other way round */
                dy = 80 - screenY;
                dx = screenX - 120;
                n = dx * dx + dy * dy;
                if (n > 0x40) {
                    n = isqrt(n);
                    a = (u32)gReciprocalTable[n] >> 4;
                    dx = a * dx;
                    dy = a * dy;
                    angle = ram_atan2(n, 0x100);
                    a = (s16)sin_fx(angle);
                    c = (s16)cos_fx(angle);
                    dx >>= 20;
                    dy >>= 20;
                    rot[0][0] = (dx * dx * c + (dy * dy << 12)) >> 20;
                    rot[0][1] = (0x1000 - c) * (dx * dy) >> 20;
                    rot[0][2] = -dx * a >> 12;
                    rot[1][0] = rot[0][1];
                    rot[1][1] = (dy * dy * c + (dx * dx << 12)) >> 20;
                    rot[1][2] = dy * a >> 12;
                    rot[2][0] = dx * a >> 12;
                    rot[2][1] = -dy * a >> 12;
                    rot[2][2] = c >> 4;
                    for (i = 0; i < 3; i++) {       /* unrolled in the ROM */
                        turned[i][0] = (rot[i][0] * view[0][0] + rot[i][1] * view[1][0] - rot[i][2] * view[2][0]) >> 8;
                        turned[i][1] = (rot[i][1] * view[1][1] - rot[i][2] * view[2][1]) >> 8;
                        turned[i][2] = (-rot[i][0] * view[0][2] - rot[i][1] * view[1][2] + rot[i][2] * view[2][2]) >> 8;
                    }
                } else {
                    turned[0][0] = view[0][0];
                    turned[0][1] = view[0][1];
                    turned[0][2] = -view[0][2];
                    turned[1][0] = view[1][0];
                    turned[1][1] = view[1][1];
                    turned[1][2] = -view[1][2];
                    turned[2][0] = -view[2][0];
                    turned[2][1] = -view[2][1];
                    turned[2][2] = view[2][2];
                }

                sinP = (s16)sin_fx(obj->yaw);
                cosP = (s16)cos_fx(obj->yaw);
                sinY = (s16)sin_fx(obj->pitch);
                cosY = (s16)cos_fx(obj->pitch);
                sinR = (s16)sin_fx(obj->roll);
                cosR = (s16)cos_fx(obj->roll);
                body[0][0] = (cosR * cosY - (sinP * sinY >> 12) * sinR) >> 16;
                body[0][1] = -(sinR * cosP) >> 16;
                body[0][2] = (cosR * sinY + (sinP * cosY >> 12) * sinR) >> 16;
                body[1][0] = (sinR * cosY + (sinP * sinY >> 12) * cosR) >> 16;
                body[1][1] = cosR * cosP >> 16;
                body[1][2] = (sinR * sinY - (sinP * cosY >> 12) * cosR) >> 16;
                body[2][0] = -(cosP * sinY) >> 16;
                body[2][1] = sinP >> 4;
                body[2][2] = cosP * cosY >> 16;

#define DOT(i, j) (body[i][0] * turned[j][0] + body[i][1] * turned[j][1] + body[i][2] * turned[j][2])
                /* where the body's up axis points on the screen */
                upX = DOT(1, 0) >> 4;
                upY = DOT(1, 1) >> 4;
                length = upX * upX + upY * upY;
                c = DOT(1, 2);
                if (length >= 0x60000) {
                    /* from the side */
                    c = -c;
                    a = (u32)gReciprocalTable[isqrt(length)] >> 4;
                    cosR = a * upX >> 20;
                    sinR = a * upY >> 20;
                    if (abs(sinR) > abs(cosR)) {
                        c = c * sinR >> 12;
                        if (sinR < 0)
                            c = -c;
                        b = upY;
                    } else {
                        c = c * cosR >> 12;
                        if (cosR < 0)
                            c = -c;
                        b = upX;
                    }
                    side = DOT(0, 2);
                    front = DOT(2, 2);
                    b = abs(b);
                    dx = -cosR;
                    dy = sinR;
                    if (side < 0) {                 /* the other side is the mirror image */
                        side = -side;
                        dx = cosR;
                        dy = -sinR;
                    }
                    frame = gSpriteViewFrames[((u32)(ram_atan2(c, b) + 0x4100) >> 9) & 0x7F]
                                             [(u16)(ram_atan2(side, front) + 0x100) >> 9];
                } else if (c >= 0) {
                    /* from above */
                    sinR = DOT(0, 0) >> 4;
                    cosR = -(DOT(0, 1) >> 4);
                    a = (u32)gReciprocalTable[isqrt(sinR * sinR + cosR * cosR)] >> 4;
                    cosR = a * cosR >> 20;
                    sinR = sinR * a >> 20;
                    dx = -cosR;
                    dy = sinR;
                    frame = 0;
                } else {
                    /* from below; the second term really is another one, with another shift */
                    sinR = DOT(0, 0) >> 4;
                    cosR = -(DOT(2, 0) >> 8);
                    a = (u32)gReciprocalTable[isqrt(sinR * sinR + cosR * cosR)] >> 4;
                    cosR = a * cosR >> 20;
                    sinR = sinR * a >> 20;
                    dx = -cosR;
                    dy = sinR;
                    frame = 0xFF;
                }

                info = rspr_frame_info((const u8 *)file, frame) + 1;
                part = (const struct Part *)info;
                shape = part_shape(part);
                x = (dy * (s8)part->attr1 + (s8)part->attr0 * cosR) * scale >> 16;
                y = (dx * (s8)part->attr1 + (s8)part->attr0 * sinR) * scale >> 16;
                screenX += ((s8 *)obj)[0x95];
                screenY += ((s8 *)obj)[0x97];
                entry = &oam[count];
                if (scale > 0x100) {
                    y = y + screenY - gObjHalfHeights[shape] * 2;
                    if (y <= -gObjHalfHeights[shape] * 4)
                        continue;
                    entry->attr[0] = (part->attr0 & ~0xFF) | (y & 0xFF) | 0x300;
                    entry->attr[1] = (part->attr1 & 0xFE00) | affine << 9
                                   | ((x + screenX - gObjHalfWidths[shape] * 2) & 0x1FF);
                } else {
                    entry->attr[0] = (part->attr0 & ~0xFF)
                                   | ((y + screenY - gObjHalfHeights[shape]) & 0xFF) | 0x100;
                    entry->attr[1] = (part->attr1 & 0xFE00) | affine << 9
                                   | ((x + screenX - gObjHalfWidths[shape]) & 0x1FF);
                }
                tile = part->tile + (pal_slot_get(sprite->palette) << 12);
                entry->attr[2] = tile + rspr_queue_frame((const u8 *)file, frame);
                links[count] = order | count;
                oam[affine * 4].affine = dy * inverse >> 16;
                oam[affine * 4 + 1].affine = dx * inverse >> 16;
                oam[affine * 4 + 2].affine = inverse * cosR >> 16;
                oam[affine * 4 + 3].affine = inverse * sinR >> 16;
                count++;
                affine++;
                continue;
            }

            if (flags & 0x80)
                order = 0x10000;                    /* shadows behind */
            if (flags & 1) {
                /* 32 directions around the y axis */
                angle = ram_atan2(cameraX - obj->x, cameraZ - obj->z);
                frame = ((u32)((u16)obj->pitch - angle + 0x8400) >> 11) & 0x1F;
            } else {
                frame = (u16)sprite->anim;
                if (sprite->anim < 0)
                    frame = (u16)gAnims[frame & 0x7FFF].frame;
            }
            tile = pal_slot_get(sprite->palette) << 12;
            tile = (u16)(tile + rspr_queue_frame((const u8 *)file, frame));
            info = rspr_frame_info((const u8 *)file, frame);
            n = *info++;
            part = (const struct Part *)info;
            if (count + n > OAM_COUNT)
                break;
            if (scale == 0x100) {
                flip = (flags >> 4) & 1 ? 0x1000 : 0;
                if (flags & 0x20)
                    flip |= 0x2000;
                while (n--) {
                    shape = part_shape(part);
                    entry = &oam[count];
                    entry->attr[0] = (part->attr0 & ~0xFF)
                                   | ((screenY + (s8)part->attr0 - gObjHalfHeights[shape]) & 0xFF);
                    entry->attr[1] = ((flip ^ part->attr1) & 0xFE00)
                                   | ((screenX + (s8)part->attr1 - gObjHalfWidths[shape]) & 0x1FF);
                    entry->attr[2] = tile + part->tile;
                    links[count] = order | count;
                    count++;
                    part++;
                }
                continue;
            }
            if (scale > 0x100) {
                while (n--) {
                    shape = part_shape(part);
                    entry = &oam[count];
                    y = screenY + ((s8)part->attr0 * scale >> 8) - gObjHalfHeights[shape] * 2;
                    /* bug: a part above the screen isn't stepped over, so all the parts
                       behind it are lost too */
                    if (y > -gObjHalfHeights[shape] * 4) {
                        entry->attr[0] = (part->attr0 & ~0xFF) | (y & 0xFF) | 0x300;
                        links[count] = order | count;
                        entry->attr[1] = affine << 9 | (part->attr1 & 0xFE00)
                                       | ((screenX + ((s8)part->attr1 * scale >> 8) - gObjHalfWidths[shape] * 2) & 0x1FF);
                        entry->attr[2] = tile + part->tile;
                        count++;
                        part++;
                    }
                }
            } else {
                while (n--) {
                    shape = part_shape(part);
                    entry = &oam[count];
                    entry->attr[0] = (part->attr0 & ~0xFF)
                                   | ((screenY + ((s8)part->attr0 * scale >> 8) - gObjHalfHeights[shape]) & 0xFF)
                                   | 0x100;
                    entry->attr[1] = affine << 9 | (part->attr1 & 0xFE00)
                                   | ((screenX + ((s8)part->attr1 * scale >> 8) - gObjHalfWidths[shape]) & 0x1FF);
                    entry->attr[2] = tile + part->tile;
                    links[count] = order | count;
                    count++;
                    part++;
                }
            }
            inverse >>= 8;
            oam[affine * 4].affine = flags & 0x10 ? -inverse : inverse;
            oam[affine * 4 + 2].affine = 0;
            oam[affine * 4 + 1].affine = 0;
            oam[affine * 4 + 3].affine = flags & 0x20 ? -inverse : inverse;
            affine++;
        }
    }

    /* particles: 8x8 pixels, four sizes in four colours */
    if (count < OAM_COUNT) {
        p = gParticles;
        tile = (u16)((pal_slot_get(gUnk_08287CE0) << 12) - 1);
        for (i = 0; i < 68 && count < OAM_COUNT; i++, p++) {
            if (p->life == 0)
                continue;
            cam[0] = view[0][3] + ((p->x * view[0][0] + p->z * view[0][2]) >> 8);
            cam[1] = view[1][3] + ((p->x * view[1][0] + p->y * view[1][1] + p->z * view[1][2]) >> 8);
            cam[2] = view[2][3] + ((p->x * view[2][0] + p->y * view[2][1] + p->z * view[2][2]) >> 8);
            if (cam[2] < 0x100)
                continue;
            inverse = gReciprocalTable[cam[2] >> 4];
            x = 120 - mul_high(cam[0] << 4, inverse);
            y = 80 - mul_high(cam[1] << 4, inverse);
            if (x < -3 || x > 243 || y < -3 || y >= 164)
                continue;
            scale = (p->flags & 0xF0) >> 2;
            if (scale == 0)
                scale = 16;
            else if (scale > p->life)
                scale = p->life;
            scale = (mul_high(scale << 10, inverse) + 1) >> 1;
            if (scale <= 0)
                continue;
            if (scale > 4)
                scale = 4;
            if (y >= 167)
                continue;
            entry = &oam[count];
            entry->attr[0] = (y - 4) & 0xFF;
            entry->attr[1] = (x - 4) & 0x1FF;
            entry->attr[2] = tile + scale + (p->flags & 0xF) * 4;
            links[count] = (cam[2] & ~0xFF) | count;
            count++;
        }
    }

    if (count != 0)
        links_sort(links, count);
    for (i = count; i < OAM_COUNT; i++) {
        *(u32 *)&oam[count++] = 0x01F800F8;         /* outside of the screen */
        links[i] = i | ~0xFF;
    }
}
