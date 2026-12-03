/* @orig func_001CFAA0 0x001CFAA0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void render_flush_dirty_state(void);

/*
 * Global variables
 * -0x7b50($gp) is resolved as a global pointer D_00xxxxxx
 */
extern u8 *g_render_state; /* lw $reg, -0x7b50($gp) */

/*
 * func_001CFAA0 (FUN_001cfaa0)
 *
 * Address: 0x001CFAA0
 * Packs several bitfield-like attributes from parameters into 64-bit registers
 * at offsets in the global object, temporarily overrides state variables,
 * invokes func_0012DF70, and restores previous state.
 */
void decal_strip_build_gs_state(u8 *param_1, u8 *param_2, u8 *param_3)
{
    u32 saved_610;
    u32 saved_574;
    u32 saved_608;
    u32 saved_60c;
    u32 val_v0;
    u8 *entry;
    u8 b_47;
    u64 v_3d0;
    u64 v_3b0;
    u64 v_3c0;
    u8 *gp_obj;

    /* param_1 + 0x20000 + 0x3fa8 = param_1 + 0x23fa8 */
    val_v0 = *(u32 *)(param_1 + 0x23fa8);

    /* Index calculation: byte at 0x44 * 12 + *(u32 *)(param_2 + 0x10) */
    entry = (u8 *)(*(u32 *)(param_2 + 0x10) + ((s8)param_3[0x44] * 12));

    /* Assemble 64-bit value for offset 0x3d0 (original uses sign-extending lh/lb into 64-bit dsll/or) */
    v_3d0 = ((u64)(s64)*(s16 *)(param_3 + 8))
          | (((u64)(s64)*(s16 *)(param_3 + 0xa)) << 14)
          | (((u64)(s64)*(s8 *)(param_3 + 0x30)) << 20)
          | (((u64)(s64)*(s8 *)(param_3 + 0x42)) << 26)
          | (((u64)(s64)*(s8 *)(param_3 + 0x43)) << 30)
          | ((u64)4 << 32)
          | (((u64)(s64)*(s16 *)(entry + 6)) << 37)
          | (((u64)(s64)*(s16 *)(entry + 0xa)) << 51)
          | ((u64)0x20000000 << 32);

    b_47 = param_3[0x47];

    /* Assemble 64-bit value for offset 0x3b0:
     * Bit 0: (b_47 & 1) ? 1 : 0
     * Bit 2: (b_47 & 2) ? 1 : 0 (shifted << 2)
     */
    v_3b0 = ((b_47 & 1) ? 1ULL : 0ULL) | (((b_47 & 2) ? 1ULL : 0ULL) << 2);

    /* Assemble 64-bit value for offset 0x3c0:
     * - lh at 0x14
     * - lh at 0x16 << 14
     * - lh at 0x20 << 20 (001CFB64: lh $a3, 0x20($a2); dsll 0x14)
     * - lh at 0x22 << 34 (dsll32 2)
     * - lh at 0x2c << 40 (dsll32 8)
     * - lh at 0x2e << 54 (dsll32 0x16)
     */
    v_3c0 = ((u64)(s64)*(s16 *)(param_3 + 0x14))
          | (((u64)(s64)*(s16 *)(param_3 + 0x16)) << 14)
          | (((u64)(s64)*(s16 *)(param_3 + 0x20)) << 20)
          | (((u64)(s64)*(s16 *)(param_3 + 0x22)) << 34)
          | (((u64)(s64)*(s16 *)(param_3 + 0x2c)) << 40)
          | (((u64)(s64)*(s16 *)(param_3 + 0x2e)) << 54);

    gp_obj = g_render_state;

    *(u64 *)(gp_obj + 0x3d0) = v_3d0;
    *(u64 *)(gp_obj + 0x3b0) = v_3b0;
    *(u64 *)(gp_obj + 0x3c0) = v_3c0;

    *(u32 *)(gp_obj + 0x3f8) = 1;
    *(u64 *)(gp_obj + 0x3f0) |= 0x10000ULL;

    saved_610 = *(u32 *)(gp_obj + 0x610);
    saved_574 = *(u32 *)(gp_obj + 0x574);
    saved_608 = *(u32 *)(gp_obj + 0x608);
    saved_60c = *(u32 *)(gp_obj + 0x60c);

    *(u32 *)(gp_obj + 0x610) = 0;
    *(u32 *)(gp_obj + 0x574) = val_v0;
    *(u32 *)(gp_obj + 0x608) = 0;
    *(u32 *)(gp_obj + 0x60c) = 6;

    render_flush_dirty_state();

    *(u32 *)(gp_obj + 0x610) = saved_610;
    *(u32 *)(gp_obj + 0x574) = saved_574;
    *(u32 *)(gp_obj + 0x608) = saved_608;
    *(u32 *)(gp_obj + 0x60c) = saved_60c;
}
