/* The voxel landscape: map, view and the call of the renderer */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_hdma.h"
#include "voxel_heap.h"
#include "voxel_asset.h"
#include "voxel_util.h"
#include "voxel_palette.h"

/* 32x32 pixels; both flags in the first byte */
struct VoxelTile {
    u8 flags;                   /* 2: values are differences */
    u8 attributes;
    u8 unk2[2];
    u8 pixels[0x400];
};

struct VoxelCell {
    u8 *height;
    u8 *colour;
    s32 attributes;             /* of the height tile */
    s32 unkC;
};

/* Asset of type 9: tile numbers, then two banks of tiles, each after its size */
struct VoxelMap {
    s32 wide;                   /* 1: tile numbers of 16 bits */
    s32 size;
    u8 data[4];
};

struct VoxelLevel {
    u8 unk0[8];
    u16 flags;                  /* 1: large map */
    u16 palette;
    u16 skyPalette;
    u8 unkE[8];
    u16 heightMap;
    u16 colourMap;
    u16 skyPanorama;
    s16 palCycleSpeed;
    u8 unk1E[2];
    s8 cockpit;                 /* -1: none */
};

struct VoxelView {
    s32 x;
    s32 z;
    s32 height;
    s32 pitch;
    s32 yaw;                    /* 16.8 */
    u16 *sky;
    u16 *skyLines;              /* the colours in use, source of the HDMA */
};

/* An edge of what can be seen */
struct VoxelPlane {
    s32 x;
    s32 z;
    s32 nx;
    s32 nz;
    s32 d;
};

#define ASSET_VOXEL_MAP 9
#define ALIGN4(x) (((x) + 3) >> 2 << 2)
#define SKY_COLOR 0x101
#define REG_DISPCNT (*(vu16 *)0x04000000)

extern struct VoxelView gView;
extern void (*gVoxelDrawFunc)(s32 page);
extern s16 gPalCycleTimer;
extern s16 gPalCycleSpeed;
extern s32 gVoxelLargeMap;
extern u16 gVoxelViewDistance;
extern s16 gVoxelHorizon;
extern struct VoxelCell *gVoxelCells;
extern u8 gVoxelPage;
extern void *gSkyPanorama;
extern u32 gVoxelBossCodeSize;
extern u32 gVoxelTrackCodeSize;
extern void (*gMemCopyFunc)(const void *src, void *dst, u32 size);

extern void voxel_draw_boss_arm(s32 page);
extern void voxel_draw_track_arm(s32 page);
extern const struct VoxelLevel *level_get_record(s32 level);
extern void CpuSet(const void *src, void *dst, u32 control);
extern void CpuFastSet(const void *src, void *dst, u32 control);
extern void pal_bg_load(s32 id);
extern void pal_bg_rotate(s32 first, s32 last, s32 dir);
extern void pal_bg_grey_toggle(s32 on);
extern void sin_cos_lerp(s32 angle, s32 *sin, s32 *cos);
void voxel_load_map(s32 colourId, s32 heightId);
void voxel_set_view_distance(s32 distance);

void voxel_level_init(s32 level)
{
    const struct VoxelLevel *rec = level_get_record(level);
    s32 zero;
    void *gfx;

    asset_get_ptr(ASSET_VOXEL_MAP, rec->heightMap);
    gSkyPanorama = asset_get_ptr(ASSET_VOXEL_MAP, rec->skyPanorama);
    asset_get_ptr(ASSET_VOXEL_MAP, rec->colourMap);
    gVoxelLargeMap = 0;
    if (rec->flags & 1)
        gVoxelLargeMap = 1;
    gPalCycleSpeed = rec->palCycleSpeed;
    gPalCycleTimer = 0;
    pal_bg_load(rec->palette);
    if (rec->skyPalette != 0xFFFF) {
        gView.sky = heap_alloc(0x200, 0);
        gView.skyLines = heap_alloc(0x142, MEM_IWRAM);
        pal_res_unpack(rec->skyPalette, gView.sky);
        CpuSet(gView.sky, gView.skyLines, 0xA1);
        hdma_open(0, 1, (vu16 *)0x05000002, -1, 0);
    }
    voxel_load_map(rec->colourMap, rec->heightMap);
    switch (gVoxelLargeMap) {
    case 0:
        gVoxelDrawFunc = heap_alloc(gVoxelBossCodeSize, MEM_IWRAM | MEM_CLEAR);
        CpuSet(voxel_draw_boss_arm, gVoxelDrawFunc, (gVoxelBossCodeSize / 4 & 0x1FFFFF) | 0x04000000);
        break;
    case 1:
        gVoxelDrawFunc = heap_alloc(gVoxelTrackCodeSize, MEM_IWRAM | MEM_CLEAR);
        CpuSet(voxel_draw_track_arm, gVoxelDrawFunc, (gVoxelTrackCodeSize / 4 & 0x1FFFFF) | 0x04000000);
        break;
    }
    zero = 0;
    CpuFastSet(&zero, (void *)VRAM, 0x01005000);
    gVoxelPage = 1;
    if (rec->cockpit != -1) {
        gfx = asset_get_ptr(ASSET_VOXEL_MAP, rec->cockpit);
        gMemCopyFunc(gfx, (void *)0x06007800, 0x1E00);
        gMemCopyFunc(gfx, (void *)0x06011800, 0x1E00);
        mem_free_checked(gfx);
        gVoxelPage = 3;
    }
    REG_DISPCNT = 0x404;
    *(vu16 *)0x04000020 = 0x100;
    *(vu16 *)0x04000022 = 0;
    *(vu16 *)0x04000024 = 0;
    *(vu16 *)0x04000026 = 0x100;
    *(vu32 *)0x04000028 = 0;
    *(vu32 *)0x0400002C = 0;
    gView.x = 0x10000;
    gView.z = 0;
    gView.height = 0x8000;
    gView.yaw = 0;
    voxel_set_view_distance(360);
}

void voxel_set_view_distance(s32 distance)
{
    gVoxelViewDistance = distance;
}

/* Draws the page that is not shown, turns the colours of the water */
void voxel_render(void)
{
    gVoxelPage ^= 1;
    REG_DISPCNT ^= 0x10;
    gVoxelHorizon = (gView.pitch >> 8) - 80;
    gVoxelDrawFunc(gVoxelPage);
    if (gPalCycleSpeed > 0) {
        gPalCycleTimer += gPalCycleSpeed;
        while (gPalCycleTimer > 0x100) {
            pal_bg_rotate(0xE0, 0xEF, 1);
            gPalCycleTimer -= 0x100;
        }
    } else if (gPalCycleSpeed < 0) {
        gPalCycleTimer -= gPalCycleSpeed;
        while (gPalCycleTimer < -0x100) {
            pal_bg_rotate(0xE0, 0xEF, -1);
            gPalCycleTimer += 0x100;
        }
    }
}

void voxel_set_grey(s32 on)
{
    if (on) {
        pal_to_grey(gView.sky, gView.skyLines, 0xA1);
        pal_bg_grey_toggle(1);
    } else {
        CpuSet(gView.sky, gView.skyLines, 0x50);
        pal_bg_grey_toggle(0);
    }
}

/* The gradient moves by one colour every other frame */
void voxel_sky_hdma_update(void)
{
    u16 *lines = gView.skyLines;

    if (gHdmaSlots[0].buffers[0] == lines)
        lines++;
    gHdmaSlots[0].draw = lines;
    gHdmaSlots[0].display = lines;
    gHdmaSlots[0].buffers[0] = lines;
    gHdmaSlots[0].buffers[1] = lines;
}

/* Differences to values */
void voxel_tile_undelta(u8 *p)
{
    s32 value = 0;
    s32 i;

    for (i = 0; i < 0x400; i += 8) {
        value += p[i];
        p[i] = value;
        value += p[i + 1];
        p[i + 1] = value;
        value += p[i + 2];
        p[i + 2] = value;
        value += p[i + 3];
        p[i + 3] = value;
        value += p[i + 4];
        p[i + 4] = value;
        value += p[i + 5];
        p[i + 5] = value;
        value += p[i + 6];
        p[i + 6] = value;
        value += p[i + 7];
        p[i + 7] = value;
    }
}

static __inline__ void *skip_words(s32 size, void *p)
{
    return (u8 *)p + ALIGN4(size);
}

void voxel_load_map(s32 colourId, s32 heightId)
{
    s32 heightSize, heightBankSize, colourSize, colourBankSize;
    u8 *heightData, *heightBank1, *heightBank2;
    u8 *colourData, *colourBank1, *colourBank2;
    u16 *heightMap, *colourMap;
    s32 heightCount, colourCount;
    s32 pixels, width, shift, i, j;
    struct VoxelCell *cell;
    struct VoxelTile *height, *colour;

    switch (gVoxelLargeMap) {
    case 0:
        pixels = 512;
        shift = 5;
        break;
    case 1:
        pixels = 1024;
        shift = 5;
        break;
    default:
        pixels = 0;
        shift = 0;
        break;
    }
    width = pixels >> shift;
    gVoxelCells = heap_alloc(width * width * sizeof(struct VoxelCell), 0);

    {
        struct VoxelMap *map;
        u32 *p;
        s32 size;

        map = (struct VoxelMap *)asset_get_ptr(ASSET_VOXEL_MAP, heightId);
        p = skip_words(map->size, map->data);
        size = *p++;
        heightBank2 = (u8 *)skip_words(size, p) + 4;
        heightData = asset_unpack((u32 *)map->data, 0, &heightSize);
        if (size == 0) {
            heightBank1 = NULL;
            heightBankSize = 0;
        } else {
            heightBank1 = asset_unpack(p, 0, &heightBankSize);
        }
        if (map->wide == 1) {
            heightMap = heap_alloc(heightSize, MEM_CLEAR);
            CpuSet(heightData, heightMap, heightSize / 2 & 0x1FFFFF);
        } else {
            u8 *src = heightData;

            heightMap = heap_alloc(heightSize * 2, MEM_CLEAR);
            for (i = 0; i < heightSize; i++)
                heightMap[i] = src[i];
        }
    }

    {
        struct VoxelMap *map;
        u32 *p;
        s32 size;

        map = (struct VoxelMap *)asset_get_ptr(ASSET_VOXEL_MAP, colourId);
        p = skip_words(map->size, map->data);
        size = *p++;
        colourBank2 = (u8 *)skip_words(size, p) + 4;
        colourData = asset_unpack((u32 *)map->data, 0, &colourSize);
        if (size == 0) {
            colourBank1 = NULL;
            colourBankSize = 0;
        } else {
            colourBank1 = asset_unpack(p, 0, &colourBankSize);
        }
        if (map->wide == 1) {
            colourMap = heap_alloc(colourSize, MEM_CLEAR);
            CpuSet(colourData, colourMap, colourSize / 2 & 0x1FFFFF);
        } else {
            u8 *src = colourData;

            colourMap = heap_alloc(colourSize * 2, MEM_CLEAR);
            for (i = 0; i < colourSize; i++)
                colourMap[i] = src[i];
        }
    }

    colourCount = div(sizeof(struct VoxelTile), colourBankSize);
    heightCount = div(sizeof(struct VoxelTile), heightBankSize);
    cell = gVoxelCells;
    for (j = 0; j < width; j++) {
        for (i = 0; i < width; i++) {
            s32 c = colourMap[j * width + i];
            s32 h = heightMap[j * width + i];

            if (c < colourCount)
                colour = &((struct VoxelTile *)colourBank1)[c];
            else
                colour = &((struct VoxelTile *)colourBank2)[c - colourCount];
            if (h < heightCount)
                height = &((struct VoxelTile *)heightBank1)[h];
            else
                height = &((struct VoxelTile *)heightBank2)[h - heightCount];
            cell->attributes = height->attributes;
            cell->attributes |= height->flags << 16;
            cell->height = height->pixels;
            cell->colour = colour->pixels;
            if (height->flags & 2) {
                voxel_tile_undelta(height->pixels);
                height->flags ^= 2;
            }
            if (colour->flags & 2) {
                voxel_tile_undelta(colour->pixels);
                colour->flags ^= 2;
            }
            cell++;
        }
    }
    heap_free(heightMap);
    heap_free(colourMap);
    heap_free(heightData);
    heap_free(colourData);
}

/* Far, near, left and right edge of the view */
void voxel_calc_frustum(struct VoxelPlane *p)
{
    s32 angle = gView.yaw;
    s32 sin, cos;
    struct VoxelPlane *q = p;

    angle >>= 8;
    sin_cos_lerp(angle, &sin, &cos);
    q->x = gView.x + (sin * (gVoxelViewDistance << 8) >> 8);
    q->z = gView.z + (-cos * (gVoxelViewDistance << 8) >> 8);
    q->nx = sin;
    q->nz = -cos;
    q->d = -(q->nx * q->x + q->nz * q->z);
    q++;
    q->x = gView.x + (sin * 0x100 >> 8);
    q->z = gView.z + (-cos * 0x100 >> 8);
    q->nx = -sin;
    q->nz = cos;
    q->d = -(q->x * q->nx + q->nz * q->z);
    sin_cos_lerp(angle - 0x5500, &sin, &cos);
    q++;
    q->x = gView.x;
    q->z = gView.z;
    q->nx = sin;
    q->nz = -cos;
    q->d = -(q->x * q->nx + q->z * q->nz);
    sin_cos_lerp(angle + 0x5500, &sin, &cos);
    q++;
    q->x = gView.x;
    q->z = gView.z;
    q->nx = sin;
    q->nz = -cos;
    q->d = -(q->x * q->nx + q->z * q->nz);
}

s32 voxel_get_height(s32 x, s32 z)
{
    struct VoxelCell *cell;
    s32 height;

    switch (gVoxelLargeMap) {
    case 0:
        x &= 0x1FF;
        z &= 0x1FF;
        cell = gVoxelCells + (z / 32 * 16 + x / 32);
        height = cell->height[(z & 31) * 32 + (x & 31)];
        break;
    case 1:
        x &= 0x3FF;
        z &= 0x3FF;
        cell = gVoxelCells + (z / 32 * 32 + x / 32);
        height = cell->height[(z & 31) * 32 + (x & 31)];
        break;
    default:
        return -1;
    }
    return height;
}

s32 voxel_pixel_is_sky(s32 x, s32 y)
{
    u16 *page;

    if (gVoxelPage & 1)
        page = (u16 *)0x0600A000;
    else
        page = (u16 *)VRAM;
    page += y * 120;
    page += x;
    if (*page == SKY_COLOR)
        return 1;
    return 0;
}
#endif
