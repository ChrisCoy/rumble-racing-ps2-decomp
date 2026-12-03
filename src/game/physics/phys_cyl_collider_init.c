/* @orig func_0014D5D0 0x0014D5D0 */
#include "ps2types.h"

extern s32 phys_collider_base_init(u8 *collider, const u8 *desc); /* func_0014C510 */
extern void phys_cyl_resolve_contacts(void); /* func_0014D410 */
extern void phys_collider_query_ground(void); /* func_0014CFF0 */

/**
 * Initializes a 0x1F0-byte type-1 cylinder/disc physics collider from `desc`.
 * Calls base collider init (func_0014C510), copies radius from desc+0x9C,
 * sets vtable pointers, and marks collider type = 1 at +0x1E4.
 *
 * @return 1 on success, 0 if base initialization fails.
 * @orig func_0014D5D0
 */
s32 phys_cyl_collider_init(u8 *collider, u8 *desc)
{
    if (phys_collider_base_init(collider, desc) == 0) {
        return 0;
    }
    *(f32 *)(collider + 0x1A8) = *(f32 *)(desc + 0x9C);
    *(void **)(collider + 0x00) = (void *)phys_cyl_resolve_contacts;
    *(void **)(collider + 0x04) = (void *)phys_collider_query_ground;
    *(u32 *)(collider + 0x08) = 0;
    *(u8 *)(collider + 0x1E4) = 1;
    return 1;
}
