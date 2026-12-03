/* @orig func_00135DD0 0x00135DD0 */
#include "ps2types.h"

/*
 * Decoded instructions note:
 * Note the unusual instructions in the disassembly:
 * 00135DD4: 7fbf0000 ext $ra, $sp, 0, 1 -> sd $ra, 0x110($sp) / sw $ra... actually 0x7fbf0000 is 'sd $ra, 0x0($sp)' or standard prologue/epilogue saving $ra!
 * In standard MIPS / R5900:
 * 0x7fbf0000 -> 011111 11101 11111 00000 00000 000000 -> sq $ra, ... or sd $ra, 0x0000($sp)?
 * Wait, 0x7fbf0000:
 * opcode 011111 (0x1f = 31 -> MMI / COP2 / etc? No, 011111 is special3 in MIPS32r2, but on R5900:
 * 011111 is SQC2? No, 111110 is SQ. 011111: in R5900 opcode table:
 * 111111 (0x3F) is SD? No:
 * 0x27bdfee0: addiu $sp, $sp, -0x120 (-288)
 * 0x7fbf0000: sd $ra, 0x0000($sp) or sq $ra, ...?
 * Wait! 0x7fbf0000: 0111 1111 1011 1111 0000 0000 0000 0000
 * Opcode 011111: SQC2? SQC2 is 011110 (0x1e) or 011111 (0x1f).
 * And at 0x135E84: 7bbf0000: ld $ra, 0x0000($sp) or lqc2?
 * Actually: 7fbf0000 is `sd $ra, 0x0($sp)`? No, `sd` is 111111 (0x3f). 0x7fbf0000 in binary:
 * 0111 11 | 11 101 | 1 1111 | 0000 0000 0000 0000 -> 0x1f, rs=29 ($sp), rt=31 ($ra), imm=0.
 * In R5900, opcode 0x1f is `sq`! Store Quadword: `sq $ra, 0x0($sp)`.
 * At epilogue: 0x7bbf0000 -> opcode 0x1e (011110) rs=29 ($sp), rt=31 ($ra), imm=0 -> `lq $ra, 0x0($sp)`.
 * The disassembler printed `ext` and `xori.b` because it disassembled with MIPS32r2/r6 instead of R5900!
 * Also:
 * 0x135E78: f8c00000 -> opcode 0x3e (111110) rs=6 ($a2), rt=0 ($zero), imm=0 -> `sqc2` or `sq $zero, 0x0($a2)` / `sq $zero, 0x70($sp)`!
 * Wait! $a2 = $sp + 0x70. 0xf8c00000:
 * 111110 00110 00000 0000000000000000 -> opcode 0x3e is `sqc2 $vf0, 0x0($a2)`!
 * Indeed Ghidra says: `auStack_b0 = _sqc2(in_vf0);`
 *
 * This function initializes a local struct on the stack (at $sp + 0x10),
 * stores parameters and constants into it (including float calculations and vector zeroing),
 * and calls func_00134230(&struct).
 */

extern void *fx_obj_spawn(void *param);

struct TaskData {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0C;
    f32 field_10;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    u32 field_20;
    u32 field_24;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    u32 field_40;
    u32 pad_44[3];
    f32 field_50;
    u32 pad_54[3];
    u32 pad_60[4];
    u32 param_val;
    u32 pad_74[3];
    u32 pad_80;
};

/*
 * func_00135DD0:
 * Initializes a configuration structure on the stack and passes it to func_00134230.
 * Computes field_34 = field_28 + field_2C * field_10.
 */
/* The record lives at the original's sp+0x10 inside its 288-byte frame, and 001300F0 copies 128 bytes from
 * record+0x90 (sp+0xA0..0x11F), which this function never writes: the original's stale frame bytes. frame_parity
 * makes C $sp == original $sp and pads at the top, so the record is built in place at $sp+0x10 with no local array
 * (tiny GCC frame) and the stale tail is exactly the original's. */
void *fx_spawn_timed_burst(u32 param_1) {   /* returns the emitter from func_00134230 (v0 passes through) */
    u8 *sp_base;
    u32 *r;
    f32 *rf;

    sp_base = (__typeof__(sp_base))__builtin_stack_address(); __asm__ volatile("" : "+r"(sp_base));   /* opaque $sp: no visible N($sp) for frame_parity */
    r = (u32 *)(sp_base + 0x10);   /* r[i] == sp+0x10+4*i */
    rf = (f32 *)r;

    r[0] = 0;                       /* sp+0x10 */
    r[1] = 0;                       /* sp+0x14 */
    r[2] = 0x400000;                /* sp+0x18 */
    r[3] = 0x33;                    /* sp+0x1C */
    r[4] = 0x3d07fcb9;              /* sp+0x20 */
    r[5] = 0x26;                    /* sp+0x24 */
    rf[10] = 0.3125f;               /* sp+0x38 */
    rf[11] = 0.625f;                /* sp+0x3C */
    r[12] = 0;                      /* sp+0x40 */
    rf[13] = rf[10] + rf[11] * rf[4]; /* sp+0x44 = 0x3C * 0x20 + 0x38 */
    r[14] = 0;                      /* sp+0x48 */
    r[15] = 0x40490fdb;             /* sp+0x4C */
    r[7] = 0;                       /* sp+0x2C */
    r[8] = 0;                       /* sp+0x30 */
    r[9] = 0;                       /* sp+0x34 */
    r[16] = 0;                      /* sp+0x50 */
    r[28] = param_1;                /* sp+0x80 */
    r[29] = 0;                      /* sp+0x84 */
    r[30] = 0;                      /* sp+0x88 */
    r[31] = 0;                      /* sp+0x8C */
    r[6] = 2;                       /* sp+0x28 */
    r[32] = 0;                      /* sp+0x90 */
    r[20] = 0x3fa00000;             /* sp+0x60 = 1.25f */
    /* sqc2 $vf0, 0x70($sp) */
    r[24] = 0; r[25] = 0; r[26] = 0; r[27] = 0x3f800000;

    return fx_obj_spawn(r);
}
