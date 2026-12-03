/* @orig func_00158530 0x00158530 */
#include "ps2types.h"

/*
 * Decoded R5900 instructions notes:
 * 00158530:  addiu $sp, $sp, -0x20
 * 00158534:  7fbf0010 -> sd $ra, 0x10($sp)
 * 00158538:  7fb00000 -> sd $s0, 0x0($sp)
 * 0015853c:  70808628 -> move $s0, $a0
 * 00158540:  addiu $a0, $zero, 0x110
 * 00158544:  addiu $a1, $zero, 2
 * 00158548:  jal 0x120e60
 * 0015854c:  addiu $a2, $zero, 0x40
 * 00158550:  70402628 -> move $a0, $v0
 * 00158554:  jal 0x156f50
 * 00158558:  72002e28 -> move $a1, $s0
 * 0015855c:  lwc1 $f0, 4($s0)
 * 00158560:  lui $v1, 0x15
 * 00158564:  addiu $a1, $v1, 0x7dd0  -> func_00157DD0
 * 00158568:  lui $v1, 0x15
 * 0015856c:  addiu $v1, $v1, 0x7bb0  -> func_00157BB0
 * 00158570:  swc1 $f0, 0x10($a0)
 * 00158574:  lw $a2, 0x1c($s0)
 * 00158578:  sw $a2, 0x104($a0)
 * 0015857c:  sw $zero, 0x88($a0)
 * 00158580:  sw $zero, 0x84($a0)
 * 00158584:  sw $a1, 0x20($a0)
 * 00158588:  sw $v1, 0x24($a0)
 * 0015858c:  7bbf0010 -> ld $ra, 0x10($sp)
 * 00158590:  7bb00000 -> ld $s0, 0x0($sp)
 * 00158594:  jr $ra
 * 00158598:  addiu $sp, $sp, 0x20
 *
 * Notice that func_00156F50 returns void or returns $a0 unchanged, and $a0 is reused
 * for the object configuration stores.
 */

extern void *heap_alloc(s32 size, s32 param_2, s32 param_3);
extern void *cam_rig_copy_params(void *obj, void *param_2);
extern void cam_rig_update_lookat(void);
extern void cam_rig_update_free(void);

/*
 * Allocates and initializes an object (size 0x110) using parameters from input source.
 */
void *cam_rig_free_create(void *src) {
    u8 *obj = (u8 *)heap_alloc(0x110, 2, 0x40);

    cam_rig_copy_params(obj, src);

    *(f32 *)(obj + 0x10) = *(f32 *)((u8 *)src + 0x4);
    *(u32 *)(obj + 0x104) = *(u32 *)((u8 *)src + 0x1c);
    *(u32 *)(obj + 0x88) = 0;
    *(u32 *)(obj + 0x84) = 0;
    *(void (**)(void))(obj + 0x20) = cam_rig_update_lookat;
    *(void (**)(void))(obj + 0x24) = cam_rig_update_free;
    return obj;
}
