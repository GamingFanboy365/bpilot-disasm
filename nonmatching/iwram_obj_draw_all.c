/* Draws the objects, ARM code in IWRAM.
   DRAFT, does not match, but does the same as the ROM's function on random states (test/objects.py draw).
   One thing is wrong, and all that differs follows from it: the ROM writes the third halfword of a turned sprite at
   count * 8 + 4 before it counts up, here it is at count * 8 - 4 behind that. Only so does this compiler keep count * 8
   in a variable of its own, as the ROM does (an induction variable). Written with count * 4 + 2 its gcse pass merges
   the count * 8 behind the two branches with theirs, and the three plain loops alone aren't worth the variable. With a
   compiler that leaves that one expression alone the function is the ROM's (USA and Europe, with flip as a u16).
   sinPitch and cosPitch hold the view's direction later, as sinYaw, cosYaw, sinRoll and cosRoll hold other values too:
   the ROM has them in the same registers.
   product holds two values one after the other: with that the body's matrix comes out as in the ROM.
   The order of the operands is not free: the compiler looks at the first one when it chooses registers. */
#include "iwram.h"
#include "object.h"
#include "main.h"
#include "gba.h"
#include "game.h"

#define OAM_COUNT 128
#define AFFINE_COUNT 32

/* An entry of OAM is four halfwords: attributes 0 to 2 and one of the four parameters of an affine set,
   so set n has its parameters at n * 16 + 3, 7, 11 and 15. */

struct Particle {
    s32 x, y, z;
    s32 vx, vy, vz;
    s32 life;                   /* 0: free */
    u32 flags;                  /* bits 0-3 colour, 4-7 size */
};

/* a part of a frame is three halfwords: attribute 0 with a signed y in the low byte, attribute 1
   with a signed x, the tile. (A struct would be padded to eight bytes by this compiler.) */
#define PART_SIZE 3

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
extern const u16 gParticlePalette[];           /* palette of the particles */
extern struct Particle *gParticles;
extern u32 *gRsprBuffer1;                   /* order of the OAM entries */
extern u16 *gRsprBuffer2;                   /* OAM entries, two screens */
extern u32 gRaceTicks;
extern s32 isqrt(s32 x) MATH_CODE;
extern s16 ram_atan2(s32 x, s32 y) MATH_CODE;

static inline s32 abs(s32 x)
{
    return x >= 0 ? x : -x;
}

/* row i of the body's matrix times row j of the turned camera's */
#define DOT(i, j) (turned[j][0] * body[i][0] + turned[j][1] * body[i][1] + turned[j][2] * body[i][2])

static inline s32 part_shape(const u16 *part)
{
    return part[0] >> 14 << 2 | part[1] >> 14;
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
            n1 = n2 = size;
            if (out + size > count)
                n1 = count - out;
            i = out;
            j = out + n1;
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
    s32 view[3][4];             /* world to camera, 20.12 */
    s32 pos[3], local[3], cam[3];
    s32 body[3][3];             /* object to world */
    s32 turned[3][3];           /* the camera's matrix as seen by an object off the centre of the screen */
    s32 rot[3][3];
    s32 sinYaw, cosYaw, sinRoll, sinPitch, cosPitch, cosRoll;
    u32 count, affine;
    s32 viewX, viewZ;
    u16 *oam;
    u32 *links;
    s32 cameraX, cameraY, cameraZ;
    s32 i;

    oam = gRsprBuffer2 + gDrawBuffer * (OAM_COUNT * 4);
    links = gRsprBuffer1 + gDrawBuffer * OAM_COUNT;
    count = 0;
    affine = 0;

    /* objects with a position on the screen */
    for (obj = gObjDrawList; obj != NULL; obj = obj->drawNext) {
        u32 index;

        pos[0] = obj->x;
        pos[1] = obj->y;
        pos[2] = obj->z;
        for (index = obj->sprite; index != NO_SPRITE && count < OAM_COUNT && affine < AFFINE_COUNT;
             index = gSpriteNext[index]) {
            const struct SpriteFile *file = (const struct SpriteFile *)gSprites[index].gfx;
            u32 flags = gSprites[index].flags;

            if (file != NULL) {
                s32 x = gSprites[index].x + (pos[0] >> 8);
                s32 y = gSprites[index].y + (pos[1] >> 8);
                s32 dx = abs(file->centerX + x - 120);
                s32 dy = abs(file->centerY + y - 80);
                s32 width = file->halfWidth + 120;
                s32 height = file->halfHeight + 80;

                if (dx < width && dy < height) {
                    const u16 *part;
                    s32 flip, average;
                    u32 n;
                    s32 frame, scale, scaleY, a, tile, b;

                    flip = bit_get(flags, 4) ? 0x1000 : 0;
                    if (bit_get(flags, 5))
                        flip |= 0x2000;
                    scale = gSprites[index].scale;
                    scaleY = gSprites[index].scaleY;
                    if (scaleY == 0)
                        scaleY = scale;
                    average = (scale + scaleY) >> 1;
                    frame = (u16)gSprites[index].anim;
                    if (gSprites[index].anim < 0)
                        frame = gAnims[frame & 0x7FFF].frame;
                    tile = (pal_slot_get(gSprites[index].palette) << 12)
                         + (u16)rspr_queue_frame((const u8 *)file, frame);
                    part = rspr_frame_info((const u8 *)file, frame);
                    n = *part++;
#ifndef VERSION_PROTO         /* the prototype does not look whether all parts still fit */
                    if (count + n > OAM_COUNT)
                        break;
#endif
                    if (average == 0x100) {
                        u32 i;

                        for (i = 0; i < n; i++) {
                            s32 shape = part_shape(part);

                            oam[count * 4] = ((y + (s8)part[0] - gObjHalfHeights[shape]) & 0xFF)
                                           | part[0] >> 8 << 8;
                            oam[count * 4 + 1] = ((part[1] ^ flip) & 0xFE00)
                                           | ((x + (s8)part[1] - gObjHalfWidths[shape]) & 0x1FF);
                            oam[count * 4 + 2] = part[2] + tile;
                            links[count] = count;
                            part += PART_SIZE;
                            count++;
                        }
                    } else {
                        if (average > 0x100) {
                            u32 i;

                            for (i = 0; i < n; i++) {
                                s32 shape = part_shape(part);

                                oam[count * 4] = (part[0] & ~0xFF)
                                               | ((y + (scaleY * (s8)part[0] >> 8) - gObjHalfHeights[shape] * 2) & 0xFF)
                                               | 0x300;
                                oam[count * 4 + 1] = affine << 9 | (part[1] & 0xFE00)
                                               | ((x + (scale * (s8)part[1] >> 8) - gObjHalfWidths[shape] * 2) & 0x1FF);
                                oam[count * 4 + 2] = part[2] + tile;
                                links[count] = count;
                                part += PART_SIZE;
                                count++;
                            }
                        } else {
                            u32 i;

                            for (i = 0; i < n; i++) {
                                s32 shape = part_shape(part);

                                oam[count * 4] = (part[0] & ~0xFF)
                                               | ((y + (scaleY * (s8)part[0] >> 8) - gObjHalfHeights[shape]) & 0xFF)
                                               | 0x100;
                                oam[count * 4 + 1] = affine << 9 | (part[1] & 0xFE00)
                                               | ((x + (scale * (s8)part[1] >> 8) - gObjHalfWidths[shape]) & 0x1FF);
                                oam[count * 4 + 2] = part[2] + tile;
                                links[count] = count;
                                part += PART_SIZE;
                                count++;
                            }
                        }
                        a = (u32)gReciprocalTable[scale] >> 16;
                        b = (u32)gReciprocalTable[scaleY] >> 16;
                        oam[affine * 16 + 3] = flags & 0x10 ? -a : a;
                        oam[affine * 16 + 11] = 0;
                        oam[affine * 16 + 7] = 0;
                        oam[affine * 16 + 15] = bit_get(flags, 5) ? -b : b;
                        affine++;
                    }
                }
            }
        }
    }

    /* the camera */
    sinYaw = (s16)sin_fx(gCamera->yaw);
    cosYaw = (s16)cos_fx(gCamera->yaw);
    sinPitch = (s16)sin_fx(gCamera->pitch);
    cosPitch = (s16)cos_fx(gCamera->pitch);
    cameraX = gCamera->x;
    cameraZ = gCamera->z;
    cameraY = gCamera->y;
    view[0][0] = cosPitch >> 4;
    view[1][0] = sinYaw * sinPitch >> 16;
    view[2][0] = cosYaw * sinPitch >> 16;
    view[0][1] = 0;
    view[1][1] = cosYaw >> 4;
    view[2][1] = -sinYaw >> 4;
    view[0][2] = -sinPitch >> 4;
    view[1][2] = sinYaw * cosPitch >> 16;
    view[2][2] = cosPitch * cosYaw >> 16;
    view[0][3] = -((cameraX * view[0][0] + cameraZ * view[0][2]) >> 8);
    view[1][3] = -((cameraX * view[1][0] + cameraY * view[1][1] + cameraZ * view[1][2]) >> 8);
    view[2][3] = -((cameraX * view[2][0] + cameraY * view[2][1] + cameraZ * view[2][2]) >> 8);
    viewX = cameraX + sinPitch * 29;
    viewZ = cameraZ + cosPitch * 29;

    /* objects of the world */
    for (obj = gObjDrawList2; obj != NULL; obj = obj->drawNext) {
        u32 index;
        s32 distX, distZ;

        pos[0] = obj->x;
        distX = abs(pos[0] - viewX);
        pos[1] = obj->y;
        pos[2] = obj->z;
        distZ = abs(pos[2] - viewZ);
        if (distX < 0x20000 && distZ < 0x20000) {
            for (index = obj->sprite; index != NO_SPRITE && count < OAM_COUNT && affine < AFFINE_COUNT;
                 index = gSpriteNext[index]) {
                u32 flags = gSprites[index].flags;
                const struct SpriteFile *file = (const struct SpriteFile *)gSprites[index].gfx;

                if (file != NULL
                 && !((flags & 0x100) && (gRaceTicks & 1))       /* blinks */
                 && !(bit_get(flags, SPRITE_SHADOW) && (gRaceFlags & 0x2000))) {
                    local[0] = pos[0] + (gSprites[index].x << 8);
                    local[1] = pos[1] + (gSprites[index].y << 8);
                    local[2] = pos[2] + ((s16)gSprites[index].z << 8);
                    if (bit_get(flags, SPRITE_SHADOW))
                        local[1] = 0;
                    cam[2] = view[2][3] + ((local[0] * view[2][0] + local[1] * view[2][1] + local[2] * view[2][2]) >> 8);
                    if (cam[2] > 0x1000 && cam[2] < 0x40000) {
                        s32 depth, scale;

                        cam[0] = ((local[0] * view[0][0] + local[2] * view[0][2]) >> 4) + (view[0][3] << 4);
                        cam[1] = ((local[0] * view[1][0] + local[1] * view[1][1] + local[2] * view[1][2]) >> 4) + (view[1][3] << 4);
                        depth = gReciprocalTable[cam[2] >> 4];
                        scale = mul_high(gSprites[index].scale << 12, depth);
                        if (scale < 0x200) {
                            s32 screenX, screenY, x, width, y, height, order, inverse;

                            screenX = 120 - mul_high(cam[0], depth);
                            screenY = 80 - mul_high(cam[1], depth);
                            x = (file->centerX * scale >> 8) + screenX - 120;
                            if (x < 0)
                                x = -x;
                            y = (file->centerY * scale >> 8) + screenY - 80;
                            if (y < 0)
                                y = -y;
                            width = file->halfWidth * scale >> 8;
                            height = file->halfHeight * scale >> 8;
                            order = cam[2] & ~0xFF;
                            if ((width > 2 || height > 2) && x < width + 120 && y < height + 80) {
                                while (scale < 0xC0 && file->smaller != 0) {
                                    scale *= 2;
                                    file = (const struct SpriteFile *)((const u8 *)file + file->smaller * 16);
                                }
                                inverse = (u32)gReciprocalTable[scale] >> 8;

                                if (flags & 2) {
                                    /* a body with a picture for every direction it can be seen from. The camera's
                                       matrix turned to the object, z the other way round */
                                    s32 dx, dy, n, upX, upY, facing, product, turnSin, turnCos, frame, shape, tile, partY, partX;
                                    const u16 *part;

                                    dx = screenX - 120;
                                    dy = 80 - screenY;
                                    n = dx * dx + dy * dy;
                                    if (n > 0x40) {
                                        s32 a, angle, tiltX, tiltY;

                                        n = isqrt(n);
                                        a = (u32)gReciprocalTable[n] >> 4;
                                        tiltX = dx * a >> 20;
                                        tiltY = dy * a >> 20;
                                        angle = ram_atan2(n, 0x100);
                                        sinYaw = (s16)sin_fx(angle);
                                        cosYaw = (s16)cos_fx(angle);
                                        rot[0][0] = ((tiltY * tiltY << 12) + cosYaw * (tiltX * tiltX)) >> 20;
                                        rot[1][0] = rot[0][1] = tiltY * tiltX * (0x1000 - cosYaw) >> 20;
                                        rot[0][2] = -tiltX * sinYaw >> 12;
                                        rot[1][1] = (cosYaw * (tiltY * tiltY) + (tiltX * tiltX << 12)) >> 20;
                                        rot[1][2] = tiltY * sinYaw >> 12;
                                        rot[2][0] = tiltX * sinYaw >> 12;
                                        rot[2][1] = -tiltY * sinYaw >> 12;
                                        rot[2][2] = cosYaw >> 4;
                                        turned[0][0] = (rot[0][0] * view[0][0] + rot[0][1] * view[1][0] + rot[0][2] * -view[2][0]) >> 8;
                                        turned[0][1] = (rot[0][1] * view[1][1] + rot[0][2] * -view[2][1]) >> 8;
                                        turned[0][2] = (rot[0][0] * -view[0][2] + rot[0][1] * -view[1][2] + rot[0][2] * view[2][2]) >> 8;
                                        turned[1][0] = (rot[1][0] * view[0][0] + rot[1][1] * view[1][0] + rot[1][2] * -view[2][0]) >> 8;
                                        turned[1][1] = (rot[1][1] * view[1][1] + rot[1][2] * -view[2][1]) >> 8;
                                        turned[1][2] = (rot[1][0] * -view[0][2] + rot[1][1] * -view[1][2] + view[2][2] * rot[1][2]) >> 8;
                                        turned[2][0] = (rot[2][0] * view[0][0] + view[1][0] * rot[2][1] + rot[2][2] * -view[2][0]) >> 8;
                                        turned[2][1] = (rot[2][1] * view[1][1] + rot[2][2] * -view[2][1]) >> 8;
                                        turned[2][2] = (rot[2][0] * -view[0][2] + rot[2][1] * -view[1][2] + rot[2][2] * view[2][2]) >> 8;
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

                                    sinYaw = (s16)sin_fx(obj->yaw);
                                    cosYaw = (s16)cos_fx(obj->yaw);
                                    sinPitch = (s16)sin_fx(obj->pitch);
                                    cosPitch = (s16)cos_fx(obj->pitch);
                                    sinRoll = (s16)sin_fx(obj->roll);
                                    cosRoll = (s16)cos_fx(obj->roll);
                                    product = sinYaw * sinPitch >> 12;
                                    body[0][0] = (cosRoll * cosPitch - product * sinRoll) >> 16;
                                    body[1][0] = (sinRoll * cosPitch + product * cosRoll) >> 16;
                                    body[2][0] = -(cosYaw * sinPitch) >> 16;
                                    body[0][1] = -(cosYaw * sinRoll) >> 16;
                                    body[1][1] = cosYaw * cosRoll >> 16;
                                    body[2][1] = sinYaw >> 4;
                                    product = sinYaw * cosPitch >> 12;
                                    body[0][2] = (cosRoll * sinPitch + product * sinRoll) >> 16;
                                    body[1][2] = (sinRoll * sinPitch - product * cosRoll) >> 16;
                                    body[2][2] = cosYaw * cosPitch >> 16;

                                    /* where the body's up axis points on the screen */
                                    upX = DOT(1, 0) >> 4;
                                    upY = DOT(1, 1) >> 4;
                                    facing = DOT(1, 2);
                                    if (upX * upX + upY * upY < 0x60000) {
                                        if (facing < 0) {
                                            /* from below; the second term really is another one, with another shift */
                                            s32 a;

                                            cosRoll = DOT(0, 0) >> 4;
                                            sinRoll = -(DOT(2, 0) >> 8);
                                            a = (u32)gReciprocalTable[isqrt(sinRoll * sinRoll + cosRoll * cosRoll)] >> 4;
                                            sinRoll = a * sinRoll >> 20;
                                            a *= cosRoll;
                                            cosRoll = a >> 20;
                                            turnSin = -sinRoll;
                                            turnCos = cosRoll;
                                            frame = 0xFF;
                                        } else {
                                            /* from above */
                                            s32 a;

                                            cosRoll = DOT(0, 0) >> 4;
                                            sinRoll = -(DOT(0, 1) >> 4);
                                            a = (u32)gReciprocalTable[isqrt(sinRoll * sinRoll + cosRoll * cosRoll)] >> 4;
                                            sinRoll = a * sinRoll >> 20;
                                            a *= cosRoll;
                                            cosRoll = a >> 20;
                                            turnSin = -sinRoll;
                                            turnCos = cosRoll;
                                            frame = 0;
                                        }
                                    } else {
                                        /* from the side */
                                        s32 a, row;

                                        sinYaw = -facing;
                                        a = (u32)gReciprocalTable[isqrt(upX * upX + upY * upY)] >> 4;
                                        cosRoll = a * upY >> 20;
                                        sinRoll = a * upX >> 20;
                                        if (abs(cosRoll) > abs(sinRoll)) {
                                            sinYaw = cosRoll * sinYaw >> 12;
                                            cosYaw = upY;
                                            if (cosRoll < 0)
                                                sinYaw = -sinYaw;
                                        } else {
                                            sinYaw = sinRoll * sinYaw >> 12;
                                            cosYaw = upX;
                                            if (sinRoll < 0)
                                                sinYaw = -sinYaw;
                                        }
                                        if (cosYaw < 0)
                                            cosYaw = -cosYaw;
                                        sinPitch = DOT(0, 2);           /* now the direction seen from: to the side, to the front */
                                        cosPitch = DOT(2, 2);
                                        turnSin = -sinRoll;
                                        turnCos = cosRoll;
                                        if (sinPitch < 0) {             /* the other side is the mirror image */
                                            sinPitch = -sinPitch;
                                            turnSin = sinRoll;
                                            turnCos = -cosRoll;
                                        }
                                        row = (u16)(ram_atan2(sinYaw, cosYaw) + 0x4100) >> 9;
                                        frame = gSpriteViewFrames[row][(u16)(ram_atan2(sinPitch, cosPitch) + 0x100) >> 9];
                                    }

                                    part = rspr_frame_info((const u8 *)file, frame) + 1;
                                    shape = part_shape(part);
                                    partX = (turnCos * (s8)part[1] + (s8)part[0] * sinRoll) * scale >> 16;
                                    partY = (turnSin * (s8)part[1] + (s8)part[0] * cosRoll) * scale >> 16;
                                    screenX += ((s8 *)obj)[0x95];
                                    screenY += ((s8 *)obj)[0x97];
                                    if (scale > 0x100) {
                                        s32 partHeight = gObjHalfHeights[shape] * 2;

                                        partY = partY + screenY - partHeight;
                                        if (partY <= -partHeight * 2)
                                            continue;
                                        oam[count * 4] = (part[0] & ~0xFF) | (partY & 0xFF) | 0x300;
                                        oam[count * 4 + 1] = (part[1] & 0xFE00) | affine << 9
                                                       | ((partX + screenX - gObjHalfWidths[shape] * 2) & 0x1FF);
                                    } else {
                                        oam[count * 4] = (part[0] & ~0xFF)
                                                       | ((partY + screenY - gObjHalfHeights[shape]) & 0xFF) | 0x100;
                                        oam[count * 4 + 1] = (part[1] & 0xFE00) | affine << 9
                                                       | ((partX + screenX - gObjHalfWidths[shape]) & 0x1FF);
                                    }
                                    tile = (pal_slot_get(gSprites[index].palette) << 12) + part[2];
                                    tile += rspr_queue_frame((const u8 *)file, frame);
                                    links[count] = order | count;
                                    count++;
                                    oam[count * 4 - 2] = tile;
                                    oam[affine * 16 + 3] = turnCos * inverse >> 16;
                                    oam[affine * 16 + 7] = turnSin * inverse >> 16;
                                    oam[affine * 16 + 11] = sinRoll * inverse >> 16;
                                    oam[affine * 16 + 15] = cosRoll * inverse >> 16;
                                    affine++;
                                } else {
                                    u32 n;
                                    s32 base;
                                    u16 tile;
                                    s32 flip, anim;
                                    s32 frame;
                                    const u16 *part;

                                    if (flags & 0x80)
                                        order = 0x10000;                    /* shadows behind */
                                    if (flags & 1) {
                                        /* 32 directions around the y axis */
                                        frame = (u16)(obj->pitch - ram_atan2(cameraX - obj->x, cameraZ - obj->z) + 0x8400) >> 11;
                                    } else {
                                        anim = gSprites[index].anim;
                                        frame = (u16)anim;
                                        if (anim < 0)
                                            frame = (u16)gAnims[frame & 0x7FFF].frame;
                                    }
                                    base = pal_slot_get(gSprites[index].palette) << 12;
                                    base += rspr_queue_frame((const u8 *)file, frame);
                                    tile = base;
                                    part = rspr_frame_info((const u8 *)file, frame);
                                    n = *part++;
#ifndef VERSION_PROTO         /* the prototype does not look whether all parts still fit */
                                    if (count + n > OAM_COUNT)
                                        break;
#endif
                                    if (scale == 0x100) {
                                        u32 i;

                                        flip = bit_get(flags, 4) ? 0x1000 : 0;
                                        if (bit_get(flags, 5))
                                            flip |= 0x2000;
                                        for (i = 0; i < n; i++) {
                                            s32 shape = part_shape(part);

                                            oam[count * 4] = (part[0] & ~0xFF)
                                                           | ((screenY + (s8)part[0] - gObjHalfHeights[shape]) & 0xFF);
                                            oam[count * 4 + 1] = ((flip ^ part[1]) & 0xFE00)
                                                           | ((screenX + (s8)part[1] - gObjHalfWidths[shape]) & 0x1FF);
                                            oam[count * 4 + 2] = tile + part[2];
                                            links[count] = order | count;
                                            part += PART_SIZE;
                                            count++;
                                        }
                                    } else {
                                        if (scale > 0x100) {
                                            u32 i;

                                            for (i = 0; i < n; i++) {
                                                s32 shape = part_shape(part);
                                                s32 partHeight, partY;

                                                partHeight = gObjHalfHeights[shape] * 2;
                                                partY = screenY + ((s8)part[0] * scale >> 8) - partHeight;

                                                /* bug: a part above the screen isn't stepped over, so all the parts
                                                   behind it are lost too */
                                                if (partY <= -partHeight * 2)
                                                    continue;
                                                oam[count * 4] = (part[0] & ~0xFF) | (partY & 0xFF) | 0x300;
                                                oam[count * 4 + 1] = affine << 9 | (part[1] & 0xFE00)
                                                               | ((screenX + ((s8)part[1] * scale >> 8) - gObjHalfWidths[shape] * 2) & 0x1FF);
                                                oam[count * 4 + 2] = tile + part[2];
                                                links[count] = order | count;
                                                part += PART_SIZE;
                                                count++;
                                            }
                                        } else {
                                            u32 i;

                                            for (i = 0; i < n; i++) {
                                                s32 shape = part_shape(part);

                                                oam[count * 4] = (part[0] & ~0xFF)
                                                               | ((screenY + ((s8)part[0] * scale >> 8) - gObjHalfHeights[shape]) & 0xFF)
                                                               | 0x100;
                                                oam[count * 4 + 1] = affine << 9 | (part[1] & 0xFE00)
                                                               | ((screenX + ((s8)part[1] * scale >> 8) - gObjHalfWidths[shape]) & 0x1FF);
                                                oam[count * 4 + 2] = tile + part[2];
                                                links[count] = order | count;
                                                part += PART_SIZE;
                                                count++;
                                            }
                                        }
                                        inverse >>= 8;
                                        oam[affine * 16 + 3] = bit_get(flags, 4) ? -inverse : inverse;
                                        oam[affine * 16 + 11] = 0;
                                        oam[affine * 16 + 7] = 0;
                                        oam[affine * 16 + 15] = bit_get(flags, 5) ? -inverse : inverse;
                                        affine++;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /* particles: 8x8 pixels, four sizes in four colours */
    if (count < OAM_COUNT) {
        struct Particle *p;
        s32 x, y, scale, inverse, tile;

        p = gParticles;
        tile = (u16)((pal_slot_get(gParticlePalette) << 12) - 1);
        for (i = 0; i < 68 && count < OAM_COUNT; i++, p++) {
            if (p->life != 0) {
                cam[0] = view[0][3] + ((p->x * view[0][0] + p->z * view[0][2]) >> 8);
                cam[1] = view[1][3] + ((p->x * view[1][0] + p->y * view[1][1] + p->z * view[1][2]) >> 8);
                cam[2] = view[2][3] + ((p->x * view[2][0] + p->y * view[2][1] + p->z * view[2][2]) >> 8);
                if (cam[2] >= 0x100) {
                    inverse = gReciprocalTable[cam[2] >> 4];
                    x = 120 - mul_high(cam[0] << 4, inverse);
                    y = 80 - mul_high(cam[1] << 4, inverse);
                    if (x >= -3 && x <= 243 && y >= -3 && 164 > y) {
                        scale = (s32)(p->flags & 0xF0) >> 2;
                        if (scale != 0) {
                            if (p->life < scale)
                                scale = p->life;
                        } else {
                            scale = 16;
                        }
                        scale = (mul_high(scale << 10, inverse) + 1) >> 1;
                        if (scale > 0) {
                            if (scale > 4)
                                scale = 4;
                            if (y < 167) {
                                oam[count * 4] = (y - 4) & 0xFF;
                                oam[count * 4 + 1] = (x - 4) & 0x1FF;
                                oam[count * 4 + 2] = scale + tile + (p->flags & 0xF) * 4;
                                links[count] = (cam[2] & ~0xFF) | count;
                                count++;
                            }
                        }
                    }
                }
            }
        }
    }

    if (count != 0)
        links_sort(links, count);
    for (i = count; i < OAM_COUNT; i++) {
        *(u32 *)&oam[count++ * 4] = 0x01F800F8;         /* outside of the screen */
        links[i] = i | ~0xFF;
    }
}
