/* @orig func_001300D0 0x001300D0 */
#include "ps2types.h"
/* Tail-call thunk: keep frameless jump to match original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void *util_mem_copy(void *dst, const void *src, u32 size);

/* Copies the 0x80-byte FX emitter preset `preset_idx` from 0x001E0420 into desc + 0x90. */
void fx_emitter_load_preset(u8 *desc, s32 preset_idx)
{
    util_mem_copy(desc + 0x90, (const u8 *)0x001E0420 + (preset_idx << 7), 0x80);
}
