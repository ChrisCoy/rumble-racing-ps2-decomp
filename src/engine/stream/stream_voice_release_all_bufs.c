/* @orig func_00124820 0x00124820 */
#include "ps2types.h"

/*
 * Decoded R5900 instructions analysis:
 * 00124824: 7fbf0020 -> sd $ra, 0x20($sp) (MMI / standard 64-bit store on R5900)
 * 00124828: 7fb10010 -> sd $s1, 0x10($sp)
 * 0012482C: 7fb00000 -> sd $s0, 0x00($sp)
 *
 * 00124830: addiu $s1, $gp, -0x1d50  (array pointer)
 * 00124834: b 0x124850
 * 00124838: 70008628 -> mfhi1 or move $s0, $zero (loop index initialized to 0 in branch delay slot)
 *
 * Loop 1:
 * Calls func_00125090(*(s1++)) while s0 < D_001EF9B0 (count byte 0)
 *
 * After Loop 1:
 * D_001EF9B0 = 0;
 *
 * Loop 2:
 * Calls func_00125090(*(s0 + 2)) while s1 < D_001EF9B1 (count byte 1)
 *
 * After Loop 2:
 * D_001EF9B1 = 0;
 * D_001EF9B2 = 0;
 * D_001EF9B3 = 0xff;
 *
 * Epilogue:
 * 001248A0: 7bbf0020 -> ld $ra, 0x20($sp)
 * 001248A4: 7bb10010 -> ld $s1, 0x10($sp)
 * 001248A8: 7bb00000 -> ld $s0, 0x00($sp)
 * jr $ra; addiu $sp, $sp, 0x30
 */

extern void stream_buf_release_ref(u32 arg0);

extern u32 D_001EF9A0[];
extern u8 D_001EF9B0;
extern u8 D_001EF9B1;
extern u8 D_001EF9B2;
extern u8 D_001EF9B3;

/*
 * Iterates through two lists of handles/pointers stored near GP, passes each
 * element to func_00125090, and resets the list counters and flags.
 */
void stream_voice_release_all_bufs(void) {
    u32 i;
    u32 *ptr1 = D_001EF9A0;

    for (i = 0; i < (u32)D_001EF9B0; i++) {
        stream_buf_release_ref(*ptr1++);
    }

    D_001EF9B0 = 0;

    for (i = 0; i < (u32)D_001EF9B1; i++) {
        stream_buf_release_ref(D_001EF9A0[i + 2]);
    }

    D_001EF9B1 = 0;
    D_001EF9B2 = 0;
    D_001EF9B3 = 0xff;
}
