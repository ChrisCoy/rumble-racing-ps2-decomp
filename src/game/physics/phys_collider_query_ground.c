/* @orig func_0014CFF0 0x0014CFF0 */
#include "ps2types.h"

extern f32 track_query_ground(void *body, u32 pos, void *out_normal);
extern void track_query_ground_fallback(void *body, u32 pos, f32 *out_height, void *out_normal);

/* Samples track ground height, normal (+0x120), and surface byte (+0x1E5) for a collider, or falls back off-track. */
void phys_collider_query_ground(u8 *collider, u32 pos)
{
    f32 ground_y;
    u8 **body_ptr;
    u8 *ground_poly;

    ground_y = track_query_ground(*(void **)(collider + 0x0C), pos, collider + 0x120);
    *(u32 *)(collider + 0x12C) = 0;

    body_ptr = *(u8 ***)(collider + 0x0C);
    ground_poly = *body_ptr;

    if (ground_poly == NULL) {
        *(u32 *)(collider + 0x1A0) |= 0x08000000;
        track_query_ground_fallback(*(void **)(collider + 0x0C), pos, &ground_y, collider + 0x120);
    } else {
        u8 surface_id;
        if (ground_poly == NULL) {
            surface_id = 0;
        } else {
            surface_id = ground_poly[0x0B];
        }
        collider[0x1E5] = surface_id;
        *(f32 *)(collider + 0x78) = ground_y;
        *(u32 *)(collider + 0x1A0) &= ~0x08000000;
    }
}
