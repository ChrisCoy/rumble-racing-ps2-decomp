/* @orig func_0017EBB0 0x0017EBB0 */
#include "ps2types.h"

/* Sibling-call tail jump matches the original frameless j phys_get_box_corner. */
#pragma GCC optimize ("optimize-sibling-calls")

extern void phys_get_box_corner(void *obj, s32 corner_idx, void *out); /* func_001532A0 */

/*
 * car_build_attach_desc (@orig func_0017EBB0)
 *
 * Populates a car attachment descriptor with physics handle, tuning word
 * (+0x28), and box corner 6 via tail call to phys_get_box_corner.
 */
void car_build_attach_desc(u32 phys_obj, const u8 *tune, u32 unused, u32 *dst)
{
    (void)unused;
    dst[0] = phys_obj;
    dst[1] = *(const u32 *)(tune + 0x28);
    phys_get_box_corner((void *)phys_obj, 6, dst + 4);
}
