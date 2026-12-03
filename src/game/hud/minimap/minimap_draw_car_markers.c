/* @orig func_001C9B80 0x001C9B80 */
#include "ps2types.h"

/* Extern Declarations */
extern s32 minimap_emit_marker_quad(f32 size, void *unused_a0, f32 **p_vtx, u32 **p_col, u32 **p_norm, f32 *in_pos, u128 *p_col_in); /* func_001C94B0 */
extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern s32 tex_bank_find_by_id(void *, s32); /* func_00128600 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32 src, s32 qwc); /* func_0012C340 */
extern void prim_draw(s32, void *, void *, void *, s32); /* func_0016FD80 */

#define gp_cnt0b80   (*(s32 volatile *)(ps2_gp + 0x0B80))
#define gp_arr0b90   ((void * volatile *)(ps2_gp + 0x0B90))
extern void *D_001F1CA0[];    /* 0x1F1CA0 lookup table */
#define gp_tbl9a30   ((u8 *)(ps2_gp - 0x65D0))
#define gp_ptr_c300  (*(u32 * volatile *)(ps2_gp - 0x3D00))
#define gp_obj7b50   (*(u8 * volatile *)(ps2_gp - 0x7B50))

struct TargetParam {
    u8 pad[0x10];
    s32 index;
};

/*
 * func_001C9B80
 *
 * Processes vehicle/sound transforms and submits sound / particle buffers.
 */
void minimap_draw_car_markers(struct TargetParam *param_1)
{
    u8 buf1[512] __attribute__((aligned(16))); /* sp+0x30 */
    u8 buf2[512] __attribute__((aligned(16))); /* sp+0x230 */
    u8 buf3[512] __attribute__((aligned(16))); /* sp+0x430 */
    void *bufs[3]; /* sp+0x630, 0x640, 0x650 */
    u64 vStack_660[2] __attribute__((aligned(16))); /* sp+0x660 */
    u32 vStack_670[4] __attribute__((aligned(16))); /* sp+0x670 */
    u16 stack_68c;     /* sp+0x68c */

    void *target;
    void **entry_ptr;
    s32 total_count;
    s32 i;
    u32 phase;
    f32 t;
    void *obj;
    s32 sub_idx;
    u8 *elem;
    u8 *sub_elem;
    u64 val_310, val_2f0, val_300;
    u8 *gp_obj;

    bufs[0] = buf1;
    bufs[1] = buf2;
    bufs[2] = buf3;

    entry_ptr = (void **)&gp_arr0b90[gp_cnt0b80 - 1];
    target = D_001F1CA0[param_1->index * 5];

    total_count = 0;
    i = 0;

    while (i < gp_cnt0b80) {
        void *current = *entry_ptr;
        if (current != target) {
            u8 b = *(u8 *)((u8 *)current + 0xC8);
            u64 *src_660 = (u64 *)((u8 *)current + 0x40);
            u64 *src_670 = (u64 *)&gp_tbl9a30[b * 16];

            vStack_660[0] = src_660[0];
            vStack_660[1] = src_660[1];
            vStack_670[0] = ((u32 *)src_670)[0];
            vStack_670[1] = ((u32 *)src_670)[1];
            vStack_670[2] = ((u32 *)src_670)[2];
            vStack_670[3] = 0x3F000000; /* 0.5f */

            total_count += minimap_emit_marker_quad(0.08f, param_1, (f32 **)&bufs[0], (u32 **)&bufs[1], (u32 **)&bufs[2], (f32 *)vStack_660, (u128 *)vStack_670);   /* callee advances the three buffer pointers */
        }
        entry_ptr--;
        i++;
    }

    {
        u8 b = *(u8 *)((u8 *)target + 0xC8);
        u64 *src_660 = (u64 *)((u8 *)target + 0x40);
        u64 *src_670 = (u64 *)&gp_tbl9a30[b * 16];

        vStack_660[0] = src_660[0];
        vStack_660[1] = src_660[1];
        vStack_670[0] = ((u32 *)src_670)[0];
        vStack_670[1] = ((u32 *)src_670)[1];
        vStack_670[2] = ((u32 *)src_670)[2];
        vStack_670[3] = 0x3F000000;
    }

    phase = gp_ptr_c300[0x654 / 4] & 0x1FF;
    if (phase >= 0x100) {
        phase = 0x200 - phase;
    }
    t = ((f32)(s32)phase / 256.0f) * 0.04f + 0.08f;

    total_count += minimap_emit_marker_quad(t, param_1, (f32 **)&bufs[0], (u32 **)&bufs[1], (u32 **)&bufs[2], (f32 *)vStack_660, (u128 *)vStack_670);   /* callee advances the three buffer pointers */

    gp_obj = gp_obj7b50;
    *(u64 *)(gp_obj + 0x590) = 0x58;
    *(u8 *)(gp_obj + 0x5a0) &= ~1;
    *(u64 *)(gp_obj + 0x600) |= 0x20000;

    stack_68c = (stack_68c & 0x003F) | 0x1C0;
    *(u8 *)&stack_68c = (*(u8 *)&stack_68c & ~0x3F) | 0x3F;

    obj = (void *)tex_bank_get(0);
    sub_idx = tex_bank_find_by_id(obj, stack_68c);

    elem = (u8 *)*(u32 *)((u8 *)obj + 0xC) + sub_idx * 72;
    sub_elem = (u8 *)*(u32 *)((u8 *)obj + 0x10) + *(s8 *)(elem + 0x44) * 12;

    val_310 = ((u64)*(s16 *)(elem + 0x8)) |
              ((u64)*(s16 *)(elem + 0xA) << 14) |
              ((u64)*(s8 *)(elem + 0x30) << 20) |
              ((u64)*(s8 *)(elem + 0x42) << 26) |
              ((u64)*(s8 *)(elem + 0x43) << 30) |
              ((u64)4 << 32) |
              ((u64)*(s16 *)(sub_elem + 6) << 37) |
              ((u64)*(s16 *)(sub_elem + 10) << 51) |
              ((u64)0x20000000 << 32);

    val_2f0 = ((u64)(*(s8 *)(elem + 0x47) & 1)) |
              ((u64)((*(s8 *)(elem + 0x47) & 2) != 0) << 2);

    val_300 = ((u64)*(s16 *)(elem + 0x14)) |
              ((u64)*(s16 *)(elem + 0x16) << 14) |
              ((u64)*(s16 *)(elem + 0x20) << 20) |
              ((u64)*(s16 *)(elem + 0x22) << 34) |
              ((u64)*(s16 *)(elem + 0x2C) << 40) |
              ((u64)*(s16 *)(elem + 0x2E) << 54);

    *(u64 *)(gp_obj + 0x310) = val_310;
    *(u64 *)(gp_obj + 0x2F0) = val_2f0;
    *(u64 *)(gp_obj + 0x300) = val_300;
    *(u32 *)(gp_obj + 0x338) = 1;
    *(u64 *)(gp_obj + 0x330) |= 0x10000;

    /* Offset +0xC0 mirror */
    *(u64 *)(gp_obj + 0x3D0) = val_310;
    *(u64 *)(gp_obj + 0x3B0) = val_2f0;
    *(u64 *)(gp_obj + 0x3C0) = val_300;
    *(u32 *)(gp_obj + 0x3F8) = 1;
    *(u64 *)(gp_obj + 0x3F0) |= 0x10000;

    *(u64 *)(gp_obj + 0x280) = 0x44;
    *(u64 *)(gp_obj + 0x330) |= 0x40000;
    *(u64 *)(gp_obj + 0x340) = 0x44;
    *(u64 *)(gp_obj + 0x3F0) |= 0x40000;

    render_flush_dirty_state();

    gp_obj = gp_obj7b50;   /* re-read: func_0012DF70 may swap the render-state buffer */
    if (*(s32 *)(gp_obj + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gp_obj + 0x574), *(s32 *)(gp_obj + 0x608));
        gp_obj = gp_obj7b50;
        *(s32 *)(gp_obj + 0x610) += *(s32 *)(gp_obj + 0x608);
        *(s32 *)(gp_obj + 0x574) = *(s32 *)(gp_obj + 0x570) +
                                   *(s32 *)(gp_obj + 0x614) * 160000 +
                                   *(s32 *)(gp_obj + 0x610) * 16;
        *(s32 *)(gp_obj + 0x608) = 0;
    }

    prim_draw(6, buf1, buf2, buf3, total_count * 2);
}
