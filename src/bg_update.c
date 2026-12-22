/* Background layers: the scroll registers, and the map as it comes into view */
#include "gba.h"
#include "bg.h"

#define BGF_START 0x20
#define BGF_KEEP_SCROLL 0x40

extern void bg_calc_scroll(struct BgLayer *layer);
extern void bg_stream_rows(struct BgLayer *layer);
extern void bg_stream_columns(struct BgLayer *layer);
extern void bg_stream_rows_tiles(struct BgLayer *layer);
extern void bg_stream_columns_tiles(struct BgLayer *layer);

void bg_update(void)
{
    vu16 *reg = (vu16 *)0x04000010;
    struct BgLayer *layer = gBgSystem->layers;
    s32 streamed = 1;
    s32 i;

    if (gBgSystem->mode == 2)
        streamed = 2;
    for (i = 0; i < 4; i++) {
        if (!(layer->flags & (BGF_POINTERS | BGF_EMPTY))) {
            if (layer->flags & BGF_START)
                bg_calc_scroll(layer);
            if (!(layer->flags & BGF_MAP)) {
                switch (gBgSystem->mode) {
                case 0:
                    bg_stream_rows(layer);
                    bg_stream_columns(layer);
                    break;
                case 1:
                case 2:
                    if (i < streamed) {
                        bg_stream_rows_tiles(layer);
                        bg_stream_columns_tiles(layer);
                    } else {
                        bg_stream_rows(layer);
                        bg_stream_columns(layer);
                    }
                    break;
                }
            }
            if (!(layer->flags & BGF_KEEP_SCROLL)) {
                reg[1] = layer->unk48 & 0x1FF;
                reg[0] = layer->unk44 & 0x1FF;
            }
            if (layer->flags & BGF_START)
                layer->flags &= ~BGF_START;
        }
        reg += 2;
        layer++;
    }
}
