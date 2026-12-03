/* @orig func_0017DA60 0x0017DA60 */
#include "ps2types.h"

// Note on instructions at 0x17DA6C and 0x17DABC:
// 70003628 is "mfhi1 $a2, $zero" or "madd / msub / mmi" variant, or specifically on R5900:
// opcode 0x1c (SPECIAL2):
// 70003628: rs=0, rt=0, rd=a2 (6), sa=24 (0x18), funct=0x28 (mfsa $a2)
// 70c01628: rs=6 ($a2), rt=0, rd=v0 (2), sa=24 (0x18), funct=0x28 -> mtsa $a2?
// Wait: 70003628 is 011100 00000 00000 00110 11000 101000 -> rs=0, rt=0, rd=6 ($a2), funct=0x28.
// On R5900, opcode 011100 is MMI. funct 0x28 is MFSA? No, 0x28 with opcode 0x1c is often mfhi/mflo or MMI.
// Notice in 0017DA68: b 0x17dac8; delay slot is 70003628.
// In Ghidra: lVar3 = 0. Notice a2 is not initialized before, so 70003628 sets $a2 = 0!
// 011100 00000 00000 00110 00000 101000 -> wait: 70003628:
// 0x70003628: 0111 0000 0000 0000 0011 0110 0010 1000
// Wait, 0x70003628:
// opcode = 011100 (0x1c = SPECIAL2 / MMI)
// rs = 00000 ($zero)
// rt = 00000 ($zero)
// rd = 00110 ($a2)
// sa = 11000 (24)
// funct = 101000 (0x28) -> in R5900 MMI:
// Wait, 70c01628 at 0017DABC:
// 0111 0000 1100 0000 0001 0110 0010 1000 -> rs=6 ($a2), rt=0 ($zero), rd=2 ($v0), sa=24, funct=0x28.
// Notice: 70003628 moves/copies $zero to $a2? No: rs is 0, rt is 0, rd is a2.
// And 70c01628: rs is $a2, rt is $zero, rd is $v0!
// What MMI instruction has funct 0x28, sa 24?
// In R5900 MMI0 / MMI2:
// Wait! 011100 (MMI) funct 0x28:
// Let's check R5900 MMI opcodes:
// MMI: funct 0x28 is "por" (Parallel OR)!
// por rd, rs, rt:
// For 70003628: wait, por $a2, $zero, $zero?
// por has funct = 0x28? Wait, SPECIAL2 (011100):
// In R5900:
// 0x28 is indeed POR: por $rd, $rs, $rt (bits 10..6 are 0). But wait, bits 10..6 are 11000 (24)?
// Wait, 70003628:
// 70 00 36 28
// bits:
// 011100 00000 00000 00110 11000 101000
// Wait, bits 10-6: 11000 = 24?
// Wait, in R5900 64-bit/128-bit moves:
// Could it be `pext5a` or something?
// Actually, look at what it does:
// 0x17DA60: v0 = -1
// 0x17DA64: a3 = a0 + 4
// 0x17DA68: b 0x17dac8
// 0x17DA6C: a2 = 0  (por $a2, $zero, $zero? Wait: why bits 10-6 = 24? No, 70 00:
// wait! 70 00: 0111 0000 0000 0000: opcode 0x1c, rs=0, rt=0.
// rd: 00110 (6 = a2).
// Wait, 3628 in hex: 0011 0110 0010 1000.
// bits 15-11 (rd): 00110 = 6 ($a2).
// bits 10-6 (sa): 11000 = 24.
// bits 5-0 (funct): 101000 = 0x28.
// And at 0017DABC: 70c01628:
// 0111 0000 1100 0000 0001 0110 0010 1000
// opcode = 0x1c
// rs = 00110 ($a2)
// rt = 00000 ($zero)
// rd = 00010 ($v0)
// sa = 11000 (24)
// funct = 101000 (0x28)
// Both have funct=0x28 and sa=24!
// In Metrowerks MIPS / EE:
// When 64-bit integer registers are used:
// `move` in Metrowerks for 64-bit registers is often emitted as `daddu rd, rs, zero` or `por rd, rs, zero`.
// But wait! Is it `por rd, rs, rt`? In some assemblers `por rd, rs, rt` doesn't use sa, but why sa=24?
// Wait! 4602101a at 0x17DA88:
// 0100 0110 0000 0010 0001 0000 0001 1010 -> COP1 (0x11), fmt=S (16), ft=2 ($f2), fs=2 ($f2), fd=0 ($f0), funct=0x1a -> mul.s $f0, $f2, $f2?
// Wait, funct 0x1a = 26. In COP1:
// 0x1a is NOT standard MIPS. Wait, 0x1a in COP1 on R5900 is `madd.s` or `adda.s`!
// Wait: 4602101a: COP1:
// 010001 10000 00010 00010 00000 011010 -> fmt=16 ($f2, $f2, $f0):
// In R5900, COP1 funct:
// 0x18: ADDA.S
// 0x19: SUBA.S
// 0x1a: MULA.S fd, fs, ft (or MULA.S fs, ft)!
// 0x1c: MADD.S fd, fs, ft!
// Look at 0017DA88: 4602101a -> mula.s $f2, $f2!
// And 0017DA8C: 4600001c -> madd.s $f0, $f0, $f0!
// That's multiplying $f2 * $f2, and then accumulator += $f0 * $f0 -> $f0 = $f0*$f0 + $f2*$f2!
// Then 0017DA90: sqrt.s $f0, $f0!
// So: f0 = sqrt(dx*dx + dz*dz)!
//
// Now look at:
// 0017DA9C: bltz $v0, 0x17dab8
// 0017DAA0: nop
// 0017DAA4: c.olt.s $f0, $f4
// 0017DAA8: nop
// 0017DAAC: bc1fl 0x17dac4
// 0017DAB0: addiu $a3, $a3, 0x20
// 0017DAB4: nop
// 0017DAB8: mov.s $f4, $f0
// 0017DABC: [70c01628 -> v0 = a2]
// 0017DAC0: addiu $a3, $a3, 0x20
// 0017DAC4: addiu $a2, $a2, 1
// 0017DAC8: lh $v1, 2($a0)
// 0017DACC: slt $v1, $a2, $v1
// 0017DAD0: bnez $v1, 0x17da70
//
// Clearly:
// $v0 is the return value! It starts as -1.
// $a2 is the loop index `i` (starting at 0).
// In each iteration, it calculates distance = sqrt(dx*dx + dz*dz).
// If $v0 < 0 (i.e. first element, bestIndex == -1) OR dist < bestDist:
//   bestDist = dist;
//   bestIndex = i; (this is 70c01628: v0 = a2!)
// The loop increments a3 by 0x20 (32 bytes per struct element).
// At 0017DA64: $a3 = $a0 + 4.
// Struct size is 32 bytes (0x20).
// Elements have float at offset 0 (x) and float at offset 8 (z).
// Struct at $a0 has:
// offset 2: s16 count (lh $v1, 2($a0))
// offset 4: array of elements (each 32 bytes, offset 0 is x, offset 8 is z).
// $a1 is a pointer to a position/vector (float[3] or struct { float x, y, z; }), with offset 0 = x, offset 8 = z.
// The function finds the index of the nearest element in the list to the target position!
// Returns the index of the closest element in $v0, or -1 if count <= 0.

struct Element {
    f32 x;
    f32 y;
    f32 z;
    u8 pad[20];
};

struct ElementList {
    u16 unk0;
    s16 count;
    struct Element elements[];
};

extern f32 sqrtf(f32);

/*
 * Finds the index of the closest element in list to pos (comparing X and Z coordinates).
 * Returns -1 if list has no elements.
 */
s32 ai_cnet_find_nearest_node(const struct ElementList *list, const f32 *pos) {
    s32 bestIndex = -1;
    f32 minDistance;
    s32 count = list->count;

    for (s32 i = 0; i < count; i++) {
        f32 dx = pos[0] - list->elements[i].x;
        f32 dz = pos[2] - list->elements[i].z;
        f32 dist = sqrtf(dx * dx + dz * dz);

        if (bestIndex < 0 || dist < minDistance) {
            minDistance = dist;
            bestIndex = i;
        }
    }

    return bestIndex;
}
