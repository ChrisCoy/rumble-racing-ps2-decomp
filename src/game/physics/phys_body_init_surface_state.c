/* @orig func_00148010 0x00148010 */
#include "ps2types.h"

/*
 * Disassembly analysis:
 * 00148010: lui $v1, 0x20
 * 00148014: movz $v1, $zero, $a1    -> if (!arg1) v1 = 0; else v1 = 0x200000;
 * 00148018: sw $v1, 0x1c($a0)
 * 0014801C: lui $v1, 0x4080         -> 4.0f (0x40800000)
 * 00148020: sw $v1, 0x28($a0)
 * 00148024: sw $zero, 0x20($a0)
 * 00148028: lui $v1, 0x3f80         -> 1.0f (0x3f800000)
 * 0014802C: sw $v1, 0x24($a0)
 * 00148030: beqz $a1, 0x148080      -> if (arg1 != 0) { ... }
 * 00148034: sw $zero, 0x30($a0)     -> delay slot: arg0->field_30 = 0
 * 00148038: lw $a1, 0x10($a0)
 * 0014803C: lw $v1, 0xc($a1)
 * 00148040: lw $v1, ($v1)
 * 00148044: beql $v1, $zero, 0x148058
 * 00148048: addiu $v1, $zero, 1     -> if (*(int*)a1->field_c == 0) index = 1;
 * 0014804C: lhu $v1, 0xe($v1)       -> else index = (((s16)*(u16*)(v1 + 0xe)) >> 7) & 0xf;
 * 00148050: sra $v1, $v1, 7
 * 00148054: andi $v1, $v1, 0xf
 * 00148058: b 0x148064
 * 0014805C: nop
 * 00148060: sw $v1, ($zero)         -> unreachable / alignment trap / padding
 * 00148064: lwc1 $f1, 0x78($a1)
 * 00148068: sll $a1, $v1, 2
 * 0014806C: addiu $v1, $gp, -0x6fb0 -> &D_001EA740
 * 00148070: addu $v1, $v1, $a1
 * 00148074: lwc1 $f0, ($v1)
 * 00148078: add.s $f0, $f1, $f0
 * 0014807C: swc1 $f0, 0x2c($a0)
 * 00148080: lw $v1, 0xc($a0)
 * 00148084: lw $a1, 0x10($a0)
 * 00148088: addiu $v1, $v1, 0xd0
 * 0014808C: addiu $a0, $a1, 0x130
 * 00148090: 78680000 -> R5900 quadword copy: lq $t0, 0xd0($v1) / sq $t0, 0x130($a1) (or 128-bit load/store)
 * Note: Instructions 0x78680000 and 0x7c880000 in standard R5900 are:
 *   78680000: lq $t0, 0($v1) / quadword transfer
 *   7c880000: sq $t0, 0($a0)
 * 00148098: jr $ra
 * 0014809C: nop
 */

extern f32 D_001EA740[];

typedef struct Vec4 {
    u32 w[4];
} Vec4;

typedef struct TargetStruct {
    u8 pad0[0xc];
    u8 *field_0c;
    u8 *field_10;
    u8 pad14[0x8];
    u32 field_1c;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    u32 field_30;
} TargetStruct;

/* Initialize and configure object state and copy 128-bit transform/vector data */
void phys_body_init_surface_state(TargetStruct *obj, s32 flag) {
    obj->field_1c = flag ? 0x200000 : 0;
    obj->field_28 = 4.0f;
    obj->field_20 = 0.0f;
    obj->field_24 = 1.0f;
    obj->field_30 = 0;

    if (flag != 0) {
        u8 *sub = obj->field_10;
        u8 *ptr = *(u8 **)(sub + 0xc);
        u8 *inner = *(u8 **)ptr;
        s32 index;

        if (inner == NULL) {
            index = 1;
        } else {
            s16 val = *(u16 *)(inner + 0xe);
            index = (val >> 7) & 0xf;
        }

        obj->field_2c = *(f32 *)(sub + 0x78) + D_001EA740[index];
    }

    *(Vec4 *)(obj->field_10 + 0x130) = *(Vec4 *)(obj->field_0c + 0xd0);
}
