/* @orig func_001D36F0 0x001D36F0 */
#include "ps2types.h"

/*
 * Decodes the 128-bit MMI instructions in prologue/epilogue/body:
 * 0x7fbf0050: sq $ra, 0x50($sp)
 * 0x7fb30040: sq $s3, 0x40($sp)
 * 0x7fb20030: sq $s2, 0x30($sp)
 * 0x7fb10020: sq $s1, 0x20($sp)
 * 0x7fb00010: sq $s0, 0x10($sp)
 *
 * Epilogue:
 * 0x7bbf0050: lq $ra, 0x50($sp)
 * 0x7bb30040: lq $s3, 0x40($sp)
 * 0x7bb20030: lq $s2, 0x30($sp)
 * 0x7bb10020: lq $s1, 0x20($sp)
 * 0x7bb00010: lq $s0, 0x10($sp)
 *
 * Register / parameter mapping:
 * f12 / f20: float param (saved across calls)
 * a0: QueueState* / context pointer (passed in s1 or similar)
 * a1: u32 / u8 index
 *
 * Calls:
 * func_001D6510(ptr + 0xc14) -> returns u32 id/handle
 * func_001D2970(param, index) -> returns s32 result
 * if (result == -1):
 *   func_001D29F0(state, handle, index) -> returns u32
 *   func_001D24A0(param, float_val, 2)
 *   func_001D3030(state, handle, val)
 * else:
 *   func_001D2550(float_val, state, result, index)
 *   func_001D3140(state, handle, result)
 */

extern u8 *g_hud_mgr; /* D_001EEED0 */

extern void *hud_sprite_pool_spawn(void *mgr, void *config); /* func_001D6510 */
extern s32 hud_powerup_b_find_group(void *state, u32 index); /* func_001D2970 */
extern u32 hud_powerup_b_append(void *state, u32 handle, u8 type); /* func_001D29F0 */
extern void hud_powerup_b_set_blink(u8 *base, s32 index, u8 flag, f32 fval); /* func_001D24A0 */
extern void hud_powerup_b_anim_enter(u8 *obj, s32 arg1, s32 arg2, s32 step); /* NB: original callee never reads $a3 (step) */
extern void hud_powerup_b_set_gauge(void *container, s32 index, f32 floatArg); /* func_001D2550 */
extern void hud_powerup_b_anim_merge(void *state, u32 handle, s32 result); /* func_001D3140 */

/* Updates entry state and dispatches subroutines based on lookup result */
void hud_powerup_b_add(f32 val, void *state, u32 index) {
    u32 handle;
    s32 result;
    u8 *entry;

    entry = g_hud_mgr + (index & 0xff) * 0x50;
    *(u32 *)(entry + 0x48) = (u32)state + 0xc89;

    handle = (u32)hud_sprite_pool_spawn((u8 *)state + 0xc14, entry);
    result = hud_powerup_b_find_group(state, index);

    if (result == -1) {
        u32 temp = hud_powerup_b_append(state, handle, (u8)index);
        /* $a0 is not reloaded after func_001D29F0 (a leaf that preserves $a0), so it is still state */
        hud_powerup_b_set_blink((u8 *)state, (s32)temp, 2, val);
        hud_powerup_b_anim_enter((u8 *)state, (s32)handle, (s32)temp, 0);
    } else {
        hud_powerup_b_set_gauge(state, result, val);
        hud_powerup_b_anim_merge(state, handle, result);
    }
}
