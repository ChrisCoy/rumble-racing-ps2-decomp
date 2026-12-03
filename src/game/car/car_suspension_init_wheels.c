/* @orig func_00139440 0x00139440 */
#include "ps2types.h"

/* Callee declarations */
extern void car_suspension_init_springs(f32 scale, void *obj, void *v10, void *v20, void *v30, void *v40, void *v50, void *v60); /* func_001392D0 */

/*
 * func_00139440:
 * Initializes and configures transformation / vehicle state data from a parameter block.
 * Calls func_001392D0 to set up basis or bounding info, copies vector data, clears
 * rotation/identity matrices, and calculates offset positions for four wheels/components.
 */
void car_suspension_init_wheels(u8 *obj, u8 *param)
{
    f32 fval;
    s32 i;

    /* Call setup helper with param offsets 0xb0 (float) and 0x10..0x60 */
    car_suspension_init_springs(*(f32 *)(param + 0xb0),
                  obj,
                  param + 0x10,
                  param + 0x20,
                  param + 0x30,
                  param + 0x40,
                  param + 0x50,
                  param + 0x60);

    /* Copy vector at param + 0xb4 to obj + 0x740 */
    *(f32 *)(obj + 0x748) = *(f32 *)(param + 0xbc);
    *(f32 *)(obj + 0x740) = *(f32 *)(param + 0xb4);
    *(f32 *)(obj + 0x744) = *(f32 *)(param + 0xb8);
    *(u32 *)(obj + 0x74c) = 0;

    /* Quadword stores (MMI sq/sqc2, represented as 128-bit vector copies / zeroes) */
    *(u128 *)(obj + 0x5b0) = (u128){0, 0};
    *(u128 *)(obj + 0x5c0) = (u128){0, 0};
    *(u128 *)(obj + 0x010) = *(u128 *)(param + 0x000);
    *(u128 *)(obj + 0x5d0) = *(u128 *)(param + 0x020);

    *(u8 *)(obj + 0x510) = 0;

    /* Set 4 float 1.0f values at obj + 0x570..0x57c */
    *(f32 *)(obj + 0x570) = 1.0f;
    *(f32 *)(obj + 0x574) = 1.0f;
    *(f32 *)(obj + 0x578) = 1.0f;
    *(f32 *)(obj + 0x57c) = 1.0f;

    /* Base offset difference stored at obj + 0x00 */
    *(f32 *)(obj + 0x00) = *(f32 *)(param + 0x78) - *(f32 *)(param + 0x98);

    /* Process 4 components (e.g. 4 wheels/corners) */
    for (i = 0; i < 4; i++) {
        u8 *sub_obj = obj + (i * 64);
        u8 *sub_param = param + (i * 16);

        /* Initialize 4x4 matrix row / vectors at sub_obj + 0x2e0..0x310 */
        /* identity rotation rows built with pand/lui/pextlw: (1,0,0,0) (0,1,0,0) (0,0,1,0); row 3 (0,0,0,1)
           is overwritten below by the position */
        *(u128 *)(sub_obj + 0x2e0) = (u128){0, 0};
        *(f32 *)(sub_obj + 0x2e0) = 1.0f;
        *(u128 *)(sub_obj + 0x2f0) = (u128){0, 0};
        *(f32 *)(sub_obj + 0x2f4) = 1.0f;
        *(u128 *)(sub_obj + 0x300) = (u128){0, 0};
        *(f32 *)(sub_obj + 0x308) = 1.0f;

        /* Store component position & relative delta */
        *(f32 *)(sub_obj + 0x310) = *(f32 *)(sub_param + 0x70);
        fval = *(f32 *)(sub_param + 0x74) - *(f32 *)(obj + 0x5d0 + (i * 4));
        *(f32 *)(sub_obj + 0x314) = fval;
        *(f32 *)(sub_obj + 0x318) = *(f32 *)(sub_param + 0x78);
        *(f32 *)(sub_obj + 0x31c) = 1.0f;
    }

    *(f32 *)(obj + 0x504) = 2.0f;
    *(f32 *)(obj + 0x500) = 2.0f;
}
