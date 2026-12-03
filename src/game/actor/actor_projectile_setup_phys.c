/* @orig func_00182660 0x00182660 */
#include "ps2types.h"

/* Forward declaration / Callees */
extern void *phys_prop_get_preset(s32); /* func_0014AFA0 */
extern void *phys_obj_create(void *); /* func_0014A630 */
extern s32 actor_projectile_aim_target(f32 time_step, void *obj, f32 *out_dir, f32 *out_base_pos, f32 *out_target_pos); /* func_00182370 */
extern s32 fx_spawn_timed_burst(void *); /* func_00135DD0 */
extern s32 fx_spark_spawn(void *); /* func_00173B40 */

/*
 * func_00182660:
 * Initializes and configures vehicle or object physics/subsystem parameters.
 */
#define stack_buf (locals - 0x40)

s32 actor_projectile_setup_phys(f32 arg_f12, u8 *obj) {
    /* original frame: sp+0x00..0x3F register saves, locals sp+0x40..0x11F (lq/sq/sqc2 -> 16-aligned) */
    u8 locals[0xE0] __attribute__((aligned(16)));
    void *res_afa0;
    u8 *sub_obj;
    u8 *ref_f4;
    u8 mode;

    res_afa0 = phys_prop_get_preset(1);
    *(u8 **)(stack_buf + 0x40) = obj + 0x10;

    if (res_afa0 == NULL) {
        return 0;
    }

    *(u32 *)(stack_buf + 0x44) = *(u32 *)(obj + 0x80);
    *(u8 **)(stack_buf + 0x48) = obj + 0xb4;

    /* Quadword copy from obj + 0x40 to stack_buf + 0x50 (via 128-bit MMI / lq/sq) */
    ps2_copy_qword((u32)(stack_buf + 0x50), (u32)(obj + 0x40)); /* lq/sq: low 4 address bits ignored */

    *(u8 *)(stack_buf + 0x60) = *(u8 *)((u8 *)res_afa0 + 4);

    *(f32 *)(stack_buf + 0x70) = 1.0f;
    *(f32 *)(stack_buf + 0x74) = 1.0f;
    *(f32 *)(stack_buf + 0x78) = 1.0f;
    *(u32 *)(stack_buf + 0x7c) = 0;

    *(f32 *)(stack_buf + 0x84) = *(f32 *)((u8 *)res_afa0 + 8);
    *(f32 *)(stack_buf + 0x88) = *(f32 *)((u8 *)res_afa0 + 0xc);
    *(f32 *)(stack_buf + 0x8c) = *(f32 *)((u8 *)res_afa0 + 0x10);
    *(u32 *)(stack_buf + 0x90) = 0;

    /* Scaled calculation: (*(float*)(res_afa0 + 0x18) * 4.448f * 209.97f * 0.0009765625f) / 2.0115292f */
    *(f32 *)(stack_buf + 0x80) = (*(f32 *)((u8 *)res_afa0 + 0x18) * 0x1.1cac080000000p+2f /* 0x408E5604 (orig; decimal 4.44800043 rounds elsewhere) */ * 209.970001f * 0.0009765625f) / 2.01152921f;
    *(u32 *)(stack_buf + 0x94) = 0;
    *(u32 *)(stack_buf + 0x98) = 0;

    sub_obj = (u8 *)phys_obj_create(stack_buf + 0x40);
    if (sub_obj == NULL) {
        return 0;
    }

    *(u8 **)(obj + 0xa8) = sub_obj;
    *(u8 **)(sub_obj + 0x40) = obj;

    *(u32 *)(*(u8 **)(sub_obj + 0x40) + 0xd4) |= 8;

    ref_f4 = *(u8 **)(obj + 0xf4);
    mode = *(u8 *)(ref_f4 + 0xc6);
    if (mode == 1 || mode == 7) {
        u8 *sub_c = *(u8 **)(*(u8 **)(obj + 0xa8) + 0xc);
        actor_projectile_aim_target(arg_f12, *(void **)(ref_f4 + 0xa8), (f32 *)(sub_c + 0x60), (f32 *)(sub_c + 0xd0), (f32 *)(stack_buf + 0xa0));
    }

    if (*(u8 *)(obj + 0xec) == 2) {
        *(s32 *)(obj + 0x108) = fx_spawn_timed_burst(obj + 0x10);
        *(u32 *)(obj + 0x104) = 0;
    } else {
        *(f32 *)(stack_buf + 0xc0) = 0.0625f;
        *(f32 *)(stack_buf + 0xc4) = 0.03125f;
        *(f32 *)(stack_buf + 0xc8) = 0.5f;
        *(f32 *)(stack_buf + 0xcc) = 0.300000012f;
        *(u32 *)(stack_buf + 0xd0) = 0;
        *(u32 *)(stack_buf + 0xd4) = 0;
        *(u32 *)(stack_buf + 0xd8) = 0;
        *(u32 *)(stack_buf + 0xdc) = 0;
        *(u32 *)(stack_buf + 0xe0) = 0;
        *(u32 *)(stack_buf + 0xe4) = 0;
        *(u32 *)(stack_buf + 0xe8) = 0;
        *(f32 *)(stack_buf + 0xec) = 0.100000001f;
        *(u32 *)(stack_buf + 0xf0) = 0;
        *(u32 *)(stack_buf + 0xf4) = 0;
        *(f32 *)(stack_buf + 0xf8) = 0.0625f;
        *(u32 *)(stack_buf + 0xfc) = 0;
        *(u32 *)(stack_buf + 0x100) = 0;
        *(u32 *)(stack_buf + 0x104) = 0;
        *(u32 *)(stack_buf + 0x108) = 0;
        *(u32 *)(stack_buf + 0x10c) = 0;
        *(u32 *)(stack_buf + 0x110) = 0;
        *(u32 *)(stack_buf + 0x114) = 0x10;
        *(u8 **)(stack_buf + 0x118) = *(u8 **)(sub_obj + 0xc) + 0xa0;

        /* sqc2 vf0, 0xb0(sp): vf0 = (0, 0, 0, 1.0) */
        *(f32 *)(stack_buf + 0xb0) = 0.0f;
        *(f32 *)(stack_buf + 0xb4) = 0.0f;
        *(f32 *)(stack_buf + 0xb8) = 0.0f;
        *(f32 *)(stack_buf + 0xbc) = 1.0f;

        *(s32 *)(obj + 0x104) = fx_spark_spawn(stack_buf + 0xb0);
        *(u32 *)(obj + 0x108) = 0;
    }

    return 1;
}
