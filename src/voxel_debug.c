/* Text on the screen for debugging: 22 lines, drawn as sprites of 8x8 */
#ifdef VERSION_VOXEL
#include "voxel_system.h"
#include "voxel_heap.h"
#include "voxel_asset.h"
#include "voxel_debug.h"

#define DEBUG_LINES 22
#define DEBUG_TILES 0x60
#define DEBUG_PALETTE 4
#define ASSET_FONT 4
#define DEBUG_FONT 0

extern const struct { s32 v[5]; } gDebugNumPowers;

extern s32 pal_obj_ref(s32 id);
extern s32 objtile_alloc(s32 count);
extern void oam_add_entry(u16 attr1, u16 attr0, u16 attr2);
extern void tile_dma_queue(const void *src, s32 tile, s32 size, s32 unk);

void debug_text_init(void)
{
    if (!gDebugText->off) {
        gDebugText->lines = heap_alloc(DEBUG_LINES * sizeof(struct DebugLine), MEM_CLEAR);
        gDebugText->palette = pal_obj_ref(DEBUG_PALETTE);
        gDebugText->tile = objtile_alloc(DEBUG_TILES);
        gDebugText->count = 0;
    }
}

/* Up to five digits */
void debug_print_num(s32 value, s32 x, s32 y)
{
    s32 i, digit, started, pos;
    typeof(gDebugNumPowers) powers = gDebugNumPowers;

    if (!gDebugText->off && gDebugText->count < DEBUG_LINES && gDebugText->lines) {
        gDebugText->lines[gDebugText->count].x = x;
        gDebugText->lines[gDebugText->count].y = y;
        pos = 0;
        if (value < 0) {
            value = -value;
            gDebugText->lines[gDebugText->count].text[0] = '-';
            pos = 1;
        }
        started = 0;
        for (i = 0; i < 5; i++) {
            digit = div(powers.v[i], value);
            value -= digit * powers.v[i];
            if ((!digit && started) || i == 4 || digit) {
                if (digit < 10)
                    digit += '0';
                else
                    digit = 'X';
                gDebugText->lines[gDebugText->count].text[pos] = digit;
                started = 1;
                pos++;
            }
        }
        gDebugText->lines[gDebugText->count].text[pos] = 0;
        gDebugText->count++;
    }
}

void debug_print_hex32(u32 value, s32 x, s32 y)
{
    s32 i, digit, shift;

    if (!gDebugText->off && gDebugText->count < DEBUG_LINES && gDebugText->lines) {
        gDebugText->lines[gDebugText->count].x = x;
        gDebugText->lines[gDebugText->count].y = y;
        shift = 28;
        for (i = 0; i < 8; i++) {
            digit = value >> shift & 0xF;
            if (digit < 10)
                digit += '0';
            else
                digit += 'A' - 10;
            gDebugText->lines[gDebugText->count].text[i] = digit;
            shift -= 4;
        }
        gDebugText->lines[gDebugText->count].text[8] = 0;
        gDebugText->count++;
    }
}

void debug_print_hex16(u16 value, s32 x, s32 y)
{
    s32 i, digit, shift;

    if (!gDebugText->off && gDebugText->count < DEBUG_LINES && gDebugText->lines) {
        gDebugText->lines[gDebugText->count].x = x;
        gDebugText->lines[gDebugText->count].y = y;
        shift = 12;
        for (i = 0; i < 4; i++) {
            digit = value >> shift & 0xF;
            if (digit < 10)
                digit += '0';
            else
                digit += 'A' - 10;
            gDebugText->lines[gDebugText->count].text[i] = digit;
            shift -= 4;
        }
        gDebugText->lines[gDebugText->count].text[4] = 0;
        gDebugText->count++;
    }
}

void debug_print_hex8(u8 value, s32 x, s32 y)
{
    s32 i, digit, shift;

    if (!gDebugText->off && gDebugText->count < DEBUG_LINES && gDebugText->lines) {
        gDebugText->lines[gDebugText->count].x = x;
        gDebugText->lines[gDebugText->count].y = y;
        shift = 4;
        for (i = 0; i < 2; i++) {
            digit = value >> shift & 0xF;
            if (digit < 10)
                digit += '0';
            else
                digit += 'A' - 10;
            gDebugText->lines[gDebugText->count].text[i] = digit;
            shift -= 4;
        }
        gDebugText->lines[gDebugText->count].text[2] = 0;
        gDebugText->count++;
    }
}

void debug_print_str(const u8 *text, s32 x, s32 y)
{
    s32 i;

    if (!gDebugText->off && gDebugText->count < DEBUG_LINES && gDebugText->lines) {
        gDebugText->lines[gDebugText->count].x = x;
        gDebugText->lines[gDebugText->count].y = y;
        for (i = 0; i < 16; i++)
            gDebugText->lines[gDebugText->count].text[i] = text[i];
        gDebugText->count++;
    }
}

void debug_text_draw(void)
{
    const u8 *font;
    struct DebugLine *line;
    s32 i, j, x, y, tile;

    if (!gDebugText->off) {
        font = (u8 *)asset_get_ptr(ASSET_FONT, DEBUG_FONT) + 4;
        tile = gDebugText->tile;
        if (gDebugText->count >= DEBUG_TILES)
            gDebugText->count = DEBUG_TILES - 1;
        for (i = 0; i < gDebugText->count; i++) {
            line = &gDebugText->lines[i];
            x = line->x;
            y = line->y;
            for (j = 0; j < 16 && line->text[j]; j++, x += 8) {
                if (line->text[j] > ' ') {
                    oam_add_entry(y & 0xFF, x & 0x1FF, gDebugText->palette << 12 | tile);
                    tile_dma_queue(font + (line->text[j] - ' ') * 32, tile, 32, 0);
                    tile++;
                }
            }
        }
        gDebugText->count = 0;
    }
}

#endif
