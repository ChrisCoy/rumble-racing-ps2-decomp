/* @orig func_0014DF70 0x0014DF70 */
#include "ps2types.h"

/* Forward declarations */
void phys_box_sample_ground(u8 *obj, void *pos);
extern void phys_collider_query_ground(void *obj, void *pos); /* func_0014CFF0 */
extern f32 track_query_ground(void *p0, void *p1, void *p2); /* func_00162670 */

/*
 * Disassembly analysis:
 * In prologue:
 *   sd $ra, 0x30($sp)   (encoded as 7fbf0030 / sq / sd)
 *   sd $s2, 0x20($sp)   (7fb20020)
 *   sd $s1, 0x10($sp)   (7fb10010)
 *   move $s2, $a0       (70809628 is mmi/move or similar)
 *   jal func_0014CFF0
 *   move $s0, $zero     (or s1=0, s0=0)
 *
 * Loops:
 *   Outer loop: s1 from 0 to 1 (slti $v1, $s1, 2)
 *   Inner loop: s0 from 0 to 3 (slti $v1, $s0, 4)
 *
 * Inside loop:
 *   $v0 = s1 << 4 = s1 * 16
 *   $v1 = $s2 + $v0
 *   $v0 = s0 << 2 = s0 * 4
 *   $v0 = $v1 + $v0 = obj + s1 * 16 + s0 * 4
 *   $a0 = $v0 + 0x3b0
 *
 *   $v0 = s1 << 6 = s1 * 64
 *   $v1 = $s2 + $v0
 *   $v0 = s0 << 4 = s0 * 16
 *   $v0 = $v1 + $v0 = obj + s1 * 64 + s0 * 16
 *   $a1 = $v0 + 0x290
 *   jal func_00162670, $a2 = $v0 + 0x310
 *
 * Return value of func_00162670 is in $f0 (f32).
 * Then:
 *   sw $zero, 0x31c(base_64_16)
 *   lwc1 $f1, 0x294(base_64_16)
 *   lw $v1, 0x3b0(base_16_4)
 *   sub.s $f2, $f1, $f0
 *   lui $v1, 0xbe00 (-0.125f)
 *   mtc1 $v1, $f1
 *   c.ole.s $f2, $f1
 *   bc1t -> branch to if-body (0x14e028)
 *   if lw 0x3b0 == 0 -> branch to if-body (0x14e024)
 *   else:
 *     swc1 $f0, 0x1f0(base_16_4)
 *     goto 0x14e070
 *
 * If-body:
 *   lwc1 $f0, 0x78($s2)
 *   swc1 $f0, 0x1f0(base_16_4)
 *   lwc1 $f1, 0x294(base_64_16)
 *   sub.s $f2, $f1, $f0
 *   Notice: 0x14e058 - 0x14e060 is quadword copy (lq $w0, 0x120($s2); sq $w0, 0x310(base_64_16))!
 *   Followed by:
 *     lw $v1, 0xc($s2)
 *     lw $v1, 0($v1)
 *     sw $v1, 0x3b0(base_16_4)
 *
 * Merge point (0x14e070):
 *   swc1 $f2, 0x390(base_16_4)
 */

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

void phys_box_sample_ground(u8 *obj, void *pos) {
    s32 i;
    s32 j;

    phys_collider_query_ground(obj, pos); /* $a0/$a1 passed through unchanged */

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            u8 *base_16_4 = obj + i * 16 + j * 4;
            u8 *base_64_16 = obj + i * 64 + j * 16;
            f32 fRet = track_query_ground(base_16_4 + 0x3b0, base_64_16 + 0x290, base_64_16 + 0x310);

            *(u32 *)(base_64_16 + 0x31c) = 0;

            f32 diff = *(f32 *)(base_64_16 + 0x294) - fRet;

            if (*(s32 *)(base_16_4 + 0x3b0) == 0 || diff <= -0.125f) {
                f32 val78 = *(f32 *)(obj + 0x78);
                *(f32 *)(base_16_4 + 0x1f0) = val78;
                diff = *(f32 *)(base_64_16 + 0x294) - val78;

                /* 128-bit vector copy from obj + 0x120 to base_64_16 + 0x310 */
                *(Vec4 *)(base_64_16 + 0x310) = *(Vec4 *)(obj + 0x120);

                *(u32 *)(base_16_4 + 0x3b0) = **(u32 **)(obj + 0xc);
            } else {
                *(f32 *)(base_16_4 + 0x1f0) = fRet;
            }

            *(f32 *)(base_16_4 + 0x390) = diff;
        }
    }
}
