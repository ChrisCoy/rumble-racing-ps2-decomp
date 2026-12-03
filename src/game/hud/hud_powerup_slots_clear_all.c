/* @orig func_001D4160 0x001D4160 */
#include "ps2types.h"

/*
 * Decodes the disassembly:
 * The disassembly contains standard R5900 MIPS instructions with standard save/restore pairs:
 *   7fbf0030: sd $ra, 0x30($sp)
 *   7fb20020: sd $s2, 0x20($sp)
 *   7fb10010: sd $s1, 0x10($sp)
 *   7fb00000: sd $s0, 0x00($sp)
 * And restores:
 *   7bbf0030: ld $ra, 0x30($sp)
 *   7bb20020: ld $s2, 0x20($sp)
 *   7bb10010: ld $s1, 0x10($sp)
 *   7bb00000: ld $s0, 0x00($sp)
 *
 * Multiplication:
 *   v1 = param_1 << 4 = param_1 * 16
 *   a0 = v1 - param_1 = param_1 * 15
 *   v1 = a0 << 3 = param_1 * 120
 *   v1 = v1 - a0 = param_1 * 105
 *   a0 = v1 << 5 = param_1 * 3360 = param_1 * 0xd20
 *
 * Base pointer:
 *   lw $v1, -0x2820($gp) -> D_001EEED0
 *   v1 = D_001EEED0 + param_1 * 0xd20
 *   s2 = v1 + 0x640
 *   s1 = s2 + 0xbb0 = v1 + 0x11f0
 *   s0 = loop index (initially 0, ext/clear)
 *
 * Loop:
 *   at 0x1d41a0:
 *     jal func_001D01B0 (arg0 = $s1, via 72202628: mmi or move $a0, $s1 / or standard call setup)
 *     lw $a1, 4($s1)
 *     jal func_001D2E70 (arg0 = $s2, arg1 = lw from 4($s1), arg2 = $s0)
 *     s1 += 8
 *     s0++
 *   Condition at 0x1d41c0:
 *     lw $v1, 0xc3c($s2) (which is v1 + 0x127c)
 *     slt $v1, $s0, $v1
 *     bnez ...
 *
 * Epilogue:
 *   sw $zero, 0xc3c($s2)
 */

extern void hud_widget_stop_blink(void *elem);
extern void hud_powerup_a_anim_exit(void *ctx, u32 val, s32 index);
extern u8 *g_hud_mgr;

void hud_powerup_slots_clear_all(s32 index)
{
    u8 *base = g_hud_mgr + index * 0xd20;
    u8 *ctx = base + 0x640;
    u8 *entry = ctx + 0xbb0;
    s32 count = *(s32 *)(ctx + 0xc3c);
    s32 i;

    for (i = 0; i < count; i++) {
        hud_widget_stop_blink(entry);
        hud_powerup_a_anim_exit(ctx, *(u32 *)(entry + 4), i);
        entry += 8;
    }

    *(s32 *)(ctx + 0xc3c) = 0;
}
