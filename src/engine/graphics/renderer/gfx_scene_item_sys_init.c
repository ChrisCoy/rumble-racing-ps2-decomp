/* @orig func_001695E0 0x001695E0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern u8 *render_item_alloc(void);
extern void render_flush_dirty_state(void);
extern void gfx_scene_item_init_tags(void);

/*
 * Global variables referenced via $gp offsets:
 * 0xd60($gp)  -> D_001F2450
 * -0x7b50($gp) -> D_001E9BA0
 * 0xd68($gp)  -> D_001F2458
 */
extern u8 *D_001F2450;
extern u8 *g_render_state;
extern u8 D_001F2458;

/*
 * func_001695E0:
 * Initializes and temporarily swaps state buffers around a call to func_0012DF70,
 * restores the original state, updates the buffer, calls func_001697C0,
 * and clears D_001F2458.
 *
 * Prologue/epilogue stores and loads:
 * Note that R5900 disassembly prologue:
 *   sd $ra, 0x50($sp)
 *   sd $s4, 0x40($sp)
 *   sd $s3, 0x30($sp)
 *   sd $s2, 0x20($sp)
 *   sd $s1, 0x10($sp)
 *   sd $s0, 0x00($sp)
 * and epilogue ld corresponding registers (the disassembler misdecoded sd/ld as MIPS DSP/MSA instructions).
 */
void gfx_scene_item_sys_init(void)
{
    u8 *ptr;
    u8 *buf;
    u32 saved_610;
    u32 saved_574;
    u32 saved_608;
    u32 saved_60c;
    u32 temp_val;

    ptr = render_item_alloc();
    D_001F2450 = ptr;

    buf = g_render_state;
    *(u64 *)(buf + 0x600) = 0;
    *(u64 *)(buf + 0x330) = 0;
    *(u64 *)(buf + 0x3f0) = 0;

    buf[0x2a4] = (buf[0x2a4] & ~1) | (0 & 1);   /* andi a1,$zero,1 = 0: clears bit 0 */
    *(u64 *)(buf + 0x330) |= 0x1000;
    buf[0x364] = (buf[0x364] & ~1) | (0 & 1);
    *(u64 *)(buf + 0x3f0) |= 0x1000;

    *(u32 *)(ptr + 0x7f0) = 0;

    saved_610 = *(u32 *)(buf + 0x610);
    temp_val = *(u32 *)(ptr + 0x7f0);
    saved_574 = *(u32 *)(buf + 0x574);
    saved_608 = *(u32 *)(buf + 0x608);
    saved_60c = *(u32 *)(buf + 0x60c);

    *(u32 *)(buf + 0x610) = 0;
    *(u8 **)(buf + 0x574) = ptr;
    *(u32 *)(buf + 0x608) = temp_val;
    *(u32 *)(buf + 0x60c) = 0x7f;

    render_flush_dirty_state();
    buf = g_render_state;   /* func_0012DF70 swaps the render-state buffers: re-read */

    temp_val = *(u32 *)(buf + 0x608);
    *(u32 *)(buf + 0x610) = saved_610;
    *(u32 *)(buf + 0x574) = saved_574;
    *(u32 *)(buf + 0x608) = saved_608;
    *(u32 *)(buf + 0x60c) = saved_60c;
    *(u32 *)(ptr + 0x7f0) = temp_val;

    gfx_scene_item_init_tags();

    D_001F2458 = 0;
}
