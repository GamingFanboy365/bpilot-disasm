/* The window frame */
#ifdef VERSION_VOXEL
#include "gba.h"
#include "voxel_heap.h"
#include "voxel_system.h"
#include "voxel_camera.h"
#include "voxel_util.h"
#include "voxel_text.h"

extern struct VoxelBgSystem *gBgSystem;

#define WIN_TILE(n) ((gTextWindow->palette << 12) | (gBgSystem->layers[gTextWindow->layer].baseTile + (n)))
#define TILE_HFLIP 0x400
#define TILE_VFLIP 0x800

struct WinFrame *win_draw_frame(s32 left, s32 top, s32 right, s32 bottom)
{
    struct WinFrame *frame = heap_alloc(sizeof(struct WinFrame), MEM_CLEAR);

    left >>= 3;
    right >>= 3;
    top >>= 3;
    bottom >>= 3;
    bottom--;
    right--;
    frame->left = left;
    frame->right = right;
    frame->top = top;
    frame->bottom = bottom;
    if (bottom - top <= 3) {
        u16 *map = gTextWindow->map;
        s32 x;
        s32 y;

        map[top * 32 + left] = WIN_TILE(5);
        for (x = left + 1; x <= right - 1; x++)
            map[top * 32 + x] = WIN_TILE(4);
        map[top * 32 + right] = WIN_TILE(5) | TILE_HFLIP;
        for (y = top + 1; y <= bottom - 1; y++) {
            for (x = left; x <= right; x++)
                map[y * 32 + x] = WIN_TILE(4);
        }
        map[bottom * 32 + left] = WIN_TILE(5) | TILE_VFLIP;
        for (x = left + 1; x <= right - 1; x++)
            map[bottom * 32 + x] = WIN_TILE(4);
        map[bottom * 32 + right] = WIN_TILE(5) | TILE_HFLIP | TILE_VFLIP;
    } else {
        u16 *map = gTextWindow->map;
        s32 x;
        s32 y;

        y = top;
        map[y * 32 + left] = WIN_TILE(1);
        map[y * 32 + left + 1] = WIN_TILE(2);
        for (x = left + 2; x <= right - 2; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right - 1] = WIN_TILE(2) | TILE_HFLIP;
        map[y * 32 + right] = WIN_TILE(1) | TILE_HFLIP;
        y++;
        map[y * 32 + left] = WIN_TILE(3);
        for (x = left + 1; x <= right - 1; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right] = WIN_TILE(3) | TILE_HFLIP;
        for (y = top + 2; y <= bottom - 2; y++) {
            for (x = left; x <= right; x++)
                map[y * 32 + x] = WIN_TILE(4);
        }
        y = bottom - 1;
        map[y * 32 + left] = WIN_TILE(3) | TILE_VFLIP;
        for (x = left + 1; x <= right - 1; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right] = WIN_TILE(3) | TILE_HFLIP | TILE_VFLIP;
        y++;
        map[y * 32 + left] = WIN_TILE(1) | TILE_VFLIP;
        map[y * 32 + left + 1] = WIN_TILE(2) | TILE_VFLIP;
        for (x = left + 2; x <= right - 2; x++)
            map[y * 32 + x] = WIN_TILE(4);
        map[y * 32 + right - 1] = WIN_TILE(2) | TILE_HFLIP | TILE_VFLIP;
        map[y * 32 + right] = WIN_TILE(1) | TILE_HFLIP | TILE_VFLIP;
    }
    return frame;
}
#endif
