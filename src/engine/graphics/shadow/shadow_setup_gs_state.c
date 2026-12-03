/* @orig func_001CDED0 0x001CDED0 */
#include "ps2types.h"

extern s32 tex_bank_find_by_id(u32 a0, u16 a1); /* func_00128600 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void render_load_matrix_block(u32 a0); /* func_0012DDA0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void camera_store_model_matrix(u32 a0, s32 a1); /* func_00155030 */
extern void camera_update_mvp_matrix(u32 a0); /* func_00155170 */
extern void camera_apply_model_matrix(u32 a0); /* func_00155220 */
extern void camera_update_frustum_planes(u32 a0, s32 a1); /* func_00155B60 */
extern u32 tex_bank_get(s32 index); /* func_00164530 */

/* Configures projection/view matrices and GS texture/alpha registers for effect rendering. */
void shadow_setup_gs_state(u32 a0, u32 a1) {
    u8 mode;
    u32 base;
    f32 saved_f38;
    u16 sp4c = 0;
    u8 d8;
    u32 tex_info;
    s32 idx;
    u32 entry, sub;
    u64 tex0, clamp, miptbp, alpha;

    camera_store_model_matrix(a1, 0);
    mode = *(u8 *)(a0 + 0x25a4);
    if (mode == 1) {
        return;
    }

    if (mode == 2 || mode == 3) {
        s32 i;
        camera_apply_model_matrix(a1);
        *(u32 *)(GP32(-0x7b50) + 0x58c) = 0;
        *(u64 *)(GP32(-0x7b50) + 0x600) |= 0x200;

        base = GP32(-0x7b50);
        for (i = 0; i < 16; i++) {
            *(u32 *)(base + 0x50 + i * 4) = *(u32 *)(a1 + 0x80 + i * 4);
        }
        base = GP32(-0x7b50);
        *(u64 *)(base + 0x600) |= 2;
        base = GP32(-0x7b50);
        if (*(u8 *)(base + 0x90) != 1) {
            *(u8 *)(base + 0x90) = 1;
            *(u64 *)(GP32(-0x7b50) + 0x600) |= 2;
        }

        camera_update_frustum_planes(a1, 0);
        render_load_matrix_block(a1);

        base = GP32(-0x7b50);
        for (i = 0; i < 16; i++) {
            *(u32 *)(base + 0xf0 + i * 4) = *(u32 *)(a1 + 0x100 + i * 4);
        }
        base = GP32(-0x7b50);
        *(u64 *)(base + 0x600) |= 8;
        base = GP32(-0x7b50);
        if (*(u8 *)(base + 0x130) != 1) {
            *(u8 *)(base + 0x130) = 1;
            *(u64 *)(GP32(-0x7b50) + 0x600) |= 8;
        }
    } else if (mode == 0) {
        camera_update_mvp_matrix(a1);
        *(u32 *)(GP32(-0x7b50) + 0x58c) = 1;
        *(u64 *)(GP32(-0x7b50) + 0x600) |= 0x200;
    }

    base = GP32(-0x7b50);
    *(u32 *)(base + 0x588) = 0;
    *(u64 *)(GP32(-0x7b50) + 0x600) |= 0x100;
    *(u64 *)(GP32(-0x7b50) + 0x600) |= 0x80000000ULL;

    saved_f38 = *(f32 *)(a1 + 0x38);
    *(f32 *)(a1 + 0x38) = saved_f38 + 160.0f * (0.0032786885f * *(f32 *)(a1 + 0x468));

    base = GP32(-0x7b50);
    {
        s32 i;
        for (i = 0; i < 16; i++) {
            *(u32 *)(base + i * 4) = *(u32 *)(a1 + i * 4);
        }
    }
    base = GP32(-0x7b50);
    *(u64 *)(base + 0x600) |= 1;
    base = GP32(-0x7b50);
    if (*(u8 *)(base + 0x40) != 1) {
        *(u8 *)(base + 0x40) = 1;
        *(u64 *)(GP32(-0x7b50) + 0x600) |= 1;
    }

    *(f32 *)(a1 + 0x38) = saved_f38;
    *(u64 *)(GP32(-0x7b50) + 0x590) = 600;
    *(u8 *)(GP32(-0x7b50) + 0x5a0) &= 0xfe;
    *(u64 *)(GP32(-0x7b50) + 0x600) |= 0x20000;

    base = GP32(-0x7b50);
    *(u8 *)(base + 0x2a4) = (*(u8 *)(base + 0x2a4) & 0xfe) | 1;
    *(u64 *)(base + 0x330) |= 0x1000;
    *(u8 *)(base + 0x364) = (*(u8 *)(base + 0x364) & 0xfe) | 1;
    *(u64 *)(base + 0x3f0) |= 0x1000;

    d8 = *(u8 *)(a0 + 0x25d8);
    sp4c = (sp4c & 0x3f) | (((*(s32 *)(ps2_gp - 0x3bdc + d8 * 12) >> 4) & 0x3ff) << 6);
    sp4c = (sp4c & ~0x3f) | ((*(s32 *)(ps2_gp - 0x3bd8 + d8 * 12) >> 4) & 0x3f);

    d8 = *(u8 *)(a0 + 0x25d8);
    tex_info = tex_bank_get(*(u32 *)(ps2_gp - 0x3be0 + d8 * 12));
    idx = tex_bank_find_by_id(tex_info, sp4c);

    entry = *(u32 *)(tex_info + 0xc) + idx * 0x48;
    sub = *(u32 *)(tex_info + 0x10) + *(s8 *)(entry + 0x44) * 12;

    tex0 = (u64)*(s16 *)(entry + 8) |
           ((u64)*(s16 *)(entry + 0xa) << 14) |
           ((u64)*(s8 *)(entry + 0x30) << 20) |
           ((u64)*(s8 *)(entry + 0x42) << 26) |
           ((u64)*(s8 *)(entry + 0x43) << 30) |
           (4ULL << 32) |
           ((u64)*(s16 *)(sub + 6) << 37) |
           ((u64)*(s16 *)(sub + 0xa) << 51) |
           (0x20000000ULL << 32);

    clamp = (u64)((*(u8 *)(entry + 0x47) & 1) ? 1 : 0) |
            ((u64)((*(u8 *)(entry + 0x47) & 2) ? 1 : 0) << 2);

    miptbp = (u64)*(s16 *)(entry + 0x14) |
             ((u64)*(s16 *)(entry + 0x16) << 14) |
             ((u64)*(s16 *)(entry + 0x20) << 20) |
             ((u64)*(s16 *)(entry + 0x22) << 34) |
             ((u64)*(s16 *)(entry + 0x2c) << 40) |
             ((u64)*(s16 *)(entry + 0x2e) << 54);

    base = GP32(-0x7b50);
    *(u64 *)(base + 0x310) = tex0;
    *(u64 *)(base + 0x2f0) = clamp;
    *(u64 *)(base + 0x300) = miptbp;
    *(u32 *)(base + 0x338) = 1;
    *(u64 *)(base + 0x330) |= 0x10000;
    *(u64 *)(base + 0x3d0) = tex0;
    *(u64 *)(base + 0x3b0) = clamp;
    *(u64 *)(base + 0x3c0) = miptbp;
    *(u32 *)(base + 0x3f8) = 1;
    *(u64 *)(base + 0x3f0) |= 0x10000;

    alpha = ((u64)((s32)(*(f32 *)(a0 + 0x25a8) * 0.4f) & 0xff) << 32) | 0x62;
    base = GP32(-0x7b50);
    *(u64 *)(base + 0x280) = alpha;
    *(u64 *)(base + 0x330) |= 0x40000;
    *(u64 *)(base + 0x340) = alpha;
    *(u64 *)(base + 0x3f0) |= 0x40000;

    base = GP32(-0x7b50);
    *(u64 *)(base + 0x3e0) = ((u64)(s32)(*(f32 *)(a1 + 0x5b8) * 16.0f) << 32) |
                             ((u64)*(s32 *)(a1 + 0x5b4) << 19) |
                             0x60;
    *(u64 *)(base + 0x3f0) |= 0x4000;
    render_flush_dirty_state();

    base = GP32(-0x7b50);
    if (*(s32 *)(base + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));
        base = GP32(-0x7b50);
        *(s32 *)(base + 0x610) += *(s32 *)(base + 0x608);
        base = GP32(-0x7b50);
        *(s32 *)(base + 0x574) = *(s32 *)(base + 0x570) + *(s32 *)(base + 0x614) * 160000 + (*(s32 *)(base + 0x610) << 4);
        *(s32 *)(GP32(-0x7b50) + 0x608) = 0;
    }
}
