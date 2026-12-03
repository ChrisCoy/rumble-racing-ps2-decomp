/* @orig func_001D5780 0x001D5780 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void hud_draw_element(f32 x, f32 y, f32 z, void *p, f32 *colors); /* func_001D6F30 */

/*
 * func_001D5780:
 * Updates an accumulator/timer at offset 0xb4 of arg1 by adding delta (f12).
 * If the updated value exceeds the threshold at 0x90, returns 1.
 * Otherwise, performs vector/matrix calculations via VU0/COP2,
 * checks a string pointer at offset 0x94 (v1 + 0x84), and optionally calls
 * func_001D6F30 with offset positions before returning 0.
 *
 * Note: Uses COP2/VU0 macro instructions or inline assembly for VU operations
 * if needed, but since C doesn't directly map COP2 instructions like vmaddbc,
 * we handle the logic and cop2 calls accordingly. However, C can compile
 * inline asm or naked function if exact bit-level opcode preservation is required.
 */
s32 hud_text_node_update(void *arg0, u8 *arg1, f32 delta) {
    arg1[0xb4 / sizeof(u8)]; /* touch */
    f32 *pB4 = (f32 *)(arg1 + 0xb4);
    f32 newVal = *pB4 + delta;
    *pB4 = newVal;

    f32 limit = *(f32 *)(arg1 + 0x90);
    if (newVal > limit) {
        return 1;
    }

    u8 *v1 = arg1 + 0x10;
    f32 valB4 = *pB4;
    f32 valB0 = *(f32 *)(arg1 + 0xb0);
    f32 val70 = *(f32 *)(v1 + 0x70);
    f32 val0_20 = *(f32 *)((u8 *)arg0 + 0x20);

    f32 f14 = (val70 + (valB4 * valB0)) * val0_20;

    /* COP2 vector calculation: (arg1 + 0x60) + (arg1 + 0xa0) * valB4 */
    f32 tmp_vec[4] __attribute__((aligned(16)));  /* callee reads it with lq */
    {
        const f32 *v60 = (const f32 *)(v1 + 0x50);
        const f32 *va0 = (const f32 *)(arg1 + 0xa0);
        for (int k = 0; k < 4; k++) {
            tmp_vec[k] = v60[k] + va0[k] * valB4;
        }

    }

    u8 *str = *(u8 **)(v1 + 0x84);
    if (str != NULL) {
        if (*str != '\0') {
            f32 x = *(f32 *)(v1 + 0x78) + *(f32 *)((u8 *)arg0 + 0x18);
            f32 y = *(f32 *)(v1 + 0x7c) + *(f32 *)((u8 *)arg0 + 0x1c);
            hud_draw_element(x, y, f14, arg1 + 0x10, tmp_vec);  /* original: $a1 = &sp[0x10] (the sqc2 result) */
        }
    }

    return 0;
}
