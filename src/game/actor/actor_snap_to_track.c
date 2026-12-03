/* @orig func_0016CA40 0x0016CA40 */
#include "ps2types.h"

/*
 * Decoded instructions note:
 * 0x0016CA44: 7fbf0010 -> sd $ra, 0x10($sp)
 * 0x0016CA48: 7fb00000 -> sd $s0, 0x00($sp)
 * 0x0016CA4C: 70808628 -> sq $a0, ... or move $s0, $a0 (Metrowerks standard prologue saving s0/ra)
 * 0x0016CA5C, 0x0016CA90: 70003628 -> nop or mmi instruction
 * 0x0016CB00: 7bbf0010 -> ld $ra, 0x10($sp)
 * 0x0016CB04: 7bb00000 -> ld $s0, 0x00($sp)
 *
 * func_0016CA40 checks if offset 0xb4 of the object is 0 after an initial func_00162670 call.
 * If 0, it calls func_0017DA60 using a global pointer table/array element,
 * converts 3 floats scaled by (int) << 8 back to float (Vec3), and calls func_00162670 again.
 */

extern f32 track_query_ground(void *dst, void *src, void *outNormal); /* func_00162670 */
extern s32 ai_cnet_find_nearest_node(void *ctx, void *param); /* func_0017DA60 */

/* $s0 reserved: GCC never allocates or saves it, so it can be saved by hand in the original's layout. */
register u64 r_s0 __asm__("$16");
/* The live $gp, as in the original (lw $a0,4480($gp)): the full build's constant GP32() address would sit in $s1 (saved at
 * sp+0x10) across the call. */
register u64 r_gp __asm__("$28");

/* Stack layout as the original (frame 0x30): s0 at sp+0x00, ra at sp+0x10 (GCC saves it right above save[]),
 * coords at sp+0x20 (the frame_parity padding). A GCC local for coords would make the frame 0x40, run the callees
 * 0x10 deeper and change the never-initialised stack bytes that 001300F0 copies to the heap (tree 0017F0E0). */
void actor_snap_to_track(u8 *obj_arg)
{
    volatile u64 save[2];

    save[0] = r_s0;
    save[1] = 0;
    r_s0 = (u64)(s64)(s32)obj_arg;
#define obj ((u8 *)(u32)r_s0)

    track_query_ground(obj + 0xb4, obj + 0x40, 0);

    if (*(s32 *)(obj + 0xb4) == 0) {
        s32 index = ai_cnet_find_nearest_node(*(void *volatile *)((u32)r_gp + 0x1180), obj + 0x40);
        f32 *item = (f32 *)(*(u8 *volatile *)((u32)r_gp + 0x1180) + (index << 5));
        f32 *coords;
        { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); coords = (f32 *)(sb_ + 0x20); }

        coords[0] = (f32)((s32)item[1] << 8);
        coords[1] = (f32)((s32)item[2] << 8);
        coords[2] = (f32)((s32)item[3] << 8);

        track_query_ground(obj + 0xb4, coords, 0);
    }

    r_s0 = save[0];
#undef obj
}
