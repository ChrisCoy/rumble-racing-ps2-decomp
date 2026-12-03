/* @orig func_001AA670 0x001AA670 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 *fx_bolt_alloc_slot(u8 *obj);
extern void fx_bolt_transform_endpoint(u8 *a0, u128 *a1, void *a2);
extern void fx_bolt_build_frame(u8 *out_mat, void *target, void *pos, f32 scale);
extern void fx_bolt_generate_path(f32 f12, u8 *ctx);

/*
 * func_001AA670
 *
 * Allocates/fetches an object via func_001AA610(), initializes its transform
 * or vector data (using 128-bit MMI quadword transfers), calls setup/update
 * functions, sets initial state/flags, and increments the active count.
 *
 * Note on R5900 instructions:
 * The disassembly contains MMI quadword operations:
 * - 0x7fbf0020 / 0x7fb10010 / 0x7fb00000: sq $ra, 0x20($sp) / sq $s1, 0x10($sp) / sq $s0, 0x0($sp)
 * - 0x70a05628 / 0x70c04e28: lq $t2, 0x10($a1) / lq $t1, 0x0($a1) (or from a0/sp)
 * - 0x70808628 / 0x70408e28: sq $v0, ... / sq ...
 * - 0x79480000 / 0x7c480000 / 0x79280000 / 0x7c480000: quadword copies (sq $t2, 0x40($s1); sq $t1, 0x50($s1))
 * - 0x71402e28 / 0x71202e28: quadword stores/loads for parameters
 * - 0x7bbf0020 / 0x7bb10010 / 0x7bb00000: lq $ra, 0x20($sp) / lq $s1, 0x10($sp) / lq $s0, 0x0($sp)
 */
void fx_bolt_spawn_arc(u8 *obj, u128 *vecA, u128 *vecB)
{
    u128 stack_vec1[1]; /* sp + 0x30 */
    u128 stack_vec2[1]; /* sp + 0x40 */
    u8 *item = fx_bolt_alloc_slot(obj);

    if (item != NULL) {
        /* 128-bit vector copies: offset 0x40 and 0x50 */
        *(u128 *)(item + 0x40) = *vecA;
        *(u128 *)(item + 0x50) = *vecB;

        fx_bolt_transform_endpoint(obj + 0x10, vecA, stack_vec1);
        fx_bolt_transform_endpoint(obj + 0x40, vecB, stack_vec2);

        fx_bolt_build_frame(item, stack_vec1, stack_vec2, *(f32 *)(obj + 0xa0));
        fx_bolt_generate_path(*(f32 *)(obj + 0xa4), item); /* $a0 still = item after the leaf call */

        *(f32 *)(item + 0x6c) = *(f32 *)(obj + 0x94);
        *(f32 *)(item + 0x70) = 1.0f;
        *(u32 *)(item + 0x74) = 0;
        *(u32 *)(item + 0x78) &= ~1;

        *(s32 *)(obj + 0x88) += 1;
    }
}
