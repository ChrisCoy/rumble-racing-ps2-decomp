/* @orig func_00164BB0 0x00164BB0 */
#include "ps2types.h"

/*
 * Decoded R5900 instructions analysis:
 * 00164BB4: 7fbf0020 -> sd $ra, 0x20($sp)
 * 00164BB8: 7fb10010 -> sd $s1, 0x10($sp)
 * 00164BBC: 7fb00000 -> sd $s0, 0x00($sp)
 * 00164BC0: lw $v0, 0xa60($gp)
 * 00164BC4: addiu $s0, $gp, 0xa60
 * 00164BC8: bltz $v0, 0x164bd8
 * 00164BCC: 70808e28 -> (delay slot: move $s1, $a0)
 * 00164BD0: b 0x164c04
 * 00164BD4: 70001628 -> (delay slot: move $v0, $zero)
 * 00164BD8: jal 0x125870
 * 00164BDC: nop
 * 00164BE0: bnez $v0, 0x164bf4
 * 00164BE4: addiu $v0, $zero, -1
 * 00164BE8: b 0x164c04
 * 00164BEC: 70001628 -> (delay slot: move $v0, $zero)
 * 00164BF0: addiu $v0, $zero, -1
 * 00164BF4: sw $s1, 0($s0)       (sets state->field_0 = param_1)
 * 00164BF8: sw $v0, 8($s0)       (sets state->field_8 = -1)
 * 00164BFC: sw $v0, 4($s0)       (sets state->field_4 = -1)
 * 00164C00: addiu $v0, $zero, 1  (return 1)
 * 00164C04: 7bbf0020 -> ld $ra, 0x20($sp)
 * 00164C08: 7bb10010 -> ld $s1, 0x10($sp)
 * 00164C0C: 7bb00000 -> ld $s0, 0x00($sp)
 * 00164C10: jr $ra
 * 00164C14: addiu $sp, $sp, 0x30
 */

struct State_00164BB0 {
    s32 id;
    s32 unk4;
    s32 unk8;
};

extern struct State_00164BB0 D_00000A60;
extern s32 stream_voice_step_slot(s32 id, s32 param_2);

/*
 * Checks if the global state is uninitialized (id < 0).
 * If so, calls func_00125870(id, param_2); if successful, initializes the struct
 * fields and returns 1. Otherwise returns 0.
 */
s32 race_voice_trigger_slot(s32 id, s32 param_2) {
    if (D_00000A60.id < 0) {
        if (stream_voice_step_slot(id, param_2) != 0) {
            D_00000A60.id = id;
            D_00000A60.unk8 = -1;
            D_00000A60.unk4 = -1;
            return 1;
        }
    }
    return 0;
}
