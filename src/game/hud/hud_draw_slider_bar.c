/* @orig func_001B15A0 0x001B15A0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gfx_draw_quad_solid(f32 a0, f32 a1, f32 a2, f32 a3, void *a4);

/*
 * Global data referenced via $gp offsets:
 *   0x001B160C: addiu $a0, $gp, -0x4680  -> D_001ED070
 *   0x001B168C: addiu $a0, $gp, -0x4690  -> D_001ED060
 *   0x001B16E4: addiu $a0, $gp, -0x4670  -> D_001ED080
 */
extern u8 D_001ED070[];
extern u8 D_001ED060[];
extern u8 D_001ED080[];

/*
 * func_001B15A0:
 * Calculates scaled coordinates and dimensions from integer parameters,
 * making three sequential calls to func_001AEC40.
 *
 * Notice the save/restore instructions (0x7fb* / 0x7bb*) at prologue/epilogue
 * are R5900 128-bit multimedia / quadword register stores/loads (sq/lq) or
 * standard register saves (sd/ld / sqc2 etc.) into $sp, saving $ra, $s3, $s2, $s1, $s0.
 *
 * Scale factors:
 *   0x3b004020 = 0.0019569471f
 *   0x3b129cec = 0.0022371365f
 *   0x3d00494e = 0.031319916f
 *   0x3cc06030 = 0.023483365f
 *   0x3cdbeb62 = 0.026846174f
 *   0x3ca05028 = 0.019570183f
 *   0x3cb74427 = 0.022371365f
 *
 * Division by 100:
 *   Multiplier 0x51eb851f with >> 5 represents signed division by 100.
 */
static inline f32 u2f(u32 u) {
    union { u32 i; f32 f; } v = { u };
    return v.f;
}

void hud_draw_slider_bar(s32 x, s32 y, s32 width, s32 height) {
    s32 adj_x;

    gfx_draw_quad_solid((f32)x * u2f(0x3b004020),
                  (f32)y * u2f(0x3b129cec),
                  (f32)width * u2f(0x3b004020),
                  u2f(0x3d00494e),
                  D_001ED070);

    adj_x = x + ((width - 15) * (height + 1)) / 100;

    gfx_draw_quad_solid((f32)(adj_x + 1) * u2f(0x3b004020),
                  (f32)(y + 1) * u2f(0x3b129cec),
                  u2f(0x3cc06030),
                  u2f(0x3cdbeb62),
                  D_001ED060);

    gfx_draw_quad_solid((f32)(adj_x + 2) * u2f(0x3b004020),
                  (f32)(y + 2) * u2f(0x3b129cec),
                  u2f(0x3ca05028),
                  u2f(0x3cb74427),
                  D_001ED080);
}
