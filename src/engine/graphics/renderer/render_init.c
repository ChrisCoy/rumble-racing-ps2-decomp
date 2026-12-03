/* @orig func_0012D750 0x0012D750 */
#include "ps2types.h"
#include "engine/graphics/render.h"

extern RenderState *g_render_state; /* D_001E9BA0 */
extern u32 heap_alloc(u32, u32, u32);
extern u32 gs_get_zbuf_config(void); /* returns the zbuf word (stored in zbuf_word) */
extern void gs_ot_reset_frame(void);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_layer_offset(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);
extern void RR_GsSyncPathZero(void);
extern void render_item_pool_reset(void);      /* func_0012D560 */
extern void render_init_gs_registers(void);    /* func_0012D610 */
extern void render_mark_state_dirty(void);
extern void render_select_row(u32);
extern void render_flush_dirty_state(void);

/* The packet buffer is 2 rows of 160000 bytes; the cursor address is row * 160000 + col * 16 (col counts quadwords). */
#define RENDER_ROW_BYTES 160000

/* Write one value into the same register shadow of BOTH drawing contexts and mark it dirty in each (same statements, in the same order). */
#define BOTH_CONTEXTS(field, value, bit)                          \
    rs->contexts[0].field.data = (value); rs->contexts[0].dirty |= (bit); \
    rs->contexts[1].field.data = (value); rs->contexts[1].dirty |= (bit)

/**
 * render_init - set up the renderer state (g_render_state) at startup; run by the two init paths (00165260, 001CFEB0).
 *
 * Allocates the two buffers (+0x570: 0x4E200 bytes = the packet buffer, 2 rows of 160000; +0x578: 0x64000 bytes = 200 slots of
 * 0x800 for render_item_alloc), selects row 0, then fills the shadows with their defaults and marks every one dirty:
 *   - the 8 matrix slots become identity (valid flag forced 1 then 0, each time setting the slot's dirty bit);
 *   - both GS contexts: SCISSOR 512 x 224 (x 0..511, y 0..223: the half-height field), CLAMP clamp/clamp, ALPHA (Cs - Cd) * As + Cd,
 *     TEST alpha test GEQUAL 0x80 (fail: keep the frame buffer) + depth test GEQUAL, ZBUF with ZMSK = 0 (depth writes on), FBA 0,
 *     TEX1 0xFFFFFFC00000016C (second context overwritten with ...160 afterwards);
 *   - TEXA TA0 = 0x80, TA1 = 0x40, AEM = 1; PRMODE 0 with PRMODECONT.AC = 0; ucode row / column 0; the 0x4D0 / 0x4E0 vectors 128.0.
 * Then it pushes the first packet: render_mark_state_dirty, ordering-table frame reset, layer offset 0, layer 0, mode 1,
 * render_flush_dirty_state, gs_ot_add_copy of the packet (and the cursor advance), gs_ot_kick and RR_GsSyncPathZero (wait for the path).
 * @orig func_0012D750
 */
void render_init(void) {
    RenderState *rs = g_render_state;
    s32 i;
    u32 u;
    rs->packet_buffer = heap_alloc(0x4e200, 2, 0x10);
    *(u32 *)&rs->item_pool = heap_alloc(0x64000, 2, 0x10);
    rs->vif_template[0] = 0;
    rs->vif_template[1] = 0;
    rs->vif_template[2] = 0;
    rs->vif_template[3] = 0;
    render_item_pool_reset();
    rs->item_index = 0;
    rs->item_count = 0;
    rs->_unk_60C = 10000;
    render_select_row(0);
    rs->packet_qwords = 0;
    rs->zbuf_word = gs_get_zbuf_config();
    render_init_gs_registers();
    rs->dirty = 0;
    for (i = 0; i < 2; i++) {
        rs->contexts[i].dirty = 0;
        rs->contexts[i].tex_mode = 0;
    }
    for (u = 0; u < 8; u++) {
        /* explicit arithmetic on purpose: indexing rs->matrices[] lets GCC prove the slot cannot overlap rs->dirty and merge the
           mask updates, which the original does not (it reloads and stores the mask every time) */
        RenderMatrixSlot *slot = (RenderMatrixSlot *)((u8 *)rs + (u & 0xff) * sizeof(RenderMatrixSlot));
        slot->m[0] = 1.0f;  slot->m[1] = 0.0f;  slot->m[2] = 0.0f;  slot->m[3] = 0.0f;
        slot->m[4] = 0.0f;  slot->m[5] = 1.0f;  slot->m[6] = 0.0f;  slot->m[7] = 0.0f;
        slot->m[8] = 0.0f;  slot->m[9] = 0.0f;  slot->m[10] = 1.0f; slot->m[11] = 0.0f;
        slot->m[12] = 0.0f; slot->m[13] = 0.0f; slot->m[14] = 0.0f; slot->m[15] = 1.0f;
        rs->dirty |= (1ULL << (u & 0x1f));
        if (slot->valid != 1) {
            slot->valid = 1;
            rs->dirty |= (1ULL << (u & 0x1f));
        }
        if (slot->valid != 0) {
            slot->valid = 0;
            rs->dirty |= (1ULL << (u & 0x1f));
        }
    }
    rs->ucode_row = 0;
    rs->dirty |= RS_DIRTY_UCODE_ROW;
    rs->ucode_col = 0;
    rs->dirty |= RS_DIRTY_UCODE_COL;
    ((u8 *)&rs->misc_regs[2].data)[0] = 0x80;                                        /* TEXA.TA0 */
    ((u8 *)&rs->misc_regs[2].data)[4] = 0x40;                                        /* TEXA.TA1 */
    ((u8 *)&rs->misc_regs[2].data)[1] = (((u8 *)&rs->misc_regs[2].data)[1] & ~0x80) | 0x80; /* TEXA.AEM = 1 */
    rs->dirty |= RS_DIRTY_TEXA;
    rs->misc_regs[0].data = 0;                                                       /* PRMODE */
    *(u8 *)&rs->misc_regs[1].data = *(u8 *)&rs->misc_regs[1].data & ~1;              /* PRMODECONT.AC = 0 */
    rs->dirty |= RS_DIRTY_PRMODE;

    BOTH_CONTEXTS(fba, 0, GS_DIRTY_FBA);
    BOTH_CONTEXTS(scissor, 0x00df01ff00000000ULL, GS_DIRTY_SCISSOR);
    BOTH_CONTEXTS(clamp, 5, GS_DIRTY_CLAMP);
    BOTH_CONTEXTS(test, 0x5180a, GS_DIRTY_TEST);
    BOTH_CONTEXTS(alpha, 0x44, GS_DIRTY_ALPHA);
    BOTH_CONTEXTS(tex1, 0xffffffc00000016cULL, GS_DIRTY_TEX1);
    ((u8 *)&rs->contexts[0].zbuf.data)[4] &= ~1;                                     /* ZBUF.ZMSK = 0 */
    rs->contexts[0].dirty |= GS_DIRTY_ZBUF;
    ((u8 *)&rs->contexts[1].zbuf.data)[4] &= ~1;
    rs->contexts[1].dirty |= GS_DIRTY_ZBUF;
    rs->contexts[1].tex1.data = 0xffffffc000000160ULL;                               /* second context: TEX1 differs */
    rs->contexts[1].dirty |= GS_DIRTY_TEX1;

    rs->vectors_4D0[0] = 128.0f;
    rs->vectors_4D0[1] = 128.0f;
    rs->vectors_4D0[2] = 128.0f;
    rs->vectors_4D0[3] = 128.0f;
    rs->dirty |= RS_DIRTY_VECTOR_4D0;

    /* the second vector is stored twice in the original (identical statements); both kept */
    rs->vectors_4D0[4] = 128.0f;
    rs->vectors_4D0[5] = 128.0f;
    rs->vectors_4D0[6] = 128.0f;
    rs->vectors_4D0[7] = 128.0f;
    rs->dirty |= RS_DIRTY_VECTOR_4E0;
    rs->vectors_4D0[4] = 128.0f;
    rs->vectors_4D0[5] = 128.0f;
    rs->vectors_4D0[6] = 128.0f;
    rs->vectors_4D0[7] = 128.0f;
    rs->dirty |= RS_DIRTY_VECTOR_4E0;

    render_mark_state_dirty();
    gs_ot_reset_frame();
    gs_ot_set_layer_offset(0);
    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);
    render_flush_dirty_state();

    if (rs->packet_qwords != 0) {
        gs_ot_add_copy(rs->packet_cursor, rs->packet_qwords);
        rs->col += rs->packet_qwords;
        rs->packet_cursor = rs->packet_buffer + rs->row * RENDER_ROW_BYTES + rs->col * 16;
        rs->packet_qwords = 0;
    }

    gs_ot_kick();
    RR_GsSyncPathZero();
}
