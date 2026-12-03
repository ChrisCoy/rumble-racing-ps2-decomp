/* @orig func_0012BBD0 0x0012BBD0 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/**
 * gs_ot_select_bin - point the current layer's insertion state at the right bin.
 * Reads mgr->mode / mgr->depth (set by gs_ot_set_mode) and the layer's sort_type and depth range:
 *   mode 2: insert at the tail list (the end tag)       mode 1: insert at the head list (the first bin)
 *   mode 0: map `depth` to a bin index (1 .. 0x3FE) and insert there. sort_type 0 = the last bin (0x3FE);
 *           1 = linear, (depth - min) / (max - min); 2 = linear, reversed; 4 = perspective: the normalised
 *           depth goes through 1 / (x + 0.51) so near depths get more bins; 3 (and any other value) leaves the
 *           index unset, exactly as the original does.
 * Mode 0 also widens the layer's used range [min_bin, max_bin], which gs_ot_init_layer_tags and
 * gs_ot_finalize_layer rely on. Called by gs_ot_set_mode and gs_ot_reset_frame.
 * @orig func_0012BBD0
 */
void gs_ot_select_bin(void) {
    GsOtMgr *mgr = (GsOtMgr *)GP32(-0x7C3C);
    GsOtLayer *layer = mgr->current;
    u8 mode = mgr->mode;

    if (mode == 2) {
        layer->insert_link = &layer->tail_link;
        layer->insert_flag = &layer->tail_flag;
    } else if (mode == 1) {
        layer->insert_link = &layer->head_link;
        layer->insert_flag = &layer->head_flag;
    } else if (mode == 0) {
        s32 type = layer->sort_type;
        s32 idx;

        if (type == 4) {
            f32 max_val = layer->depth_max;
            f32 min_val = layer->depth_min;
            f32 mid = (max_val + min_val) / 2.0f;
            f32 span = max_val - min_val;
            f32 inv_min = 1.0f / (((min_val - mid) / span) + 0.51f);
            f32 cur = 1.0f / (((mgr->depth - mid) / span) + 0.51f);
            f32 inv_max = 1.0f / (((max_val - mid) / span) + 0.51f);
            f32 norm = (cur - inv_min) / (inv_max - inv_min);
            idx = 0x3fd - (s32)(norm * 1021.0f);
        } else if (type == 3) {
            /* uninitialized idx / preserves previous value or fallthrough */
        } else if (type == 2) {
            f32 max_val = layer->depth_max;
            f32 min_val = layer->depth_min;
            idx = (s32)(((max_val - mgr->depth) / (max_val - min_val)) * 1022.0f);
        } else if (type == 1) {
            f32 min_val = layer->depth_min;
            f32 max_val = layer->depth_max;
            idx = (s32)(((mgr->depth - min_val) / (max_val - min_val)) * 1022.0f);
        } else if (type == 0) {
            idx = 0x3fd;
        }

        if (idx < 0) {
            idx = 0;
        }
        if (idx > 0x3fd) {
            idx = 0x3fd;
        }

        idx++;

        if (layer->min_bin == -1 || idx < layer->min_bin) {
            layer->min_bin = idx;
        }
        if (layer->max_bin == -1 || layer->max_bin < idx) {
            layer->max_bin = idx;
        }

        layer->depth_link = (u32 *)((u8 *)layer + (idx << 4) + GS_OT_BINS_OFFSET);
        layer->depth_flag = 0;
        layer->insert_link = &layer->depth_link;
        layer->insert_flag = &layer->depth_flag;
    }
}
