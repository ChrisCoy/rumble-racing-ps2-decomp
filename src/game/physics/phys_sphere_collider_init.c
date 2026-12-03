#include "ps2types.h"

extern s32 phys_collider_base_init(u8 *collider, const u8 *cfg);
extern void phys_sphere_resolve_contacts(void);  /* func_0014DBD0 */
extern void phys_collider_query_ground(void);    /* func_0014CFF0 */

/*
 * phys_sphere_collider_init (@orig func_0014DD90)
 *
 * Initializes a sphere collider (type 2): delegates base collider init to
 * func_0014C510, copies sphere offset/extents (+0x9C..0xA4 -> +0x1E8..0x1F0),
 * and binds vtable slots (resolve=phys_sphere_resolve_contacts,
 * ground=phys_collider_query_ground). Returns 1 on success.
 */
s32 phys_sphere_collider_init(u8 *collider, u8 *cfg)
{
    if (phys_collider_base_init(collider, cfg) != 0) {
        *(f32 *)(collider + 0x1E8) = *(f32 *)(cfg + 0x9C);
        *(f32 *)(collider + 0x1EC) = *(f32 *)(cfg + 0xA0);
        *(f32 *)(collider + 0x1F0) = *(f32 *)(cfg + 0xA4);

        *(void **)(collider + 0x00) = (void *)phys_sphere_resolve_contacts;
        *(void **)(collider + 0x04) = (void *)phys_collider_query_ground;
        *(u32 *)(collider + 0x08) = 0;

        *(u8 *)(collider + 0x1E4) = 2;
        return 1;
    }
    return 0;
}
