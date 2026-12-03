/* @orig func_0015F580 0x0015F580 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void decal_strip_pack_vif(s32 a0, s32 a1, void *a2, s32 a3, void *t0); /* func_001CF970 */
extern void decal_strip_link_sector(s32 a0, s32 index); /* func_001CF910 */
extern s32 tex_bank_get(s32 index); /* func_00164530 */
extern s32 fx_tex_get_handle(s32 a0); /* func_0012EB20 */
extern void decal_strip_build_gs_state(s32 a0, s32 a1, s32 a2); /* func_001CFAA0 */
extern void skidmark_evict_oldest(void *ctx); /* func_0015EAF0 */
extern void skidmark_extrude_vertex(void *ctx, void *param_2, void *param_3, void *param_4, void *param_5, s32 mode); /* func_0015E2D0 */

extern s32 D_001EAB40[];

struct SlotEntry {
    s16 field_0;
    s16 field_2;
    u8 field_4;
    u8 field_5;
    u8 pad6[0x14];
};  /* 0x1A bytes (index * 26 in the original) */

struct Element {
    u8 pad[0x30];
};

struct ObjectCtx {
    u8 pad0[0x38];
    u8 byte_38;
    u8 pad39[0x7];
    u8 byte_40;
    u8 pad41[0xF];
    u128 quad_50;
    u128 quad_60;
    s16 index_70;
    s16 index_72;
    u8 pad74[0x4];
    s32 count_78;
    u8 pad7C[0xC];
    struct Element *elements_88;
    struct SlotEntry *slots_8c;
    u8 pad90[0x4];
    s32 id_94;
    s32 count_98;
    u8 pad9C[0x4];
    u8 buffer_A0[0x460];
    u8 buffer_500[0x120];
    s32 state_620;
};
_Static_assert(__builtin_offsetof(struct ObjectCtx, id_94) == 0x94, "layout");
_Static_assert(__builtin_offsetof(struct ObjectCtx, state_620) == 0x620, "layout");

/*
 * func_0015F580:
 * Updates object state, conditionally flushes buffered data when count > 2,
 * initializes quads from second argument, updates slot table entry and advances ring index.
 */
void skidmark_flush_strip(struct ObjectCtx *ctx, u128 *param_2, void *param_3)
{
    struct SlotEntry *slot;
    s32 val1;
    s32 val2;
    s16 nextIndex;

    slot = &ctx->slots_8c[ctx->index_72];

    if (ctx->count_98 >= 3) {
        decal_strip_pack_vif(ctx->id_94, ctx->count_98, ctx->buffer_A0, 0x1FD8E0, ctx->buffer_500);
        decal_strip_link_sector(ctx->id_94, ctx->byte_38);
    }

    ctx->state_620 = ctx->byte_40;
    val1 = tex_bank_get(0);
    val2 = fx_tex_get_handle(D_001EAB40[ctx->byte_40 * 2]);
    decal_strip_build_gs_state(ctx->id_94, val1, val2);

    ctx->count_98 = 0;
    ctx->quad_50 = *param_2;
    ctx->quad_60 = *param_2;

    skidmark_evict_oldest(ctx);

    slot->field_5 = ctx->byte_40;
    slot->field_0 = ctx->index_70;
    slot->field_2 = -1;
    slot->field_4 = 1;

    /* $a0 still = ctx (func_0015EAF0 never writes it); $a2=$t0=param_2, $a3=param_3, $t1=0 */
    skidmark_extrude_vertex(ctx, &ctx->elements_88[ctx->index_70], param_2, param_3, param_2, 0);

    if (ctx->index_70 < ctx->count_78 - 1) {
        nextIndex = ctx->index_70 + 1;
    } else {
        nextIndex = 0;
    }
    ctx->index_70 = nextIndex;
}
