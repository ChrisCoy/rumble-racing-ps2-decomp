/* @orig func_0012BF20 0x0012BF20 */
#include "ps2types.h"
#include "engine/graphics/gs_ot.h"

/*
 * External function declarations
 */
extern u32 heap_alloc(u32 arg0, u32 arg1, u32 arg2);
extern void gs_ot_begin_frame(u32 arg0);
extern void gs_ot_set_mode(u8, f32);
extern s32 AddDmacHandler(u32 arg0, u32 arg1, u32 arg2);
extern void EnableDmac(u32 arg0); /* func_00109F60 */

/*
 * External global variables (GP-relative)
 * -0x7c3c($gp) -> g_gs_ot
 * -0x0e34($gp) -> g_gs_ot_dmac_handler
 * -0x0e30($gp) -> D_001F08C0
 * -0x0e2c($gp) -> D_001F08C4
 * -0x0e28($gp) -> D_001F08C8
 * -0x0e24($gp) -> D_001F08CC
 * -0x0e20($gp) -> D_001F08D0
 */
extern u32 *g_gs_ot;
extern s32 g_gs_ot_dmac_handler;
extern u32 D_001F08C0;
extern u32 D_001F08C4;
extern u32 D_001F08C8;
extern u32 D_001F08CC;
extern u32 D_001F08D0;

/**
 * gs_ot_init - build the GS ordering-table manager (counterpart: gs_ot_shutdown). Run once by the two init paths
 * (00165260, 001CFEB0) that also call text_manager_init and heap_reset_ranges.
 *
 * One heap_alloc of 0x3C9B20 bytes is carved into
 *     0x000000  8 layers (2 frames x 4) of 0x2B150 bytes      -> g_gs_ot->layers
 *     0x158A80  2 x 5 kick tags (0x50 bytes per frame)        -> g_gs_ot->kick_tags
 *     0x158B20  2 payload buffers of 0x138800 bytes           -> g_gs_ot->payload_pool
 * Each frame's kick tags are four CALL tags (0x50000000, one per layer's bin ring at layer + 0x27100) and an END
 * tag (0x70000000). Each layer gets a RET tag (0x60000000) at +0x2B100, sort_type 0, depth range -10.0 .. 2048.0 and
 * min_bin / max_bin = 1 / 0x3FE so the first reset rebuilds every bin. Then gs_ot_begin_frame(0), mode 2 (tail list),
 * and the VIF1 DMAC handler 0x12BED0 is registered (id kept in g_gs_ot_dmac_handler, enabled unless it returns -1);
 * the five D_001F08Cx/D0 handler state words are cleared.
 * @orig func_0012BF20
 */
/* kept as untyped u32-word / byte-offset access on purpose: the same code through a typed GsOtMgr / GsOtLayer
   changes the loop strength reduction and register allocation (not matching). Names come from offsetof. */
void gs_ot_init(void) {
    u32 base_addr;
    u32 buf_addr;
    u32 curr_p;
    u32 i;
    u32 j;
    u32 packet_idx;
    u32 offset_t0;

    base_addr = heap_alloc(GS_OT_ALLOC_BYTES, 2, 0x10);
    g_gs_ot[GS_OT_MGR_WORD(layers)] = base_addr;

    buf_addr = base_addr + GS_OT_KICK_OFFSET;
    g_gs_ot[GS_OT_MGR_WORD(kick_tags)] = buf_addr;
    g_gs_ot[GS_OT_MGR_WORD(payload_pool)] = buf_addr + GS_OT_FRAMES * GS_OT_KICK_BYTES;

    curr_p = g_gs_ot[GS_OT_MGR_WORD(layers)];
    packet_idx = 0;
    offset_t0 = 0;

    for (i = 0; i < GS_OT_FRAMES; i++) {
        for (j = 0; j < GS_OT_LAYERS; j++) {
            u32 slot_offset = packet_idx * 0x10;
            u64 val = ((u64)(curr_p + GS_OT_LAYER_OFS(bins)) << 32) | GS_DMATAG_CALL;

            *(u64 *)(g_gs_ot[GS_OT_MGR_WORD(kick_tags)] + slot_offset) = val;

            *(u64 *)(curr_p + GS_OT_LAYER_OFS(ret_tag)) = GS_DMATAG_RET;
            *(u32 *)(curr_p + GS_OT_LAYER_OFS(sort_type)) = 0;
            *(u32 *)(curr_p + GS_OT_LAYER_OFS(depth_min)) = 0xC1200000; /* -10.0f */
            *(u32 *)(curr_p + GS_OT_LAYER_OFS(depth_max)) = 0x45000000; /* 2048.0f */
            *(u32 *)(curr_p + GS_OT_LAYER_OFS(min_bin)) = 1;
            *(u32 *)(curr_p + GS_OT_LAYER_OFS(max_bin)) = GS_OT_BINS - 1;

            packet_idx++;
            curr_p += GS_OT_LAYER_BYTES;
        }

        *(u64 *)(g_gs_ot[GS_OT_MGR_WORD(kick_tags)] + offset_t0 + GS_OT_LAYERS * 0x10) = GS_DMATAG_END;
        offset_t0 += GS_OT_KICK_BYTES;
        packet_idx += 1;
    }

    g_gs_ot[GS_OT_MGR_WORD(layer)] = 0;
    g_gs_ot[GS_OT_MGR_WORD(layer_offset)] = 0;

    gs_ot_begin_frame(0);
    gs_ot_set_mode(2, 0.0f);

    g_gs_ot_dmac_handler = AddDmacHandler(1, 0x12BED0, 0);
    if (g_gs_ot_dmac_handler != -1) {
        EnableDmac(1);
    }

    D_001F08C0 = 0;
    D_001F08C4 = 0;
    D_001F08C8 = 0;
    D_001F08D0 = 0;
    D_001F08CC = 0;
}
