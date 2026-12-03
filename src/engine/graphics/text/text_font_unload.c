/* @orig func_0012B330 0x0012B330 */
#include "ps2types.h"
#include "engine/graphics/text.h"

/*
 * Disassembly notes:
 * 0012B330:  addiu $sp, $sp, -0x20
 * 0012B334:  sd $ra, 0x10($sp)    (disassembler misidentified as addu.qb $zero, $sp, $ra: 7fbf0010 = sd $ra, 0x10($sp))
 * 0012B338:  sd $s0, 0x00($sp)    (disassembler misidentified as ext: 7fb00000 = sd $s0, 0x0($sp))
 * 0012B33C:  lw $v0, -0x7c40($gp) (points to g_text_manager)
 * 0012B340:  sll $s0, $a0, 2
 * 0012B344:  addu $v0, $s0, $v0
 * 0012B348:  jal 0x129070
 * 0012B34C:  lw $a0, 0xc($v0)     (delay font_ref)
 * 0012B350:  lw $v1, -0x7c40($gp)
 * 0012B354:  addu $v1, $s0, $v1
 * 0012B358:  sw $zero, 0xc($v1)
 * 0012B35C:  ld $ra, 0x10($sp)    (7bbf0010 = ld $ra, 0x10($sp))
 * 0012B360:  ld $s0, 0x00($sp)    (7bb00000 = ld $s0, 0x0($sp))
 * 0012B364:  jr $ra
 * 0012B368:  addiu $sp, $sp, 0x20
 */

extern void text_font_destroy(void *ptr);
extern TextManager *g_text_manager;

/**
 * text_font_unload - destroy the font in slot `index` (fonts[] at manager + 0x0C) and clear the slot.
 * Does not check for an empty slot: text_font_destroy is called with whatever the slot holds.
 * @orig func_0012B330
 */
void text_font_unload(s32 index)
{
    /* pointer math kept on purpose: `fonts[index]` on the struct does not match (see TEXT_FONTS_OFFSET) */
    TextManager *mgr = g_text_manager;
    s32 slot_offset = (index * 4) + TEXT_FONTS_OFFSET;

    text_font_destroy(*(u8 **)((u8 *)mgr + slot_offset));

    *(u8 **)((u8 *)g_text_manager + slot_offset) = NULL;
}
