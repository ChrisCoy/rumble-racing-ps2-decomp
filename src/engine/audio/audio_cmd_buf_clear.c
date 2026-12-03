/* @orig func_001AB440 0x001AB440 */
#include "ps2types.h"

/*
 * func_001AB440
 * Clears several fields in a 0xCC0-byte structure/element at index `index`.
 * Structure base array is located at 0x002400C0 (D_002400C0).
 *
 * Multiplication calculation:
 *   v1 = index * 16
 *   a0 = v1 + index = index * 17
 *   v1 = a0 * 4 = index * 68
 *   v1 = v1 - a0 = index * 51
 *   a0 = v1 * 64 = index * 3264 = index * 0xCC0
 *
 * Clearing:
 *   *(u32 *)(base + 0x000) = 0;
 *   *(u8  *)(base + 0x014) = 0;
 *   *(u8  *)(base + 0xC7D) = 0;
 *   *(u8  *)(base + 0xCBD) = 0;
 *
 * Loop:
 *   Instruction at 0x001AB470: 70002628 is `pref 8, 0($zero)` or an MMI/EE instruction,
 *   or `move $a0, $zero` in some encodings. Here 0x70002628:
 *   In R5900/MIPS: 70 00 26 28 -> op=0x1C (SPECIAL2), rs=0, rt=0, rd=4 ($a0), sa=24, funct=0x28 ->
 *   Actually: 0x70002628:
 *     31..26: 011100 (0x1C) = SPECIAL2
 *     25..21: 00000 ($zero)
 *     20..16: 00000 ($zero)
 *     15..11: 00100 ($a0)
 *     10..6 : 11000 (24)
 *      5..0 : 101000 (0x28) -> MFHI1 $a0 or similar, but in standard MIPS: move $a0, $zero is 0x00002021.
 *   Notice Ghidra decompiles: iVar1 = 0; do { iVar1 += 2; ... } while (iVar1 < 8);
 *   The loop runs 4 times (i = 0, 2, 4, 6), each step clearing offsets:
 *     0xA40 + i * 0x40
 *     0xA80 + i * 0x40
 *   since puVar2 (u32*) increments by 0x20 words = 0x80 bytes each iteration!
 *   Iteration 0 (i=0): 0xa40, 0xa80
 *   Iteration 1 (i=2): 0xa40 + 0x80 = 0xac0, 0xa80 + 0x80 = 0xb00
 *   Iteration 2 (i=4): 0xa40 + 0x100 = 0xb40, 0xa80 + 0x100 = 0xb80
 *   Iteration 3 (i=6): 0xa40 + 0x180 = 0xbc0, 0xa80 + 0x180 = 0xc00
 */

typedef struct Entry00CC0 {
    u32 field_0;
    u8 pad4[0x10];
    u8 field_14;
    u8 pad15[0xa2b];
    u8 table_a40[4][0x80];
    u8 padc40[0x3d];
    u8 field_c7d;
    u8 padc7e[0x3f];
    u8 field_cbd;
    u8 padcbe[3];
} Entry00CC0;

extern u8 D_002400C0[];

void audio_cmd_buf_clear(s32 index) {
    u8 *base = &D_002400C0[index * 0xCC0];
    s32 i;

    *(u32 *)(base + 0x000) = 0;
    *(u8 *)(base + 0x014) = 0;
    *(u8 *)(base + 0xC7D) = 0;
    *(u8 *)(base + 0xCBD) = 0;

    for (i = 0; i < 8; i += 2) {
        *(u8 *)(base + 0xA40) = 0;
        *(u8 *)(base + 0xA80) = 0;
        base += 0x80;
    }
}
