/* @orig func_0017EAC0 0x0017EAC0 */
#include "ps2types.h"

/* Forward declarations */
extern void car_build_chassis_desc(u32 id, const u32 *src, u32 mode, u32 *dst); /* func_0017E970 */
extern void phys_get_box_corner(s32 a0, s32 a1, void *a2); /* func_001532A0 */

/*
 * func_0017EAC0
 *
 * Copies pointers/offsets from src into dst at 0x88 and 0x8C.
 * If both are non-NULL, copies a 16-byte block (quadword via 128-bit lq/sq)
 * from src_obj + 0x70 to dst + 0xB0.
 * Finally invokes func_001532A0 with field at dst + 4, constant 4, and dst + 0xA0.
 */
void car_build_body_desc_a(void *chassis_id, u8 *src_ptr, void *build_mode, u8 *dst_ptr)
{
    u8 *src_obj;
    u8 *val2;

    car_build_chassis_desc((u32)chassis_id, (const u32 *)src_ptr, (u32)build_mode, (u32 *)dst_ptr);

    *(u32 *)(dst_ptr + 0x88) = *(u32 *)(src_ptr + 0x20);
    *(u32 *)(dst_ptr + 0x8c) = *(u32 *)(src_ptr + 0x24);

    src_obj = *(u8 **)(dst_ptr + 0x88);
    if (src_obj != NULL) {
        val2 = *(u8 **)(dst_ptr + 0x8c);
        if (val2 != NULL) {
            /* 128-bit copy: lq $v0, 0x70(src_obj) / sq $v0, 0xb0(dst_ptr) */
            *(u128 *)(dst_ptr + 0xb0) = *(u128 *)(src_obj + 0x70);
        }
    }

    phys_get_box_corner(*(s32 *)(dst_ptr + 0x04), 4, dst_ptr + 0xa0);
}
