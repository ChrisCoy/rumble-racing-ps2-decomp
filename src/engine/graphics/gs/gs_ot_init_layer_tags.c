/* @orig func_0012C470 0x0012C470 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/**
 * gs_ot_init_layer_tags - (re)build the depth bins of one layer.
 * Only the bins used since the last reset need rebuilding: [min_bin, max_bin + 1] become NEXT tags again (0x20000000,
 * address of the following tag in the high word); when nothing was used (min_bin == -1) the loop is skipped. The root
 * tag bins[0] is pointed at bins[1] and the end tag at the RET tag; head/tail insertion links and min/max bin are
 * reset. gs_ot_init seeds min_bin = 1 / max_bin = 0x3FE so the first reset rebuilds everything.
 * @orig func_0012C470
 */
void gs_ot_init_layer_tags(GsOtLayer *layer)
{
    s32 start;
    s32 end;
    s32 i;
    GsDmaTag *tag;

    layer->node_cursor = (u32 *)layer;
    start = layer->min_bin;
    end = -1;
    if (start == -1) {
        start = 0;
    } else {
        end = layer->max_bin;
        if (end != 0x3fe) {
            end++;
        }
    }

    /* root tag -> bins[1] (the original clears all 16 bytes first with an sq) */
    layer->bins[0].tag = ((u64)(uintptr_t)&layer->bins[1] << 32) | 0x20000000ULL;
    layer->bins[0].pad = 0;

    tag = &layer->bins[start];
    for (i = start; i <= end; i++) {
        tag->tag = ((u64)(uintptr_t)(tag + 1) << 32) | 0x20000000ULL;
        tag->pad = 0;
        tag++;
    }

    layer->end_tag.tag = ((u64)(uintptr_t)&layer->ret_tag << 32) | 0x20000000ULL;
    layer->end_tag.pad = 0;

    layer->min_bin = -1;
    layer->max_bin = -1;
    layer->head_link = (u32 *)&layer->bins[0];
    layer->head_flag = 0;
    layer->tail_link = (u32 *)&layer->end_tag;
    layer->tail_flag = 0;
}
