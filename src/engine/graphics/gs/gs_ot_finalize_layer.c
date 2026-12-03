/* @orig func_0012BA40 0x0012BA40 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/**
 * gs_ot_finalize_layer - shorten a layer's DMA walk before the kick so the empty bins are skipped.
 * With nothing used (min_bin == -1) bins[1] jumps straight to the end tag. Otherwise bins[1] jumps to the first used
 * bin (min_bin, unless that is bin 1 already) and the bin after the last used one (max_bin + 1, unless that is the
 * last bin) jumps to the end tag. A jump is a NEXT tag (0x20000000, target address in the high word).
 * The original compiler emitted R5900 `ext $zero, ...` for the 128-bit zeroing here; nothing to preserve in C.
 * @orig func_0012BA40
 */
void gs_ot_finalize_layer(GsOtLayer *layer)
{
    s32 head = layer->min_bin;
    if (head == -1) {
        u64 val = ((u64)(uintptr_t)&layer->end_tag << 32) | 0x20000000ULL;
        layer->bins[1].tag = val;
    } else {
        if (head != 1) {
            s32 idx = layer->min_bin;
            u64 val = ((u64)(uintptr_t)((u8 *)layer + idx * 16 + GS_OT_BINS_OFFSET) << 32) | 0x20000000ULL;
            layer->bins[1].tag = val;
        }
        s32 tail = layer->max_bin;
        if (tail + 1 != 0x3FF) {
            u64 val = ((u64)(uintptr_t)&layer->end_tag << 32) | 0x20000000ULL;
            s32 curTail = layer->max_bin;
            *(u64 *)((u8 *)layer + curTail * 16 + GS_OT_BINS_OFFSET + 16) = val;
        }
    }
}
